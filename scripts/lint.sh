#!/usr/bin/env bash
set -euo pipefail

CACHE_DIR=".lint_cache"
NPROC=$(nproc 2>/dev/null || echo 4)
BUILD_DIR="build"

if [ ! -f "$BUILD_DIR/compile_commands.json" ]; then
    mkdir -p "$BUILD_DIR"
    (cd "$BUILD_DIR" && cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON .. > /dev/null)
fi

mkdir -p "$CACHE_DIR"

# Invalidate cache if .clang-tidy changed
if [ -f .clang-tidy ]; then
    CURRENT_HASH=$(md5sum .clang-tidy | cut -d' ' -f1)
    if [ -f "$CACHE_DIR/.config_hash" ]; then
        SAVED_HASH=$(cat "$CACHE_DIR/.config_hash")
        if [ "$CURRENT_HASH" != "$SAVED_HASH" ]; then
            echo "⚙️  .clang-tidy modified, invalidating cache..."
            rm -rf "${CACHE_DIR:?}"/*
        fi
    fi
    echo "$CURRENT_HASH" > "$CACHE_DIR/.config_hash"
fi

FILES_TO_LINT=()
ALL_FILES=$(find OpenGL -type f -name "*.cpp" | sort && echo "main.cpp")

for f in $ALL_FILES; do
    SENTINEL="$CACHE_DIR/$f.linted"
    if [ ! -f "$SENTINEL" ] || [ "$f" -nt "$SENTINEL" ]; then
        FILES_TO_LINT+=("$f")
    fi
done

if [ ${#FILES_TO_LINT[@]} -eq 0 ]; then
    echo "✨ All files up to date in cache (0 files to lint)."
    exit 0
fi

echo "🔍 Linting ${#FILES_TO_LINT[@]} file(s) with clang-tidy ($NPROC parallel threads)..."

lint_single() {
    file="$1"
    sentinel="$CACHE_DIR/$file.linted"
    mkdir -p "$(dirname "$sentinel")"
    clang-tidy -p "$BUILD_DIR" --quiet "$file"
    touch "$sentinel"
    echo "✓ $file"
}
export -f lint_single
export CACHE_DIR
export BUILD_DIR

printf "%s\n" "${FILES_TO_LINT[@]}" | xargs -P "$NPROC" -I {} bash -c 'lint_single "$@"' _ {}
echo "✅ Clang-tidy linting complete!"
