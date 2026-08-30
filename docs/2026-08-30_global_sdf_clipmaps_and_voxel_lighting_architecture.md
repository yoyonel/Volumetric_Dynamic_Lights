# Architecture Global SDF Clipmaps & Éclairage Volumétrique Semi-Dynamique

**Date :** 30 Août 2026  
**Auteur :** Antigravity Agent & Pair Programmer  
**Statut :** 📋 *Architecture Research & Future-Proof Reference*  
**Domaine :** Rendu 3D Moderne, Signed Distance Fields (SDF), Raymarching Volumétrique sans Shadow Maps, Global Illumination  

---

## 1. Problématique des Shadow Maps Traditionnelles vs Représentation Volumétrique

Dans une scène contenant $N$ lumières dynamiques omnidirectionnelles (point lights) ou orientées (spotlights), l'approche classique par rasterisation génère :
- $N \times 6$ passes de shadow maps par frame pour des cubemaps 360°.
- Un coût géométrique (draw calls + vertex transformation) proportionnel au produit :
  $$\text{Coût CPU/GPU} \propto N_{\text{lumières}} \times 6 \times M_{\text{objets}}$$

### L'Approche par Représentation Globale :
Voxéliser ou calculer un **champ de distance signé global (Global SDF)** permet de découpler entièrement la complexité géométrique de la scène du nombre de sources lumineuses :
- La géométrie n'est soumise et échantillonnée qu'**une seule fois** par frame dans la structure volumique.
- L'évaluation de l'occlusion pour $N$ lumières volumétriques devient une opération de **raymarching / sphere tracing** direct dans la texture 3D globale.

