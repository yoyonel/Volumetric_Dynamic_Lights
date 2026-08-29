# Résolution du Bug Critique de Basculement Plein Écran (Fullscreen ↔ Windowed)

- **Date de résolution** : 29 Août 2026
- **Auteurs** : Pair-programming (User & Antigravity)
- **Environnement** :
  - **OS / WM** : Linux x86_64 / X11 (MATE Desktop)
  - **GPU / Driver** : Intel Iris Xe Graphics (OpenGL 4.6 Compatibility Profile, Mesa 25.0.7)
  - **Bibliothèques** : FreeGLUT 3.0+, Dear ImGui v1.91.8, OpenGL Extension Wrangler (GLEW)

---

## 1. Description du Problème & Symptômes

### Symptômes observés
- Lors du basculement entre le mode plein écran (`1920x1200`) et le mode fenêtré (`1280x720`) via la touche `F11` (ou après 2 à 3 commutations successives) :
  - Le rendu 3D de la scène (géométrie et lumière volumétrique) disparaissait complètement.
  - L'écran affichait un fond noir total, à l'exception de l'interface Dear ImGui qui continuait à s'afficher et à répondre normalement.
  - Une fois le rendu perdu, le retour en plein écran ne restaurait pas la scène 3D.

---

## 2. Démarche d'Investigation & Diagnostic

Pour isoler la cause exacte sans polluer les logs par des boucles de stress test massives, un banc d'essai unitaire pas-à-pas a été mis en place (`scripts/test_single_cycle.py`) :
1. Démarrage en mode Fullscreen natif (`--fullscreen`).
2. Capture et analyse du framebuffer à chaque état (`p` hotkey avec export PNG 24-bit direct via `stb_image_write`).
3. Commutation `F11` vers le mode fenêtré $\to$ capture.
4. Commutation `F11` vers le mode plein écran $\to$ capture.

### Analyse comparative des textures intermédiaires (FBO Dumps)
L'inspection granulaire de chaque tampon interne a révélé :
- `MainSceneFBO` (`lpMainFBO`) : **Valide** (géométrie correctement dessinée dans la texture couleur).
- `VolumetricFBO` (`curVolumetricFBO`) : **Valide au 1er passage**, mais **Totalement noir (0,0,0,0)** au retour plein écran.
- `BackBuffer` (Framebuffer par défaut ID `0`) : **Totalement noir** dès le passage en mode fenêtré, alors même que les deux FBOs contenaient des images valides.

---

## 3. Causes Racines Identifiées

Le dysfonctionnement résultait de la combinaison de **deux bugs distincts mais cumulatifs** :

### Cause 1 : État OpenGL `glDrawBuffer` non restauré sur le Framebuffer par défaut
- **Mécanisme** : 
  - Lors du rendu hors-écran dans les FBOs, `FrameBufferObject::enableRenderToColorAndDepth()` active explicitement le point d'attachement :
    ```cpp
    glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT);
    ```
  - Lors de la désactivation du FBO, la méthode `FrameBufferObject::disableRenderToColorDepth()` appelait uniquement `glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0)`.
  - **Conséquence** : Sur le framebuffer par défaut (FBO ID `0`), l'état de dessin restait configuré sur `GL_COLOR_ATTACHMENT0_EXT`, ce qui constitue une configuration invalide selon la spécification OpenGL pour un contexte double-buffer (où la cible valide est `GL_BACK`).
  - La passe finale de composition (`gpupComposite->bindGPUProgram(); renderScreenQuad();`) écrivait dans le vide ou était rejetée par le driver, laissant le backbuffer noir. Dear ImGui, initialisant ses propres états lors de `ImGui_ImplOpenGL2_RenderDrawData()`, forçait sa propre cible et s'affichait seul par-dessus.

### Cause 2 : Pollution persistante de la mémoire GPU & boucle de rétroaction TAA (Reprojection Temporelle)
- **Mécanisme** :
  - Lors du redimensionnement de la fenêtre, `createFBOs(w, h)` alloue de nouveaux FBOs pour les tampons volumétriques ping-pong (`lpVolumetricFBO[0]` et `lpVolumetricFBO[1]`).
  - La mémoire allouée par le pilote graphique n'étant pas initialisée, le second buffer (considéré comme "frame précédente" par le ping-pong TAA) contenait des valeurs indéterminées.
  - De plus, la matrice de projection et le viewport de l'ancienne résolution étaient utilisés par le shader `temporalUpsampling.fp` pour reprojeter les coordonnées UV de l'image précédente.
  - La divergence géométrique produisait un facteur d'acceptation nul (`fragmentAceptation = 0.0`) ou des `NaN`, multipliant la couleur du fragment par zéro ou écrasant l'accumulation.
  - Le ping-pong réinjectant le résultat corrompu à chaque trame, le tampon volumétrique restait noir indéfiniment.

---

## 4. Correctifs Appliqués

### 1. Restauration explicite de `GL_BACK` / `GL_READ_BUFFER`
Dans `OpenGL/FrameBufferObject.cpp` :
```cpp
void FrameBufferObject::disableRenderToColorDepth() {
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK);
}
```
Et avant l'exécution du quad de composition vers l'écran dans `main.cpp` :
```cpp
glDrawBuffer(GL_BACK);
glReadBuffer(GL_BACK);
glViewport(0, 0, (GLsizei)giWindowViewPortWidth, (GLsizei)giWindowViewPortHeight);
```

### 2. Réinitialisation et Nettoyage de l'Historique TAA
- Initialisation propre de tous les tampons FBO à la création (`createFBOs`) avec `glClear(GL_COLOR_BUFFER_BIT)`.
- Introduction d'un drapeau d'invalidation temporelle `gHistoryReset = true;` à chaque redimensionnement ou changement de mode.
- Dans `display()`, contournement de la passe d'échantillonnage temporel sur la première frame post-redimensionnement pour établir une référence propre à 100% de contribution :
```cpp
if (useTemporalUpsampling > 0 && !gHistoryReset) {
    // Exécution normale du blend / reprojection temporelle
}
```
- Mise à jour immédiate des matrices précédentes (`gPrevVPMatrix`, `gPrevInvVP`, `gPrevViewPos`) et réinitialisation de `gHistoryReset = false;` en fin de frame.

---

## 5. Validation & Tests de Régression

### Banc unitaire pas-à-pas (`scripts/test_single_cycle.py`)
Résultats d'analyse photométrique sur 2 cycles complets consécutifs :

```
=== Image Analysis ===
[screenshot_001.png] res=(1920, 1200) mean_intensity=122.95 (min=0, max=255)  --> PASS: Fullscreen initial
[screenshot_002.png] res=(1280, 720)  mean_intensity=106.81 (min=0, max=255)  --> PASS: Bascule Windowed
[screenshot_003.png] res=(1920, 1200) mean_intensity=122.94 (min=0, max=255)  --> PASS: Retour Fullscreen
[screenshot_004.png] res=(1280, 720)  mean_intensity=106.78 (min=0, max=255)  --> PASS: 2e cycle Windowed
[screenshot_005.png] res=(1920, 1200) mean_intensity=122.95 (min=0, max=255)  --> PASS: 2e cycle Fullscreen
```

### Banc de validation Golden Reference (`make test-fullscreen-golden`)
- `run` (Windowed 1280x720, Div 2) : **MSE = 2.19** (Conforme)
- `run-fs` (Fullscreen 1920x1200, Div 2) : **MSE = 1.40** (Conforme)
- `run-fast` (Fullscreen 1920x1200, Div 4) : **MSE = 1.00** (Conforme)
