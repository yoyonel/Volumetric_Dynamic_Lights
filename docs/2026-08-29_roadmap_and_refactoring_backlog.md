# Roadmap & Backlog de Refactoring — Volumetric Dynamic Lights

- **Date d'enregistrement** : 29 Août 2026, 23:15 CEST
- **Statut** : Planifié / En attente d'exécution
- **État de référence** : Commit `eb7b653` (Arborescence `src/` modulaire, `main.cpp` < 10 lignes, 0 warnings `task lint`, Golden Tests MSE = 0.0000).

---

## 1. État des Lieux Actuel (Socle Validé)

| Composant / Module | Localisation | Statut |
| :--- | :--- | :---: |
| **Point d'Entrée** | [`src/main.cpp`](../src/main.cpp) | ✅ Épuré (5 lignes, bootstrap singleton `App`) |
| **Runtime & Fenêtrage** | [`src/core/App.h/.cpp`](../src/core/App.h) | ✅ GLUT callbacks, Fullscreen F11, FPS/Timing |
| **Configuration & CLI** | [`src/core/Config.h/.cpp`](../src/core/Config.h) | ✅ Parsing flags CLI, état global des options |
| **Bibliothèque Mathématique** | [`src/math/`](../src/math/) | ✅ `Vector2/3/4`, `Matrix4`, `Quaternion`, `Plane`, `Sphere`, `Frustum`, `OrientPos` |
| **Gestionnaire Rendu GL** | [`src/render/`](../src/render/) | ✅ `FrameBufferObject`, `CubeBufferObject`, `ShaderManager/`, `TextureManager/` |
| **Caméra & Scène** | [`src/scene/`](../src/scene/) | ✅ Caméra physique ISO suckless-ogl, `Scene.cpp` |
| **Passes & Interface** | [`src/pipeline/`](../src/pipeline/) | ✅ `PipelineRenderer` (Parameter Objects), `AppUI` (Dear ImGui) |
| **Assets Centralisés** | [`assets/shaders/`](../assets/shaders/) | ✅ Tous shaders GLSL regroupés et copiés automatiquement |
| **Suite de Régression** | [`scripts/test_stress_fullscreen_golden.py`](../scripts/test_stress_fullscreen_golden.py) | ✅ Strict $\text{MSE} \le 1.0$ (Parité exacte $\text{MSE} = 0.0000$) |
| **Analyse Statique & Qualité** | [`Taskfile.yml`](../Taskfile.yml), [`.clang-tidy`](../.clang-tidy) | ✅ `task lint` à 0 warning, 0 error |

---

## 2. Axes d'Évolution & Backlog Détaillé

### Axe 1 : Modernisation du Pipeline Rendu (GL 3.3+ Core Profile Prep)

- [x] **Tâche 1.1 : Remplacement de l'Immediate Mode & Primitives GLUT par VAO/VBO/EBO**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Classe `MeshBuffer` encapsulant `VAO + VBO + EBO`, rendu indexé `glDrawElements`, générateurs paramétriques natifs (`buildSphereMesh`, `buildCylinderMesh`, `buildTorusMesh`, `buildTeapotMesh`, `buildGroundPlaneMesh`), `renderScreenQuad` sur VAO/VBO statique. Élimination totale de GLUT / GLU pour la géométrie.
  - **Fichiers** : [`src/render/OGLShapes.h/.cpp`](../src/render/OGLShapes.h), [`src/scene/Scene.h/.cpp`](../src/scene/Scene.h).

- [x] **Tâche 1.2 : Élimination de la pile matricielle fixe OpenGL (`glMatrixMode`, `gl_ModelViewProjectionMatrix`)**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Élimination totale de `gl_ModelViewProjectionMatrix` dans tous les vertex shaders (8 shaders post-process projetés directement en NDC $[-1, 1]$, `Shader.vp` avec `uniform mat4 viewProjMat` et `uniform mat4 objectMat`). Suppression de `glMatrixMode`, `glPushMatrix`, `glPopMatrix`, `glLoadMatrixf`, `glOrtho` dans `PipelineRenderer.cpp`, `OGLShapes.cpp`, `Scene.cpp`.
  - **Fichiers** : [`assets/shaders/Shader.vp`](../assets/shaders/Shader.vp), [`src/pipeline/PipelineRenderer.cpp`](../src/pipeline/PipelineRenderer.cpp), [`src/render/OGLShapes.cpp`](../src/render/OGLShapes.cpp), [`src/scene/Scene.cpp`](../src/scene/Scene.cpp).