```
┌─────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 PIPELINE GLOBAL SDF CLIPMAP                                     │
├─────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                 │
│  [Mesh SDFs Locaux] (Statique, 32³ par objet)                                                   │
│           │                                                                                     │
│           ├───► [Composition GPU Compute Shader] ──► [Global SDF Clipmap 3D (ex: 256³)]        │
│           │     (Mise à jour uniquement des AABB         │                                      │
│  [Objets Mobiles (Δ)]  des objets qui bougent)           ├──► Raymarching Volumétrique N-Lights │
│                                                          ├──► Ombres Portées Surface directes   │
│                                                          └──► Occlusion Ambiante / Indirect GI  │
└─────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Définition du Concept "Semi-Dynamique"

Dans les moteurs de pointe (ex: *Unreal Engine 5 Lumen / Mesh Distance Fields*, *Frostbite*, *Godot 4 SDFGI*), la grille globale n'est ni 100% statique ni 100% dynamique brute.

### Comparatif des 3 Approches :

| Approche | Principe | Avantages | Inconvénients |
| :--- | :--- | :--- | :--- |
| **100% Statique (Offline Bake)** | La scène entière est fusionnée hors-ligne dans une texture 3D fixe. | 0 coût GPU en temps réel. | Impossible de déplacer, animer ou détruire des objets. |
| **100% Dynamique (Per-Frame Brut)** | Recalcul de la distance de chaque voxel à tous les triangles chaque frame. | Dynamisme absolu. | **Prohibitif** ($> 50\text{ ms}$ GPU par frame). |
| **Semi-Dynamique (Hybride Moderne)** | **Mesh SDFs locaux précalculés** + **Composition temps réel par Delta** dans un Clipmap centré caméra. | **Ultra-rapide ($< 1\text{ ms}$)** + Déplacements libres d'objets. | Nécessite des objets rigides (déformation squelettique approximée). |

---

## 3. Les Piliers Techniques du Global SDF Semi-Dynamique

### 1. Mesh Distance Fields Locaux (Composant Statique)
Chaque maillage statique de la bibliothèque (sphère, colonne, théière, tore) possède une texture 3D locale normalisée (ex: $32 \times 32 \times 32$ ou $64 \times 64 \times 64$ en format `R16F` ou `R8_SNORM`) :
- Chaque texel stocke la plus courte distance signée à la surface du maillage ($d < 0$ à l'intérieur, $d > 0$ à l'extérieur).
- Cette texture est générée **une seule fois** à l'import de l'asset ou au démarrage.

### 2. Cascaded 3D Clipmaps (Grille Centrée Caméra)
Pour couvrir de vastes scènes sans exploser la VRAM, le monde est découpé en cascades concentriques emboîtées :
- **Cascade 0 (Détail fin)** : Rayon de 10m, résolution $0.08\text{ m/voxel}$ ($128^3$).
- **Cascade 1 (Moyen terme)** : Rayon de 40m, résolution $0.32\text{ m/voxel}$ ($128^3$).
- **Cascade 2 (Horizon)** : Rayon de 160m, résolution $1.28\text{ m/voxel}$ ($128^3$).

### 3. Injection Dynamique GPU par Delta (Dirty Regions)
Quand un objet se déplace (position, rotation $\mathbf{M}_i$) :
1. Le CPU calcule la boîte englobante alignée sur les axes (**AABB**) de l'objet dans le monde.
2. Un Compute Shader est déclenché **uniquement sur les voxels contenus dans cet AABB**.
3. Pour chaque voxel $\vec{P}$, il calcule la distance transformée dans l'espace local de l'objet et effectue l'opération booléenne d'union constructive :
   $$\text{GlobalSDF}(\vec{P}) = \min\left(\text{GlobalSDF}(\vec{P}),\; \text{MeshSDF}_i\left(\mathbf{M}_i^{-1} \cdot \vec{P}\right)\right)$$

### 4. Défilement Toroïdal (Toroidal Scrolling)
Quand la caméra se déplace dans l'espace :
- Les adresses de la texture 3D sont indexées par modulo toroïdal : $\text{texelCoord} = \text{floor}(\vec{P} / \text{voxelSize}) \pmod N$.
- Seules les tranches de voxels nouvellement découvertes sur les bords du volume sont recalculées.

---

## 4. Algorithme de Raymarching d'Ombres (Sphere Tracing)

L'avantage majeur d'un champ de distance signé par rapport à une grille de voxels binaires est la technique du **Sphere Tracing** :

```glsl
// Test de visibilité d'un point P vers une source lumineuse LightPos
float evaluateSDFShadow(vec3 rayOrigin, vec3 lightPos, float lightRadius) {
    vec3 rayDir = normalize(lightPos - rayOrigin);
    float maxDist = length(lightPos - rayOrigin);
    float t = 0.05; // Offset pour éviter l'auto-intersection
    float softShadow = 1.0;

    for (int step = 0; step < 32 && t < maxDist; ++step) {
        vec3 curPos = rayOrigin + rayDir * t;
        float d = sampleGlobalSDF(curPos); // 1 lookup 3D linéaire
        
        if (d < 0.001) {
            return 0.0; // Dans l'ombre d'un obstacle solide
        }
        
        // Calcul d'ombres douces (penumbra) gratuit :
        softShadow = min(softShadow, 16.0 * d / t);
        
        // SAUT ADAPTATIF : On avance de toute la distance sécurisée disponible !
        t += max(d, 0.02);
    }
    
    return clamp(softShadow, 0.0, 1.0);
}
```

---

## 5. Bilan & Recommandation Projet

| Critère | Pipeline Cubemaps Actuel | Pipeline Global SDF Clipmap |
| :--- | :--- | :--- |
| **Complexité d'implémentation** | Faible (OpenGL 3.0 Standard) | Moyenne/Élevée (Compute Shaders 4.3 + 3D Textures) |
| **Passes géométriques (4 lumières)** | 24 passes de cubemap | **0 passe géométrique additionnelle** |
| **Ombres Volumétriques** | Test Cubemap ($90^\circ$ FOV $\times 6$) | Sphere Tracing continu 360° |
| **Scalabilité lumières** | Limitée ($1$ à $4$ lumières) | **Illimitée ($10$ à $100+$ lumières)** |
| **Éclairage Indirect / GI** | Non | **Oui (Gratuit par Cone Tracing)** |
