# Hair We Go! v5 — 極簡介面版

保留原本的 60 秒點擊植髮遊戲，使用你上傳的高清光頭圖 `assets/saitama.webp` 作為**不帶頭髮的底圖**。每次點擊由程式新增 1 根黑色髮絲；所有頭髮**粗細固定**，長度、方向、彎曲度各有變化。

## 此版和 v4 的差異
- 移除右側整欄遊戲說明、文獻介紹、掉髮統計、排行榜說明與速度文字區塊。
- 僅保留植髮數量、簡易剩餘時間、開始／重置、結算視窗與精簡模式標記。
- **移除重複點同一位置的過密掉髮規則**；滑鼠同一位置連點可以持續增加數量。
- 保留 60 秒倒數與**速度不足掉髮**：最近 4 秒至少 6 / 8 / 10 / 12 根（四階段），未達門檻連續 2 秒時掉 3 根；初始 4 秒緩衝，每次升階另外 2 秒緩衝。
- C++ 的有效頭皮多邊形與 WebAssembly 函式介面沿用 v4，可用 `build_windows.bat` 編譯。
- 新高清圖 1872×2048，自動縮小至原先座標系 1012×1107，點擊區域無需重畫。

## Windows 使用方式
1. 打開專案資料夾，確認 `index.html`、`main.js`、`game.cpp`、`build_windows.bat`、`assets/saitama.webp` 都存在。
2. 在資料夾路徑列輸入 `cmd`，開啟 CMD。
3. 執行 `call "C:\Users\Personal\OneDrive\Desktop\emsdk\emsdk-main\emsdk_env.bat"`（如果你把 SDK 搬家，請修改實際路徑）。
4. 執行 `build_windows.bat`，產生 **新版** `wasm_core.js` 和 `wasm_core.wasm`。
5. 執行 `python -m http.server 8000`，在瀏覽器開啟 `http://localhost:8000`。
6. 下方應顯示 `C++ / WebAssembly`。若是 `JavaScript 預覽（非 C++）`，表示尚未載入 C++ 核心。

## GitHub 更新（只供私人課堂展示）
- 建議先在 GitHub Desktop 建立分支 `minimal-v5-art`，避免直接覆蓋 `main` 上其他組員修改。
- 更新 5 個原始檔：`index.html`、`main.js`、`game.cpp`、`build_windows.bat`、`assets/saitama.webp`。
- **重新編譯後**更新 `wasm_core.js`、`wasm_core.wasm`，再 Commit／Push。
- 角色圖像有版權，只供受限制的課堂測試；如果 Repository 或 GitHub Pages 是 Public，不要把這張圖片上傳公開版本。

## 本地測試
可在有 g++ 的電腦執行：`g++ -std=c++17 test_core.cpp -o test_core.exe`，然後執行 `test_core.exe`，驗證可重複同點植髮、速度懲罰及時間結束。
