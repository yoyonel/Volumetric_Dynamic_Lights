# Optimisations Géométrie Multi-Lumières & Shadow Maps (Backlog Future-Proof)

**Date :** 30 Août 2026  
**Auteur :** Antigravity Agent & Pair Programmer  
**Statut :** 📋 *TODO / Future-Proof Reference Architecture*  
**Domaine :** Rendu 3D OpenGL Modern, Pipeline de Shadow Mapping Omnidirectionnel, Multi-Lumières Volumétriques  

---

## 1. Contexte et Problématique

Dans un moteur de rendu temps réel avec **$N$ lumières ponctuelles omnidirectionnelles dynamiques**, le calcul des ombres portées nécessite le rendu de la géométrie de la scène depuis chaque source lumineuse :

$$\text{Total Draw Calls (Shadows)} = \sum_{i=1}^{N_{\text{lights}}} \sum_{f=1}^{6} \text{MeshesVisible}(i, f)$$

### Facteur Multiplicatif Critique :
Pour $N = 4$ lumières actives avec 6 faces par cubemap :
- $4 \times 6 = 24$ passes de rendu de géométrie par frame.
- Si une rangée de 16 piliers est soumise individuellement via `glUniformMatrix4fv` + `draw()` :
  $$16 \times 6 \times 4 = \mathbf{384\text{ draw calls par frame}}$$
  rien que pour les piliers d'ombre.

Ce goulot d'étranglement est principalement **CPU-bound** (driver overhead lié aux draw calls répétés et aux changements d'uniforms).

---

## 2. Optimisations Déjà Actives dans le Moteur

Le pipeline actuel implémente deux optimisations fondamentales réduisant la charge lorsque les lumières sont stables :

1. **Shadow Dirty Caching (`shadowCache = true`)** :
   - Si une lumière est immobile (`!isAnimated` et `!isDirty`), son `CubeBufferObject` n'est pas régénéré ($\implies \mathbf{0\text{ draw call}}$).
2. **Shadow Time-Slicing (`shadowTimeSliceMode`)** :
   - Quand une lumière bouge, la mise à jour des 6 faces est répartie temporellement :
     - *Mode 0 (Temps réel)* : 6 faces / frame.
     - *Mode 1 (Qualité équilibrée)* : 3 faces / frame (cycle sur 2 frames).
     - *Mode 2 (Performant)* : 2 faces / frame (cycle sur 3 frames).
     - *Mode 3 (Ultra-rapide)* : 1 face / frame (cycle sur 6 frames).

---

## 3. Techniques d'Optimisation Futures (Feuille de Route)

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        OPTIMISATIONS GÉOMÉTRIE & SHADOW MAPS                           │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. HARDWARE INSTANCING (glDrawElementsInstanced) ────────► 1 Draw Call / Mesh Multiple │
│ 2. SINGLE-PASS LAYERED CUBEMAP (gl_Layer) ───────────────► 1 Passe CPU pour 6 Faces    │
│ 3. FRUSTUM & LIGHT RADIUS CULLING (AABB) ────────────────► 0 Draw Call hors champ     │
│ 4. CLUSTERED / TILED SHADOW ATLAS ───────────────────────► Allocation dynamique VRAM   │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### Technique 1 : Hardware Instancing (`glDrawElementsInstanced`)

#### Principe :
Au lieu d'itérer sur les 16 piliers en appelant `glUniformMatrix4fv` et `draw()` 16 fois :
1. Stocker un tableau de matrices de transformation `Matrix4 instanceTransforms[16]` dans un **Instance Buffer Object (VBO)** ou un **Uniform Buffer Object (UBO)**.
2. Configurer les attributs de sommets d'instance avec `glVertexAttribDivisor(attribIndex, 1)` pour incrémenter la matrice par instance.
3. Émettre un **unique draw call** :
   ```cpp
   glBindVertexArray(pillarVAO);
   glDrawElementsInstanced(GL_TRIANGLES, pillarIndexCount, GL_UNSIGNED_INT, 0, 16);
   ```

#### Vertex Shader Instancié :
```glsl
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 3) in mat4 aInstanceMatrix; // Attributs 3, 4, 5, 6 (mat4)

uniform mat4 viewProjMat;

out vec3 vtxNormal;
out vec4 vtxPosition;

void main() {
    vec4 worldPos = aInstanceMatrix * vec4(aPos, 1.0);
    vtxPosition = worldPos;
    vtxNormal = mat3(aInstanceMatrix) * aNormal;
    gl_Position = viewProjMat * worldPos;
}
```

#### Gains Attendus :
- **Réduction des Draw Calls Piliers** : De 384 à $24$ draw calls par frame (gain de $\mathbf{-93.7\%}$).
- **CPU Time** : Réduction substantielle de la latence du thread principal.

---

### Technique 2 : Single-Pass Layered Cubemap Shadow Rendering (`gl_Layer`)

