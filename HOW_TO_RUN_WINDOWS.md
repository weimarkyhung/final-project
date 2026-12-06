# Hair We Go! Windows setup

These are the originally uploaded game.cpp and HTML files. The webpage was renamed to `index.html`. The new `build_windows.bat` is for Windows CMD, while `build.sh` is for bash.

## 1. Open CMD in this project folder
Use File Explorer, open this folder, type `cmd` into its address bar, press Enter.

## 2. Activate Emscripten in the **same** CMD window
If the Emscripten SDK is still in the location shown in your earlier screenshot:

```bat
call "C:\Users\Personal\OneDrive\Desktop\emsdk\emsdk-main\emsdk_env.bat"
emcc --version
```

If it has moved, replace the path with the directory containing emsdk_env.bat.

## 3. Build

```bat
build_windows.bat
```

Expected additional files:

- wasm_core.js
- wasm_core.wasm

## 4. Run a local server

```bat
python -m http.server 8000
```

Open `http://localhost:8000/` in a browser. On the right, the label should read `✓ 真正的 C++ / WebAssembly 核心`.

If it shows `網頁試玩模式（JavaScript）`, the page is **not** using C++ even if its UI still works. Check for `wasm_core.js` and `wasm_core.wasm`, reload and inspect Chrome DevTools (F12 -> Console / Network).

## 5. Optional: Run a C++ native console test

If you have g++ available:

```bat
g++ -std=c++17 -DNATIVE_TEST game.cpp -o core_test.exe
core_test.exe
```

Expected:

```text
Outside scalp accepted? 0
Inside scalp accepted? 1
Hair count: 1, seconds left: 59
```

## Important

- Open the webpage via `http://localhost:8000/`, **not** by double-clicking the HTML file.
- `wasm_core.js` and `wasm_core.wasm` are generated outputs. They are not included in this ZIP, because they need Emscripten to be compiled.
- If the professor requires a Windows `.exe`, confirm whether WebAssembly counts. A native console test can be built separately from the same game.cpp.
- The page includes a JavaScript preview fallback; wait until the right-hand engine status explicitly confirms C++ / WebAssembly before presenting or playing it as the C++ version.
