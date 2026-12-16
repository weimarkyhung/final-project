# Hair We Go! v7 — 十根一植／階段髮型版

這份版本以 v6（C++ + WebAssembly）為基礎，依照使用者提供的 10 張髮量階段圖、光頭底圖和結算圖片製作。

## 玩法

- 遊戲 60 秒，點擊有效頭皮範圍一次植入 **10 根頭髮**（C++ 會在點擊周圍產生 10 個隨機髮根座標）。
- 開始後 **0～20 秒**：完全不會因速度不足掉髮。
- **20～40 秒**：每個完整的一秒區間，成功點擊少於 4 次，扣 **30 根**。
- **40～50 秒**：每秒少於 5 次，扣 **30 根**。
- **50～60 秒**：每秒少於 6 次，扣 **30 根**。
- 每秒獨立評估，例如 20～21 秒不足就扣 30 根，21～22 秒有達標則不扣。
- 髮量不會小於 0。同一個位置連點不會有過密懲罰。
- **最終分數 = 累計植入根數 − 掉落根數**。結算畫面顯示最終保留、累計植入、掉落，以及指定的結算圖片。
- 髮量視覺在 0、30、50、100、200、1000、1500、2000、3000、4000、4500 階段間漸變；不會真的在 DOM 繪製 4500 條永久髮絲，因此手機也較流暢。

## 檔案

- `game.cpp`：C++ 真正的遊戲邏輯／計分／掉髮與隨機植髮座標。
- `main.js`：網頁滑鼠與觸控操作、舞台插畫交疊、+10 動畫與結算；當 `.wasm` 未提供時可以使用 JavaScript 預覽模式（非 C++）。
- `index.html`：遊戲畫面、結算視窗。
- `assets/stage_*.webp`：11 張髮型階段圖片。
- `assets/result_mob.webp`：使用者提供的結算圖片。
- `build_windows.bat`、`build.sh`：Emscripten 編譯腳本。
- `tests/test_core.cpp`：C++ 規則測試。

## 在 Windows 測試

1. 把本專案放在資料夾（路徑盡量使用純英文），打開資料夾上方路徑列輸入 `cmd`。
2. 輸入：

```bat
call "C:\Users\Personal\OneDrive\Desktop\emsdk\emsdk-main\emsdk_env.bat"
build_windows.bat
python -m http.server 8000
```

3. 開啟 `http://localhost:8000/`。
4. 確認底部顯示 `C++ / WebAssembly`，才是 C++ 版。若顯示 JavaScript 預覽模式，需檢查 `wasm_core.js` / `wasm_core.wasm` 是否重新編譯並放在 `index.html` 同一層。
5. 使用者修改 `game.cpp` 後要再次執行 `build_windows.bat` 並 Commit 新產生的 `wasm_core.js` / `wasm_core.wasm`。

## GitHub Desktop 更新步驟

1. 在 `final-project` Repository 按 `Fetch origin`，若出現 `Pull origin` 也按一下。
2. 建議先建立 `hairwego-v7` 分支，避免覆蓋 `main` 上隊友的工作。
3. `Repository → Show in Explorer`，把 **本壓縮包內的 `index.html`、`main.js`、`game.cpp`、`build_windows.bat`、`build.sh` 和整個 `assets/` 中的新檔**複製到該 GitHub Repository 資料夾。
4. 重新編譯、先在 `localhost` 試玩；確認能遊玩、掉髮規則及結算圖片正確。
5. GitHub Desktop 左下角 Summary 輸入 `Add 10-hair planting and final results`，按 `Commit`。完成後再決定是否 `Publish branch`，經確認後合併回 `main`。
6. **本版本未直接修改任何遠端 GitHub Repository**；也未產出已編譯 `.wasm`（需要在使用者 Windows 安裝的 Emscripten 上產生）。

## 使用權限提醒

人物與結算圖片包含動畫作品角色，且多張階段圖片來自使用者提供的素材。若 Repository 是 Public 或已啟用公開 GitHub Pages，提交圖片會構成公開發布；請先確認使用授權。沒有授權時建議只在本機或非公開課堂環境使用這些素材，或改成原創／授權圖片。