#### Principe :
Au lieu d'appeler `renderSceneGeometry` 6 fois par lumière (une passe par face du cube tampon) :
1. Attacher une `GL_TEXTURE_CUBE_MAP` (ou `GL_TEXTURE_2D_ARRAY` à 6 couches) au Framebuffer :
   ```cpp
   glFramebufferTexture(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, cubeMapDepthTex, 0);
   ```
2. Envoyer au GPU un Uniform Buffer contenant les **6 matrices View-Projection** (une par direction cardinale).
3. Utiliser un **Geometry Shader** (ou l'extension `GL_AMD_vertex_shader_layer` / `GL_NV_geometry_shader4` / `gl_ViewportIndex`) pour dupliquer chaque triangle vers la face appropriée :

```glsl
#version 330 core
layout (triangles) in;
layout (triangle_strip, max_vertices = 18) out;

uniform mat4 shadowViewProjMats[6];

out vec4 vtxPosition;

void main() {
    for (int face = 0; face < 6; ++face) {
        gl_Layer = face; // Redirection matérielle vers la face 'face' de la cubemap
        for (int i = 0; i < 3; ++i) {
            vtxPosition = gl_in[i].gl_Position;
            gl_Position = shadowViewProjMats[face] * vtxPosition;
            EmitVertex();
        }
        EndPrimitive();
    }
}
```

#### Gains Attendus :
- **Soumission CPU** : 1 seule passe de géométrie par lumière au lieu de 6 ($\mathbf{6\times\text{ moins d'appels CPU}}$).
- **Synchronisation Pipeline** : Élimination des 6 switchs de viewport et d'attachement FBO.

---

### Technique 3 : Frustum Culling par Face & Light Radius Culling

#### Principe :
Ne soumettre à la carte graphique que les objets géométriquement capables de projeter une ombre visible :

1. **Light Range Bounding Sphere Culling** :
   - Chaque objet $O$ possède une Bounding Sphere / AABB $(C_O, R_O)$.
   - Si $\text{dist}(C_O, \text{LightPos}_i) > (\text{LightRadius}_i + R_O)$, l'objet est totalement hors de portée $\implies$ **rejet immédiat**.
2. **Per-Face Frustum Culling ($90^\circ$ FOV Pyramid)** :
   - Chaque face de cubemap forme une pyramide de vision définie par 6 plans d'extraction de Frustum.
   - Si la boîte englobante de l'objet est à l'extérieur des plans de la face $f$, ne pas émettre le draw call pour cette face.

#### Pseudo-code C++ :
```cpp
for (int f = 0; f < 6; ++f) {
    const Frustum& faceFrustum = cubeShadow->getFrustum(f);
    for (const auto& entity : sceneEntities) {
        if (!entity.intersectsSphere(lightPos, lightRadius)) continue;
        if (!faceFrustum.containsAABB(entity.getAABB())) continue;
        
        entity.draw();
    }
}
```

#### Gains Attendus :
- Élimination de 50% à 75% des primitives soumises inutilement vers les faces opposées du cube map.

---

### Technique 4 : Clustered / Tiled Shadow Atlas & Shadow Mask Pre-Pass

#### Principe :
Pour dépasser la limite de 4-8 cubemaps séparées :
1. Rassembler toutes les faces d'ombres de toutes les lumières dans un **Shadow Atlas 2D géant** (ex: $4096 \times 4096$ ou $8192 \times 8192$).
2. Allouer dynamiquement des dalles de résolution variable selon la distance de la lumière à la caméra (LOD d'ombre : 512px pour les lumières proches, 128px pour les lumières lointaines).
3. Générer un **Screen-Space Shadow Mask** en 1 seule passe plein écran pour le raymarching volumétrique.

---

## 4. Checklist & Étapes d'Implémentation Future

- [ ] **Étape 1 : VBO Instancing pour les Piliers**
  - Créer `MeshBuffer::drawInstanced(int instanceCount)`.
  - Alimenter un `instanceVBO` avec les 16 matrices de translation dans [`SceneGeometryManager`](../src/scene/Scene.h).
- [ ] **Étape 2 : AABB & Frustum Culling sur les Shadow Maps**
  - Ajouter `containsSphere` et `containsAABB` dans [`src/math/Frustum.cpp`](../src/math/Frustum.cpp).
  - Filtrer les appels de rendu dans [`PipelineRenderer::renderShadowMapPass`](../src/pipeline/PipelineRenderer.cpp).
- [ ] **Étape 3 : Layered Cubemap Shadow Rendering (`gl_Layer`)**
  - Écrire le shader de géométrie `cubemapShadow.gp`.
  - Attacher la cubemap en un seul appel `glFramebufferTexture`.
- [ ] **Étape 4 : Shadow Atlas & Clustered Lighting**
  - Allouer un grand atlas de textures 2D avec gestionnaire de rectangles dynamiques (Bin Packing).
