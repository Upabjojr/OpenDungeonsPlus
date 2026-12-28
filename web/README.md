# OpenDungeons Plus in a browser

This folder holds what is needed to compile the game to WebAssembly with
[Emscripten](https://emscripten.org). The game is drawn with WebGL 2.

## Building

Linux or macOS with git, curl, CMake, Ninja and Python 3 with
[Pillow](https://pypi.org/project/pillow/) is needed, and about 6 GB of disk space.

```sh
web/build-deps.sh ~/od-web   # once: Emscripten, OGRE, CEGUI, Expat and the Boost libraries
web/build.sh ~/od-web        # after each change: the game and its data
python3 -m http.server --directory ~/od-web/site
```

Then open http://localhost:8000. Opening `index.html` directly doesn't work, as browsers only load
WebAssembly from a web server. `~/od-web/site` can be copied to any static web host; no special
HTTP headers are needed. Compressing `.wasm` and `.data` files on the server helps, as the first
download is around 110 MB.

Add `?loglevel=0` (everything) to `?loglevel=3` (only errors) to the address to choose what goes
to the console of the browser.

## What is different from the desktop game

- A game and its server run in the same page, so there are skirmishes against the AI, saved games,
  replays and the map editor, but no multiplayer over a network and no master server.
- There is no Python: the console only takes the native commands, and level scripts don't run.
- Settings, saves, replays and edited maps are kept in the browser's storage for the site.
  Clearing the site's data deletes them.
- The game always fills the page, and the resolution and fullscreen settings have no effect.
- Textures are reduced to 512 pixels to keep the download reasonable.
- Sounds are Ogg Vorbis files, which old versions of Safari cannot play.

## How it works

- `Web.cmake` replaces the desktop part of the main `CMakeLists.txt` when it is run by `emcmake`.
- `include/` and `src/` implement the parts of SFML and OIS that the game uses on top of the
  browser: Web Audio, mouse and keyboard events, and sockets that only reach the same page.
- There are no threads. `ODApplication` gives the browser one frame at a time, and the server is
  updated between frames (`ODServer::update`).
- `prepare_assets.py` copies the game data, shrinks the textures and turns the shaders into
  GLSL ES 3.00. Shaders therefore need to stay valid for both: float literals have to be written
  `1.0`, and the names of the variables passed from a vertex shader to a fragment shader have to
  match.
- `shell.html` is the page: loading progress, error messages and persistent storage.
