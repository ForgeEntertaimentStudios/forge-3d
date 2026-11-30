#!/usr/bin/env bash
# FORGE 3D — local syntax check for files changed by Forge.
# Catches type errors / missing includes before pushing to CI.
# Usage: tools/forge_syntax_check.sh editor/animation/forge_timeline.cpp [more files...]
set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

STUBS="$ROOT/.forge-stubs"
mkdir -p "$STUBS/core"

# Build-time generated headers don't exist in a source checkout; stub what we need.
if [ ! -f "$STUBS/core/version_generated.gen.h" ]; then
cat > "$STUBS/core/version_generated.gen.h" <<'EOF'
#define GODOT_VERSION_MAJOR 4
#define GODOT_VERSION_MINOR 7
#define GODOT_VERSION_PATCH 2
#define GODOT_VERSION_STATUS "stable"
#define GODOT_VERSION_BUILD "forge"
#define GODOT_VERSION_NAME "Forge 3D"
#define GODOT_VERSION_SHORT_NAME "Forge 3D"
#define GODOT_VERSION_MODULE_CONFIG ""
#define GODOT_VERSION_WEBSITE "https://forge3d.local"
#define GODOT_VERSION_DOCS_BRANCH "4.7"
#define GODOT_VERSION_TIMESTAMP 0
EOF
fi

INC=(-I. -I"$STUBS" -Icore -Iscene -Iservers -Idrivers -Ieditor -Imodules -Iplatform -Ithirdparty/freetype/include)
DEF=(-DGLES3_ENABLED -DVULKAN_ENABLED -DTOOLS_ENABLED -DDEBUG_ENABLED)

RC=0
for f in "$@"; do
  echo "== $f"
  if clang++ -std=c++17 -fsyntax-only -fno-exceptions -w "${INC[@]}" "${DEF[@]}" "$f"; then
    echo "   OK"
  else
    echo "   FAIL"
    RC=1
  fi
done
exit $RC
