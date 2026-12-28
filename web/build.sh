#!/bin/bash
# Builds the browser version of the game. Needs what web/build-deps.sh prepared in the same folder.
# Usage: web/build.sh <work folder>
# The result, <work folder>/site, can be served by any web server.

set -euo pipefail

if [ $# -ne 1 ]; then
    echo "Usage: $0 <work folder>" >&2
    exit 1
fi

SOURCE_DIR="$(cd "$(dirname "$0")/.." && pwd)"
WORK_DIR="$(cd "$1" && pwd)"
SITE_DIR="$WORK_DIR/site"

# shellcheck disable=SC1091
. "$WORK_DIR/emsdk/emsdk_env.sh"

emcmake cmake -S "$SOURCE_DIR" -B "$WORK_DIR/b-game" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DOD_WEB_DEPS="$WORK_DIR"
cmake --build "$WORK_DIR/b-game"

mkdir -p "$SITE_DIR"
python3 "$SOURCE_DIR/web/prepare_assets.py" --source "$SOURCE_DIR" \
    --ogre-media "$WORK_DIR/install/share/OGRE/Media" \
    --data "$WORK_DIR/assets" --music "$SITE_DIR/music"

(cd "$SITE_DIR" && "$EMSDK/upstream/emscripten/tools/file_packager" assets.data \
    --preload "$WORK_DIR/assets@/opendungeons" --js-output=assets.js)

cp "$WORK_DIR/b-game/opendungeons-plus.js" "$WORK_DIR/b-game/opendungeons-plus.wasm" "$SITE_DIR"
cp "$SOURCE_DIR/web/shell.html" "$SITE_DIR/index.html"

echo "Done. To play: python3 -m http.server --directory $SITE_DIR"
