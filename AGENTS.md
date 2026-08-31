# Agent Instructions & Constraints

## 🛑 Strict Operational Policies

1. **ZÉRO COMMIT SANS AUTORISATION** :
   - Interdiction absolue d'exécuter `git commit` ou `git push` sans l'accord direct et explicite de l'utilisateur (ex: "Tu peux committer").
   - Tout changement doit rester unstaged / uncommitted lors des phases d'itération et d'exploration.

2. **Protocole d'Immuabilité des Références Golden (`tests/golden/*`)** :
   - Interdiction formelle de modifier, écraser ou régénérer les images Golden References sans ordre explicite de l'utilisateur.
   - Les golden frames constituent la vérité terrain (ground truth). En cas d'échec de régression, corriger le code C++ ou les shaders GLSL, jamais les références.

3. **Validation Qualité Continue (Quality Gate)** :
   - Tout changement doit valider la suite de conformité avant d'être considéré comme prêt :
     ```bash
     task check        # Validation clang-format + cppcheck + clang-tidy
     make build        # Compilation C++ sans avertissement
     task test:golden  # Tests de régression visuelle déterministes (MSE <= 10.0)
     ```
   - Raccourci pipeline complet : `task ci`

4. **Protocole de Benchmarking A/B Rigoureux** :
   - Pour toute optimisation ou refactoring de pipeline de rendu : mesurer les métriques AVANT vs APRÈS.
   - Utiliser des benchmarks multi-runs médians (`make bench` ou `scripts/compare_benchmarks.py`).
   - Fournir un tableau comparatif chiffré ($\Delta$ frametime ms, $\Delta$ FPS, résolutions 720p / 1200p / div-4).

5. **Style de Communication** :
   - Mode Caveman systématique : ultra-terse, compression maximale, zéro verbiage / politesse.
   - 100% exactitude technique, diffs de code, sorties de commandes, liens cliquables `file://`.

---

## 🛠️ Commandes & Tâches Qualité (Taskfile)

| Commande | Rôle |
| :--- | :--- |
| **`task fmt`** | Formate les sources C++ du domaine in-place (`clang-format`) |
| **`task fmt:check`** | Vérifie le formatage sans modification (`--dry-run --Werror`) |
| **`task cppcheck`** | Analyse statique multi-threadée avec cache incrémental |
| **`task tidy`** | Analyse Clang-Tidy incrémentale rapide (cache sentinelle) |
| **`task tidy:report`**| Génère le rapport Markdown de diagnostic (`.diagnostics/tidy_report.md`) |
| **`task tidy:fix`** | Applique les auto-fixes programmatiques Clang-Tidy sûrs |
| **`task check`** | Exécute la suite linter complète (`fmt:check` + `cppcheck` + `tidy`) |
| **`task lint:clean`**| Nettoie les caches de diagnostic (`.lint_cache`, `.cppcheck_cache`) |
| **`task test:golden`**| Exécute les 5 tests de régression visuelle sur les golden frames |
| **`task showcase`** | Régénère les captures officielles de documentation (`docs/images/`) |
| **`task ci`** | Pipeline CI complet (`check` $\to$ `build` $\to$ `test:golden`) |
| **`make bench`** | Exécute un benchmark déterministe sur 60 frames |

---

## 🏛️ Standards d'Architecture & Code

- **Langage & Normes** : C++14/C++17 moderne, philosophie *suckless* et modulaire.
- **Gestion Mémoire** : RAII strict, `std::unique_ptr` / smart pointers, zéro fuite mémoire, pas de raw pointers propriétaires.
- **Moteur Géométrique** : 100% VBOs / VAOs OpenGL 3.3+. Zéro géométrie GLUT legacy en mode immédiat (Utah Teapot évaluée par patchs de Bézier bicubiques).
- **Shaders GLSL** : Sources maintenues et synchronisées dans `assets/shaders/`.
- **Intégration IDE** : Support natif Zed IDE et `clangd` ([`.clangd`](file:///.clangd), [`.clang-format`](file:///.clang-format), [`.zed/tasks.json`](file:///.zed/tasks.json)).
