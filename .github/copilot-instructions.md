# Instructions & Project Memory

## Git & Commit Rules
- **NEVER commit without explicit user authorization, prior review, and validation.**
- All modifications must remain unstaged / uncommitted until the user explicitly issues a command to commit (e.g. "Tu peux committer").

## Benchmarking & Optimization Protocol
- **Strict A/B Benchmarking**: On every optimization or refactoring task, measure performance metrics BEFORE (reference milestone) vs AFTER (current refactored state) using multi-run median benchmarks across windowed and fullscreen configurations.
- Present a clear, quantitative evolution balance table ($\Delta$ frametime, $\Delta$ FPS) before requesting validation.

## Golden References & Visual Regression Protocol
- **NEVER create, overwrite, modify, or update Golden Reference images (`tests/golden/*`) without explicit, prior user authorization.**
- Golden reference images are strictly immutable baseline ground-truths.
- When visual regressions occur, diagnose and resolve the bug in code/shaders. Do NOT alter the reference images.

## Communication Style
- Always use ultra-compressed, terse Caveman Mode. Maximize token efficiency.
- 100% technical accuracy, diffs, command outputs, file links.
