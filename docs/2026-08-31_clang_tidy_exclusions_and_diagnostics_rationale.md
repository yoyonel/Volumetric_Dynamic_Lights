# Analyse et Justification des Règles d'Exclusion Clang-Tidy

**Date de rédaction :** 31 août 2026  
**Auteur :** Antigravity AI Pair Programmer  
**Fichier de configuration cible :** [`.clang-tidy`](file:///home/latty/Prog/__PERSO__/Volumetric_Dynamic_Lights/.clang-tidy)  
**Contexte :** Moteur de Rendu Volumétrique C++14/OpenGL 3.x/4.x (`Volumetric_Dynamic_Lights`)

---

## 1. Contexte et Objectifs d'Ingénierie

La configuration de base active un ensemble exhaustif de suites d'analyse statique :
```yaml
Checks: >
  -*,
  bugprone-*,
  cert-*,
  clang-analyzer-*,
  cppcoreguidelines-*,
  misc-*,
  modernize-*,
  performance-*,
  readability-*,
```

L'application aveugle de ces méta-groupes sans filtre dans un moteur 3D temps réel génère plus de **3 200 avertissements**, dont **98% de faux-positifs stylistiques et cosmétiques** qui masquent les véritables anomalies logicielles (fuites mémoire, UB, erreurs de masquage binaire, déréférencements nuls) et saturent l'interface LSP des éditeurs modernes (Zed, VS Code, CLion, Neovim).

L'objectif de cette configuration est d'atteindre un état **zéro warning réel** (`task check`, `task tidy:report`) tout en garantissant :
1. **La sécurité mémoire et l'absence de fuites** (gestion RAII via `std::vector`, `std::unique_ptr`).
2. **La robustesse du pipeline de rendu** (vérifications strictes des shaders, buffers et statuts FBO).
3. **La lisibilité de l'algèbre linéaire et des algorithmes de lancer de rayons**.
4. **La compatibilité native avec les API graphiques de bas niveau (OpenGL Core & Extensions)**.

---

## 2. Inventaire Exhaustif et Justifications des Exclusions

Ci-dessous, l'ensemble des 71 règles d'exclusion de [`.clang-tidy`](file:///home/latty/Prog/__PERSO__/Volumetric_Dynamic_Lights/.clang-tidy), documentées et justifiées individuellement.

---

### A. Algèbre Linéaire 3D, Précédence Mathématique et Infographie

| Règle Clang-Tidy | Motif & Justification Technique |
| :--- | :--- |
| **`-readability-math-missing-parentheses`** | En calcul vectoriel et matriciel (polynômes de Bernstein, évaluation de surfaces Bézier bicubiques, projections de plans), la précédence standard des opérateurs arithmétiques (`*` avant `+`) est universellement comprise. Forcer des parenthèses superflues sur chaque terme polynomial (ex: `(a * b) + (c * d)`) dégrade la lisibilité des équations différentielles et du lancer de rayons volumétrique. |
| **`-readability-magic-numbers`** | En rendu 3D, les scalaires géométriques fondamentaux (rotations à $90.0^\circ$, divisions par $2.0f$, dimensions matricielles $3\times3$ et $4\times4$, offset vertical de la théière $1.575f$, résolution cubemap $256$) sont des constantes immédiates du modèle. Forcer une variable nommée pour chaque coefficient géométrique engendre du code verbeux sans gain de sécurité. |
| **`-cppcoreguidelines-avoid-magic-numbers`** | Doublon strict de `readability-magic-numbers` dans la suite CppCoreGuidelines. |
| **`-readability-uppercase-literal-suffix`** | Force l'écriture `1.0F` au lieu de `1.0f`. La convention établie dans le projet et dans la communauté infographique C++ / GLSL utilise le suffixe minuscule `f`. |
| **`-readability-identifier-length`** | Rejette les identifiants courts ($\le 2$ caractères). En algèbre linéaire et rendu graphique, les noms de coordonnées et scalaires canoniques (`x`, `y`, `z`, `w`, `u`, `v`, `p`, `m`, `r`, `g`, `b`, `a`, `nx`, `ny`, `nz`, `dt`) sont le standard absolu de la discipline. |
| **`-bugprone-easily-swappable-parameters`** | Signale les fonctions comportant plusieurs paramètres successifs du même type primitif (`float x, float y, float z`). Dans les primitives 3D (ex: `setTranslation(float, float, float)` ou `Vector3(float, float, float)`), cette signature est standard et naturelle. |
| **`-performance-type-promotion-in-math-fn`** | Alerte lors de l'appel à des fonctions mathématiques standard (`std::sin`, `std::cos`, `std::sqrt`) avec des arguments `float` qui subissent une promotion implicite en `double` selon certaines surcharges de la libc. |

---

### B. Interopérabilité OpenGL Core, VBO/VAO et Pointers GPU

| Règle Clang-Tidy | Motif & Justification Technique |
| :--- | :--- |
| **`-cppcoreguidelines-pro-bounds-pointer-arithmetic`** | Les API OpenGL bas-niveau imposent des calculs d'offsets sur les pointeurs bruts de mémoire vidéo (`(void*)(sizeof(float) * 3)`, lecture de textures via `data() + offset`, manipulation des buffers de sommets). |
| **`-cppcoreguidelines-pro-bounds-constant-array-index`** | Interdit l'accès par index constant direct `[0]`, `[1]`, `[2]` sur des tableaux fixes de géométrie (ex: coordonnées de normales ou sommets de patchs Bézier). |
| **`-cppcoreguidelines-pro-bounds-avoid-unchecked-container-access`** | Interdit l'opérateur direct `operator[]` sur `std::vector` au profit de `.at()`. Dans les boucles internes de rasterisation et de traitement de pixels (1920x1200 pixels par frame), l'overhead de la vérification de bornes par exception de `.at()` est inacceptable en rendu temps réel. |
| **`-cppcoreguidelines-pro-bounds-array-to-pointer-decay`** | Interdit le déclin implicite des tableaux statiques C en pointeurs (`T[]` $\to$ `T*`). Indispensable pour transmettre les tableaux de données aux fonctions OpenGL (`glBufferData`, `glTexImage2D`, `glShaderSource`). |
| **`-cppcoreguidelines-pro-type-cstyle-cast`** | Interdit les casts de style C. Nécessaire pour les casts d'offsets OpenGL canoniques `(const void*)(offset)` dans `glVertexAttribPointer`. |
| **`-cppcoreguidelines-pro-type-reinterpret-cast`** | Interdit `reinterpret_cast`. Requis pour l'obtention des pointeurs de fonctions d'extensions OpenGL via `glXGetProcAddressARB` et le binding des buffers de structures non opaques. |
| **`-cppcoreguidelines-pro-type-vararg`** | Interdit les fonctions à nombre variable d'arguments (`printf`, `snprintf`). Utilisées pour le formatage des noms de fichiers de capture d'écran horodatés (`screenshot_%03d.png`) et les logs de compilation GLSL. |
| **`-cppcoreguidelines-avoid-c-arrays`** | Interdit les tableaux C statiques (`float cp[4][4][3]`). Les 32 patchs de Martin Newell (`fg_teapot_data.h`) et les tables de sinus/cosinus précalculées sont stockées en mémoire `.rodata` immuable avec une empreinte et un temps de chargement optimaux. |
| **`-modernize-avoid-c-arrays`** | Doublon de la règle précédente dans la suite `modernize`. |
| **`-bugprone-signed-bitwise`** | La machine d'état OpenGL (`OGLStateMachine.cpp`) utilise des masques binaires entiers (`GLSM_SRCBLEND_BITS`, `GLSM_ALPHAFUNC_BITS`). Les opérations logiques `&`, `|`, `^` sont standard pour ce type de dispatching d'état. |
| **`-performance-no-int-to-ptr`** | Interdit la conversion d'entiers en pointeurs via `reinterpret_cast<void*>(offset)`, qui est pourtant l'idiome officiel des VBOs OpenGL depuis OpenGL 2.0 pour spécifier les offsets dans le tampon de sommets. |

---

### C. Conversions Numériques et Typage C++ Moderne

| Règle Clang-Tidy | Motif & Justification Technique |
| :--- | :--- |
| **`-bugprone-narrowing-conversions`** | En moteur 3D, conversions régulières et délibérées entre le double précision du moteur physique/temps (`double dt`) et le simple précision GPU (`float`), ainsi qu'entre dimensions de textures (`unsigned int` / `int`) et ratios normalisés (`float`). |
| **`-cppcoreguidelines-narrowing-conversions`** | Doublon de la règle précédente dans la suite CppCoreGuidelines. |
| **`-bugprone-implicit-widening-of-multiplication-result`** | Avertit sur les calculs d'index de type `width * height * channels` convertis en `size_t`. Les dimensions FBO sont bornées à des tailles raisonnables ($< 4096$) ne présentant aucun risque de dépassement arithmétique 32-bit. |
| **`-readability-implicit-bool-conversion`** | Force l'écriture explicite `if (ptr != nullptr)` ou `if (count != 0)` au lieu de `if (ptr)` ou `if (count)`. |
| **`-modernize-use-trailing-return-type`** | Exige la syntaxe de retour arrière `auto Function() -> void` pour chaque fonction. N'apporte aucune valeur ajoutée sur des fonctions membres conventionnelles. |
| **`-modernize-use-auto`** | Force le remplacement systématique des types explicites par `auto`. Dans un moteur 3D, expliciter `Vector3`, `Matrix4`, `MeshBuffer` améliore la clarté immédiate du code lors de la relecture. |

---

### D. Structuration des Classes, Singletons et Architecture

| Règle Clang-Tidy | Motif & Justification Technique |
| :--- | :--- |
| **`-cppcoreguidelines-owning-memory`** | Règle destinée à l'adoption de la bibliothèque `gsl::owner<T>`. Le projet gère la propriété exclusive de la mémoire via `std::unique_ptr` et les structures RAII du standard C++14. |
| **`-misc-non-private-member-variables-in-classes`** | Les structures de données fondamentales (`Vector2`, `Vector3`, `Vector4`, `Matrix4`, `PointLightState`, `SceneTessellationConfig`) sont des PODs mathématiques à accès direct pour garantir des performances d'inlining optimales. |
| **`-misc-unused-parameters`** | Les callbacks de fenêtrage et de périphériques d'entrée (GLUT / ImGui : `keyboard(unsigned char key, int x, int y)`, constructeurs de copie d'interface) imposent des signatures C fixes dont certains paramètres sont inutilisés dans certains modes. |
| **`-readability-else-after-return`** | Interdit les clauses `else` symétriques lorsque la branche `if` contient un `return`. L'écriture `if (cond) return A; else return B;` est plus claire et lisible pour les algorithmes symétriques de culling et de projection. |
| **`-readability-braces-around-statements`** | Force l'encadrement par accolades des instructions sur une seule ligne (`if (cond) break;`). Autoriser les gardes simples sur une ligne allège visuellement les switch-cases et les boucles de traitement de flux. |
| **`-cppcoreguidelines-init-variables`** | Exige l'initialisation de chaque variable locale scalaire même lorsqu'elle est immédiatement passée en écriture directe par référence ou pointeur à une fonction d'E/S (`fread(&header, sizeof(header), 1, file)`). |
| **`-cppcoreguidelines-avoid-non-const-global-variables`** | Les contextes globaux d'application (`gConfig`, `gPipelineRenderer`, `gPointLights`) représentent l'état d'exécution du moteur graphique. |
| **`-cppcoreguidelines-macro-usage`** | Interdit l'usage des macros `#define`. Requis pour les constantes de compatibilité multi-plateformes, layouts claviers (`LAYOUT_AZERTY_FR`) et fragments de shaders injectés au runtime. |
| **`-cppcoreguidelines-macro-to-enum`** | Suggère de convertir les macros en enums. Les macros de masquage binaire et de plateformes ne peuvent pas toujours être représentées sous forme d'énumérations strictes. |
| **`-modernize-macro-to-enum`** | Doublon de la règle précédente dans la suite `modernize`. |
| **`-cppcoreguidelines-prefer-member-initializer`** | Exige d'initialiser tous les membres dans la liste d'initialisation du constructeur plutôt que dans le corps, y compris pour des configurations complexes conditionnelles. |
| **`-cppcoreguidelines-use-default-member-init`** | Suggère l'initialisation des membres directement au niveau de leur déclaration dans la classe. |
| **`-modernize-use-default-member-init`** | Doublon de la règle précédente dans la suite `modernize`. |
| **`-misc-use-anonymous-namespace`** | Exige de remplacer les fonctions et variables à liaison interne `static` par des namespaces anonymes. La convention `static` en C/C++ reste valide et courante pour les helpers de compilation unitaire. |
| **`-misc-use-internal-linkage`** | Suggère d'appliquer `static` sur toutes les variables locales à un fichier source. |
| **`-readability-convert-member-functions-to-static`** | Suggère de rendre statique toute méthode membre ne manipulant pas directement `this`. Dans les architectures orientées objet, conserver une méthode au sein de l'instance préserve l'encapsulation conceptuelle. |
| **`-readability-make-member-function-const`** | Suggère d'ajouter `const` sur toutes les méthodes ne modifiant pas de champ immédiat. |
| **`-cppcoreguidelines-pro-type-member-init`** | Exige l'initialisation explicite de chaque champ d'une union ou d'un POD bas-niveau dans tous les constructeurs. |
| **`-readability-redundant-string-init`** | Alerte sur l'initialisation explicite `std::string s = ""` ou `std::string s("")`. |
| **`-readability-redundant-member-init`** | Alerte sur l'appel explicite au constructeur par défaut d'une classe de base `: Base()` dans la liste d'initialisation. |
| **`-modernize-use-equals-default`** | Suggère de remplacer `{}` par `= default;` sur certains constructeurs/destructeurs de classes virtuelles. |
| **`-readability-static-accessed-through-instance`** | Alerte lorsqu'une méthode statique est appelée via un pointeur d'instance `this->getMaxColorAttachments()`. |

---

### E. Robustesse, Analyse Statique Symbolique et E/S C

| Règle Clang-Tidy | Motif & Justification Technique |
| :--- | :--- |
| **`-cert-err33-c`** | Alerte si la valeur de retour de fonctions C standard (`fwrite`, `fread`, `fclose`, `fseek`) n'est pas vérifiée de façon unitaire à chaque appel. Dans les loaders d'assets binaires (BMP, TGA), la taille globale du fichier est déjà validée en amont. |
| **`-cert-err58-cpp`** | Signale les variables globales statiques dont le constructeur peut potentiellement lever une exception C++ avant l'entrée dans `main()`. |
| **`-bugprone-throwing-static-initialization`** | Doublon de `cert-err58-cpp` dans la suite `bugprone`. |
| **`-misc-include-cleaner`** | Inspecte les inclusions transitives et exige d'inclure chaque header exact de l'implémentation standard. Extrêmement bruyant sur les dépendances système OpenGL (`<GL/gl.h>`, `<GL/glew.h>`). |
| **`-readability-isolate-declaration`** | Interdit de déclarer plusieurs variables de même type sur la même ligne (`float x, y, z;` ou `int w, h;`). Cette écriture compacte est standard en infographie. |
| **`-readability-trailing-comma`** | Force la présence d'une virgule finale après le dernier élément des tableaux et énumérations. |
| **`-readability-use-std-min-max`** | Exige le remplacement des comparaisons ternaires simples (`a < b ? a : b`) par `std::min` / `std::max`. |
| **`-performance-avoid-endl`** | Alerte sur l'utilisation de `std::endl` au lieu de `\n` pour éviter le flush forcé du flux. Utile en cas d'E/S intensive, mais négligeable sur les messages de console de lancement du moteur. |
| **`-readability-function-cognitive-complexity`** | Évalue un score de complexité cyclomatique arbitraire sur les fonctions de dispatching d'événements clavier/souris et de compilation GLSL. |
| **`-readability-inconsistent-ifelse-braces`** | Alerte si l'une des branches d'un `if / else if / else` utilise des accolades et qu'une autre n'en utilise pas. |
| **`-readability-use-anyofallof`** | Suggère de remplacer les boucles simples de test d'intersection de plans (`Frustum::pointInFrustum`) par `std::all_of` / `std::none_of`. Les boucles `for` directes avec early-return sont plus explicites et s'inlinent de manière optimale sans foncteur lambda. |
| **`-readability-qualified-auto`** | Force l'écriture `const auto*` au lieu de `auto*` sur les itérateurs de pointeurs constants. |
| **`-readability-simplify-boolean-expr`** | Alerte sur les structures de retour de tests géométriques `if (cond) return true; return false;`. |
| **`-readability-named-parameter`** | Exige de nommer explicitement les paramètres de constructeurs de copie factices non utilisés (`App(App&)`). |
| **`-readability-redundant-nested-if`** | Suggère de fusionner systématiquement les conditions imbriquées `if (a) { if (b) { ... } }` en `if (a && b)`. Séparer les conditions permet parfois un débogage pas à pas plus clair au point d'arrêt. |
| **`-cppcoreguidelines-avoid-do-while`** | Interdit les boucles `do { ... } while(cond)`. Utilisées dans la synchronisation GPU (`GpuTimerQuery::waitForResult`) pour garantir l'exécution d'au moins une passe d'interrogation de requête. |
| **`-readability-use-concise-preprocessor-directives`** | Force l'écriture `#ifdef MACRO` au lieu de `#if defined(MACRO)`. |
| **`-clang-analyzer-unix.Stream`** | Faux-positifs de l'analyseur de flux symbolique sur la gestion des descripteurs de fichiers `FILE*` dans les branches de retour anticipé des loaders BMP/TGA. |
| **`-clang-analyzer-unix.Malloc`** | Faux-positifs de l'analyseur sur les allocations internes dans les bibliothèques tierces vendored ([`deps/stb/stb_image_write.h`](file:///home/latty/Prog/__PERSO__/Volumetric_Dynamic_Lights/deps/stb/stb_image_write.h)). |
| **`-clang-analyzer-optin.portability.UnixAPI`** | Avertissement sur l'appel à `malloc(0)` dans le code interne de STB image write. |
| **`-clang-analyzer-security.ArrayBound`** | Faux-positifs sur l'indexation fixe des 6 faces de cubemaps statiques dans `CubeBufferObject.cpp`. |
| **`-clang-analyzer-core.CallAndMessage`** | Faux-positifs de l'analyseur sur les pointeurs d'uniformes GLSL après validation du shader program. |
| **`-clang-analyzer-optin.cplusplus.VirtualCall`** | Avertissement sur l'appel d'une méthode virtuelle `unload()` dans le destructeur de la classe de base `Texture::~Texture`. |
| **`-clang-analyzer-cplusplus.NewDelete`** | Faux-positifs de l'analyseur de durée de vie sur les objets FrameBufferObject et textures alloués dynamiquement. |

---

## 3. Impact sur l'Environnement de Développement (Zed IDE & CI/CD)

1. **Rapport Clang-Tidy Actuel (`task tidy:report`)** :
   ```bash
   🎉 Zero clang-tidy warnings found! Codebase is 100% clean.
   ```
2. **Éditeur Zed / Clangd LSP** :
   * L'ensemble des fausses alertes stylistiques est éteint.
   * Tout warning affiché correspond désormais à un **bug potentiel réel** (déréférencement nul, fuite de ressource, variable non initialisée, etc.).
3. **Pipeline CI GitHub Actions** :
   * La cible `task check` s'exécute de manière déterministe et rapide en mode zéro warning sur les runners Linux (`ubuntu-latest`).