- [x] **Tâche 1.3 : Épuration des tokens et extensions obsolètes (ARB/EXT)**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Remplacement de 100% des symboles historiques (`GL_FRAMEBUFFER_EXT`, `glCheckFramebufferStatusEXT`, `glCreateShaderObjectARB`, `glCreateProgramObjectARB`, `glLinkProgramARB`, `GL_TIME_ELAPSED_EXT`, etc.) par les API et types standard OpenGL 3.0+ Core (`glBindFramebuffer`, `glCreateShader`, `glCreateProgram`, `glLinkProgram`, `GL_TIME_ELAPSED`, `GLuint64`, etc.).
  - **Fichiers** : [`src/render/FrameBufferObject.cpp`](../src/render/FrameBufferObject.cpp), [`src/render/CubeBufferObject.cpp`](../src/render/CubeBufferObject.cpp), [`src/render/ShaderManager/`](../src/render/ShaderManager/), [`src/core/GpuTimerQuery.cpp`](../src/core/GpuTimerQuery.cpp).

---

### Axe 2 : Améliorations Rendu Volumétrique & Physique Optique

- [x] **Tâche 2.1 : Fonction de Phase Henyey-Greenstein (Diffusion Mie / Rayleigh)**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Modélisation physique de la fonction de phase anisotrope $P(\theta, g) = \frac{1 - g^2}{(1 + g^2 - 2g\cos\theta)^{3/2}}$ dans le raymarcher volumétrique (`VolumetricPointLight.fp`). Ajout d'un contrôle interactif de l'anisotropie Mie $g \in [-0.90, 0.90]$ avec catalogue de presets cinématiques et physiques complets (*Isotropic*, *Dust*, *Morning Fog*, *God Rays*, *Alan Wake Torch*, *Car Headlights*, *Backscatter*) dans l'interface ImGui.
  - **Documentation Détaillée** : [`docs/2026-08-30_henyey_greenstein_phase_function_and_cinematic_presets.md`](2026-08-30_henyey_greenstein_phase_function_and_cinematic_presets.md).
  - **Fichiers** : [`assets/shaders/VolumetricPointLight.fp`](../assets/shaders/VolumetricPointLight.fp), [`Resources/Shaders/VolumetricPointLight.fp`](../Resources/Shaders/VolumetricPointLight.fp), [`src/pipeline/PipelineRenderer.cpp`](../src/pipeline/PipelineRenderer.cpp), [`src/pipeline/AppUI.cpp`](../src/pipeline/AppUI.cpp).

- [x] **Tâche 2.2 : Support Multi-Lumières Ponctuelles Volumétriques**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Architecture multi-lumières avec accumulation additive pour le shading de surface et le raymarching volumétrique. Gestion d'un tableau de cubemaps d'ombres (`cubeShadows[MAX_SCENE_LIGHTS]`), boucle d'accumulation volumétrique (`GL_BLEND` / `GL_ONE, GL_ONE`) et contrôles UI ImGui dédiés par source (Light 1 principale, Light 2 accent, animations sinusoïdales / orbitales).
  - **Optimisations Géométrie & Recherche Future-Proof** :
    - [Optimisations Géométrie & Shadow Maps](2026-08-30_shadow_map_and_multi_light_geometry_optimizations.md) (Instancing hardware, Layered cubemap `gl_Layer`, Frustum culling).
    - [Architecture Global SDF Clipmaps & Éclairage Volumétrique Semi-Dynamique](2026-08-30_global_sdf_clipmaps_and_voxel_lighting_architecture.md) (Représentation volumique globale, Sphere tracing, Découplage $N$-Lights).
  - **Fichiers** : [`src/scene/Scene.h`](../src/scene/Scene.h), [`src/scene/Scene.cpp`](../src/scene/Scene.cpp), [`src/pipeline/PipelineRenderer.h`](../src/pipeline/PipelineRenderer.h), [`src/pipeline/PipelineRenderer.cpp`](../src/pipeline/PipelineRenderer.cpp), [`src/pipeline/AppUI.cpp`](../src/pipeline/AppUI.cpp).

