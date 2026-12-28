#!/bin/bash
# Fetches Emscripten and builds the libraries the browser version of the game is linked with.
# Usage: web/build-deps.sh <work folder>
# Needs git, curl, cmake, ninja and python3, about 6 GB of disk space. Only has to be run once.
# What is already there is kept: remove a library's b-* folder to have it configured again.

set -euo pipefail

if [ $# -ne 1 ]; then
    echo "Usage: $0 <work folder>" >&2
    exit 1
fi

EMSDK_VERSION=7.0.5
OGRE_VERSION=v13.6.5
# The CEGUI fork the game needs on every platform
CEGUI_BRANCH=scissors_test_disabled
CEGUI_COMMIT=d8c7290c0eabc62e4319af4168a81757c6267403
EXPAT_VERSION=R_2_6_4
GLM_VERSION=0.9.9.8
BOOST_VERSION=1.83.0
BOOST_FOLDER=boost_1_83_0
BOOST_SHA256=c0685b68dd44cc46574cce86c4e17c0f611b15e195be9848dfd0769a0a207628

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1"
WORK_DIR="$(cd "$1" && pwd)"
PREFIX="$WORK_DIR/install"
JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
FLAGS="-O2 -fwasm-exceptions"

cd "$WORK_DIR"

# --- Sources ---------------------------------------------------------------

# fetch_source <folder> <repository> <tag or branch>
fetch_source()
{
    if [ ! -d "$1" ]; then
        GIT_LFS_SKIP_SMUDGE=1 git clone --quiet --depth 1 --branch "$3" "$2" "$1.part"
        mv "$1.part" "$1"
    fi
}

fetch_source emsdk https://github.com/emscripten-core/emsdk "$EMSDK_VERSION"
fetch_source ogre https://github.com/OGRECave/ogre "$OGRE_VERSION"
fetch_source expat https://github.com/libexpat/libexpat "$EXPAT_VERSION"
fetch_source glm https://github.com/g-truc/glm "$GLM_VERSION"
fetch_source cegui https://github.com/tomluchowski/cegui "$CEGUI_BRANCH"
if [ "$(git -C cegui rev-parse HEAD)" != "$CEGUI_COMMIT" ]; then
    git -C cegui fetch --quiet --depth 1 origin "$CEGUI_COMMIT"
    git -C cegui checkout --quiet "$CEGUI_COMMIT"
fi

if [ ! -d "$BOOST_FOLDER" ]; then
    curl --fail --silent --show-error --location --output boost.tar.gz \
        "https://archives.boost.io/release/$BOOST_VERSION/source/$BOOST_FOLDER.tar.gz"
    python3 - "$BOOST_SHA256" <<'PYTHON'
import hashlib
import sys
with open('boost.tar.gz', 'rb') as archive:
    if hashlib.sha256(archive.read()).hexdigest() != sys.argv[1]:
        sys.exit('boost.tar.gz is not the expected file')
PYTHON
    mkdir -p boost.part
    tar -xzf boost.tar.gz -C boost.part "$BOOST_FOLDER/boost" "$BOOST_FOLDER/libs/filesystem" \
        "$BOOST_FOLDER/libs/program_options" "$BOOST_FOLDER/libs/system"
    mv "boost.part/$BOOST_FOLDER" "$BOOST_FOLDER"
    rmdir boost.part
fi

# --- Patches (harmless when applied again) ---------------------------------

# patch_source <file> <sed -E expression> <text that has to be there afterwards>
patch_source()
{
    if ! grep -qF "$3" "$1"; then
        sed -E "$2" "$1" > "$1.patched"
        mv "$1.patched" "$1"
        grep -qF "$3" "$1" || { echo "Could not patch $1" >&2; exit 1; }
    fi
}

# Recent versions of Emscripten want these callbacks to return a bool
patch_source ogre/RenderSystems/GLSupport/src/EGL/Emscripten/OgreEmscriptenEGLWindow.cpp \
    's/^    int (EmscriptenEGLWindow::context(Lost|Restored)Callback)/    EM_BOOL \1/' \
    'EM_BOOL EmscriptenEGLWindow::contextLostCallback'
# It copied a string that a static library may only initialise later
patch_source ogre/Components/RTShaderSystem/src/OgreShaderGenerator.cpp \
    's/^(String ShaderGenerator::DEFAULT_SCHEME_NAME +=) MSN_SHADERGEN;/\1 "ShaderGeneratorDefaultScheme";/' \
    '"ShaderGeneratorDefaultScheme"'
# CEGUI doesn't know the platform, which is close enough to Linux
for file in DynamicModule SimpleTimer; do
    patch_source "cegui/cegui/src/$file.cpp" \
        's/defined\(__linux__\) \|\|/defined(__linux__) || defined(__EMSCRIPTEN__) ||/' \
        '__EMSCRIPTEN__'
done

# --- Emscripten, with its own builds of FreeType and zlib ------------------

if [ ! -f emsdk/upstream/emscripten/emcc ]; then
    emsdk/emsdk install "$EMSDK_VERSION"
    emsdk/emsdk activate "$EMSDK_VERSION"
fi
# shellcheck disable=SC1091
. emsdk/emsdk_env.sh

SYSROOT="$EMSDK/upstream/emscripten/cache/sysroot"
FREETYPE_LIB="$SYSROOT/lib/wasm32-emscripten/libfreetype-legacysjlj.a"
ZLIB_LIB="$SYSROOT/lib/wasm32-emscripten/libz.a"
embuilder build freetype-legacysjlj zlib

# --- Libraries -------------------------------------------------------------

# configure <build folder> <source folder> <options>...
configure()
{
    local build="$1" source="$2"
    shift 2
    if [ ! -f "$build/build.ninja" ]; then
        emcmake cmake -S "$source" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_INSTALL_PREFIX="$PREFIX" "$@"
    fi
}

configure b-expat expat/expat \
    -DCMAKE_C_FLAGS="$FLAGS" \
    -DEXPAT_BUILD_TOOLS=OFF -DEXPAT_BUILD_EXAMPLES=OFF -DEXPAT_BUILD_TESTS=OFF \
    -DEXPAT_SHARED_LIBS=OFF
cmake --build b-expat --target install

if [ ! -f "$PREFIX/lib/libboost_filesystem.a" ]; then
    mkdir -p b-boost "$PREFIX/include" "$PREFIX/lib"
    cp -R "$BOOST_FOLDER/boost" "$PREFIX/include"
    BOOST_FLAGS="$FLAGS -std=gnu++14 -w -DBOOST_ALL_NO_LIB -I$WORK_DIR/$BOOST_FOLDER"
    BOOST_FLAGS="$BOOST_FLAGS -DBOOST_FILESYSTEM_SOURCE -DBOOST_FILESYSTEM_NO_CXX20_ATOMIC_REF"
    export BOOST_FLAGS
    for library in filesystem program_options system; do
        rm -rf "b-boost/$library"
        mkdir "b-boost/$library"
        # shellcheck disable=SC2016
        find "$WORK_DIR/$BOOST_FOLDER/libs/$library/src" -maxdepth 1 -name '*.cpp' \
            ! -name 'windows_*' ! -name 'winmain.cpp' -print0 | \
            (cd "b-boost/$library" && xargs -0 -n 1 -P "$JOBS" sh -c 'em++ $BOOST_FLAGS -c "$0"')
        emar rcs "b-boost/libboost_$library.a" "b-boost/$library"/*.o
    done
    cp b-boost/libboost_program_options.a b-boost/libboost_system.a "$PREFIX/lib"
    # The last one, as it tells that everything is there
    cp b-boost/libboost_filesystem.a "$PREFIX/lib"
fi

configure b-ogre ogre \
    -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
    -DOGRE_BUILD_DEPENDENCIES=OFF -DOGRE_BUILD_SAMPLES=OFF -DOGRE_BUILD_TOOLS=OFF \
    -DOGRE_INSTALL_SAMPLES=OFF -DOGRE_INSTALL_DOCS=OFF -DOGRE_INSTALL_PDB=OFF \
    -DOGRE_BUILD_COMPONENT_JAVA=OFF -DOGRE_BUILD_COMPONENT_PYTHON=OFF \
    -DOGRE_BUILD_COMPONENT_CSHARP=OFF -DOGRE_BUILD_COMPONENT_PROPERTY=OFF \
    -DOGRE_BUILD_COMPONENT_MESHLODGENERATOR=OFF -DOGRE_BUILD_COMPONENT_OVERLAY_IMGUI=OFF \
    -DOGRE_BUILD_COMPONENT_BULLET=OFF -DOGRE_BUILD_PLUGIN_DOT_SCENE=OFF \
    -DOGRE_BUILD_PLUGIN_ASSIMP=OFF -DOGRE_BUILD_PLUGIN_EXRCODEC=OFF \
    -DOGRE_BUILD_PLUGIN_GLSLANG=OFF -DOGRE_BUILD_PLUGIN_RSIMAGE=OFF \
    -DOGRE_BUILD_RENDERSYSTEM_GLES2=ON -DOGRE_CONFIG_ENABLE_GLES3_SUPPORT=ON \
    -DFREETYPE_FOUND=TRUE \
    -DFREETYPE_INCLUDE_DIR_ft2build="$SYSROOT/include/freetype2" \
    -DFREETYPE_INCLUDE_DIR_freetype2="$SYSROOT/include/freetype2" \
    -DFREETYPE_LIBRARY_RELEASE="$FREETYPE_LIB" \
    -DZLIB_INCLUDE_DIR="$SYSROOT/include" -DZLIB_LIBRARY="$ZLIB_LIB"
cmake --build b-ogre --target install

configure b-cegui cegui \
    -DCMAKE_C_FLAGS="$FLAGS -w -DEMSCRIPTEN=1" -DCMAKE_CXX_FLAGS="$FLAGS -w -DEMSCRIPTEN=1" \
    -DCMAKE_FIND_ROOT_PATH="$PREFIX;$SYSROOT" -DCMAKE_PREFIX_PATH="$PREFIX" \
    -DOGRE_DIR="$PREFIX/lib/OGRE/cmake" \
    -DCMAKE_PROJECT_INCLUDE="$SCRIPT_DIR/cmake/zlib-target.cmake" \
    -DCEGUI_BUILD_STATIC_CONFIGURATION=ON -DCEGUI_BUILD_STATIC_FACTORY_MODULE=ON \
    -DCEGUI_BUILD_RENDERER_OGRE=ON -DCEGUI_BUILD_RENDERER_OPENGL=OFF \
    -DCEGUI_BUILD_RENDERER_OPENGL3=OFF -DCEGUI_BUILD_RENDERER_OPENGLES=OFF \
    -DCEGUI_BUILD_RENDERER_NULL=OFF -DCEGUI_BUILD_XMLPARSER_EXPAT=ON \
    -DCEGUI_BUILD_XMLPARSER_LIBXML2=OFF -DCEGUI_BUILD_XMLPARSER_RAPIDXML=OFF \
    -DCEGUI_BUILD_IMAGECODEC_TGA=ON -DCEGUI_BUILD_IMAGECODEC_FREEIMAGE=OFF \
    -DCEGUI_BUILD_IMAGECODEC_STB=OFF -DCEGUI_BUILD_LUA_MODULE=OFF \
    -DCEGUI_BUILD_PYTHON_MODULES=OFF -DCEGUI_SAMPLES_ENABLED=OFF \
    -DEXPAT_H_PATH="$PREFIX/include" -DEXPAT_LIB="$PREFIX/lib/libexpat.a" \
    -DGLM_H_PATH="$WORK_DIR/glm" -DCEGUI_HAS_FREETYPE=ON \
    -DFREETYPE_H_PATH_ft2build="$SYSROOT/include/freetype2" \
    -DFREETYPE_H_PATH_ftconfig="$SYSROOT/include/freetype2" -DFREETYPE_LIB="$FREETYPE_LIB" \
    -DBoost_INCLUDE_DIR="$PREFIX/include"
cmake --build b-cegui --target CEGUIBase-0_Static CEGUIOgreRenderer-0_Static \
    CEGUIExpatParser_Static CEGUICoreWindowRendererSet_Static CEGUITGAImageCodec_Static

echo "Done. Now run $SCRIPT_DIR/build.sh $WORK_DIR"