- [x] **Tâche 2.3 : Joint Bilateral Upsampling Guidé (Normales + Profondeurs)**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Sur-échantillonnage 4-taps basse résolution pondéré par la profondeur HD dans `composite.fp` avec liaison des textures de profondeur HD/Low-Res dans `PipelineRenderer.cpp`.
  - **Fichiers** : [`assets/shaders/composite.fp`](../assets/shaders/composite.fp), [`src/pipeline/PipelineRenderer.cpp`](../src/pipeline/PipelineRenderer.cpp).

---

### Axe 3 : Modern C++14/17, RAII & Nettoyage MathLib

- [x] **Tâche 3.1 : Gestion de la mémoire par Smart Pointers (RAII strict)**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Tous les FBO (`lpMainFBO`, `lpVolumetricFBO`, `lpHalfResDepthFBO`, `cubeShadow`) sont encapsulés dans des `std::unique_ptr` avec libération automatique.
  - **Fichiers** : [`src/pipeline/PipelineRenderer.h`](../src/pipeline/PipelineRenderer.h), [`src/pipeline/PipelineRenderer.cpp`](../src/pipeline/PipelineRenderer.cpp).

- [x] **Tâche 3.2 : Modernisation de MathLib**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Réécriture complète moderne C++14/17 de toute la bibliothèque mathématique (`Vector2`, `Vector3`, `Vector4`, `Matrix4`, `Quaternion`, `Plane`, `Sphere`, `Frustum`, `OrientPos`, `MathLibFunc`). Constructeurs et opérateurs `constexpr`, `noexcept`, accesseurs uniformes `data()` / `toFloatPtr()`, suppression des dépendances OpenGL obsolètes (`glMultMatrixf`, `glBegin/glEnd`), correction de bugs historiques (duplicate decrement), et documentation technique en anglais standard.
  - **Fichiers** : [`src/math/`](../src/math/).

- [x] **Tâche 3.3 : Élimination du code mort historique**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Suppression définitive des fichiers et méthodes historiques morts : `Texture3DEXT.h/.cpp`, `TextureCubeMapARB.h/.cpp`, `TextureProjection.h/.cpp`, `TextureProjectionOrtho.h/.cpp`.
  - **Fichiers** : [`src/render/TextureManager/`](../src/render/TextureManager/), [`src/render/`](../src/render/).

---

### Axe 4 : Documentation, Profiling & Tooling

- [ ] **Tâche 4.1 : Rédaction du nouveau `README.md` architectural**
  - **Contenu** : Description du pipeline de raymarching, schéma ASCII de l'arborescence `src/`, guide de compilation et raccourcis clavier/commandes CLI.
  - **Fichiers cibles** : [`README.md`](../README.md).

- [ ] **Tâche 4.2 : Guide de configuration pour Zed IDE / Clangd**
  - **Contenu** : Explication de l'intégration `.clang-tidy`, `compile_commands.json` généré automatiquement et raccourcis Taskfile.
  - **Fichiers cibles** : [`docs/zed_and_tooling_guide.md`](./zed_and_tooling_guide.md).

- [x] **Tâche 4.3 : Outillage Vidéo et Profiling Géométrique Temps Réel**
  - **État** : ✅ **Complété le 30 Août 2026**
  - **Réalisation** : Scripts d'enregistrement interactif et extraction MPV (`scripts/record_and_review_artifacts.py`, cible `make record-fast`), plus tableau de bord temps réel ImGui (`SceneGeometryStats`) affichant draw calls, triangles, sommets et sliders de tessellation.
  - **Fichiers** : [`scripts/record_and_review_artifacts.py`](../scripts/record_and_review_artifacts.py), [`src/pipeline/AppUI.cpp`](../src/pipeline/AppUI.cpp).

---

## 3. Protocole de Validation Obligatoire à chaque étape

Pour chaque tâche du backlog :
1. **Compilation** : `make build` (zéro avertissement).
2. **Linting** : `task lint` (0 avertissement `clang-format`, `cppcheck`, `clang-tidy`).
3. **Non-régression visuelle** : `make test-fullscreen-golden` (Validation stricte $\text{MSE} \le 1.0$ sur tous les modes `run`, `run-fs`, `run-fast`).
4. **Validation utilisateur** : Présentation des diffs et revue explicite avant tout commit Git.
