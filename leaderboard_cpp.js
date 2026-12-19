// ==UserScript==
// @name         Hair We Go! 排行榜（C++ 核心）
// @namespace    hair-we-go-leaderboard
// @version      1.0.0
// @description  在不修改原始遊戲檔案的情況下加入線上排行榜。
// @match        http://localhost/*
// @match        https://weimarkyhung.github.io/final-project/*
// @grant        none
// @run-at       document-idle
// @noframes
// ==/UserScript==

(() => {
  'use strict';

  // Tampermonkey 的 @match 忽略連接埠；只在預期的本機連接埠執行。
  if (location.hostname === 'localhost' && location.port !== '8000') return;

  // 【設定位置】建立 Supabase 專案後，填入專案網址與可公開使用的 publishable / anon key。
  // 不要填入 service_role key；它會繞過資料庫的存取限制。
  const SUPABASE_URL = 'https://rqjqopthruajxjmlsraa.supabase.co';
  const SUPABASE_PUBLIC_KEY = 'sb_publishable_R8jwDA-RwiIUUNMfl14p5Q_UFuPVii2';
  const TABLE = 'hair_leaderboard';
  const MAX_SCORE = 1000000;
  const NAME_KEY = 'hair-we-go-leaderboard-name';

  // 僅在原遊戲的主要元素都存在時啟動。
  const app = document.querySelector('main.app');
  const overlay = document.getElementById('overlay');
  const result = document.getElementById('finalCount');
  const again = document.getElementById('again');
  if (!app || !overlay || !result || !again || document.getElementById('hwg-board')) return;

  // 額外的排行榜核心以 C++ 撰寫，這裡只負責載入 WebAssembly。
  const coreUrl = new URL('leaderboard_core.wasm', document.currentScript.src);
  const coreReady = fetch(coreUrl)
    .then(response => {
      if (!response.ok) throw new Error('WebAssembly HTTP ' + response.status);
      return response.arrayBuffer();
    })
    .then(bytes => WebAssembly.instantiate(bytes, {}))
    .then(result => result.instance.exports)
    .catch(error => {
      console.error('排行榜核心載入失敗', error);
      return null;
    });

  const style = document.createElement('style');
  style.textContent = `
    #hwg-board { margin-top: 6px; padding: 20px; border: 1px solid #8d7148; border-radius: 18px; background: #211e27; color: #faf7f3; box-shadow: 0 12px 32px #0005; }
    #hwg-board * { box-sizing: border-box; }
    #hwg-board h2 { margin: 0; font-size: 22px; color: #ffd987; }
    #hwg-board .hwg-heading { display: flex; justify-content: space-between; align-items: center; gap: 10px; flex-wrap: wrap; }
    #hwg-board .hwg-subtitle { margin: 5px 0 16px; color: #c9c2c3; font-size: 13px; }
    #hwg-board label { display: block; margin-bottom: 6px; font-size: 14px; font-weight: 700; }
    #hwg-board .hwg-form { display: flex; gap: 8px; flex-wrap: wrap; }
    #hwg-board input { flex: 1 1 160px; min-width: 0; padding: 11px 12px; border: 1px solid #8d7b69; border-radius: 10px; color: #fff; background: #15141a; font: inherit; }
    #hwg-board button, #hwg-result-link { border-radius: 10px; padding: 10px 14px; font-size: 14px; font-weight: 800; }
    #hwg-board .hwg-submit, #hwg-result-link { background: #ffd987; color: #271a1b; }
    #hwg-board .hwg-refresh { background: #3a363e; color: #fcf6ec; }
    #hwg-board .hwg-status { min-height: 1.4em; margin: 9px 0; color: #e4cda7; font-size: 13px; overflow-wrap: anywhere; }
    #hwg-board ol { margin: 8px 0 0; padding: 0; list-style: none; }
    #hwg-board li { display: grid; grid-template-columns: 2em minmax(0,1fr) auto; gap: 8px; align-items: baseline; padding: 9px 0; border-top: 1px solid #ffffff20; font-size: 14px; }
    #hwg-board .hwg-rank { color: #ffd987; font-weight: 800; }
    #hwg-board .hwg-name { overflow-wrap: anywhere; }
    #hwg-board .hwg-score { white-space: nowrap; font-variant-numeric: tabular-nums; font-weight: 800; }
    #hwg-board .hwg-empty { color: #b1a4a8; font-size: 14px; }
    #hwg-result-link { margin-top: 8px; }
    @media (max-width: 540px) { #hwg-board { padding: 15px; } }
  `;
  document.head.append(style);

  // 只新增元件與事件監聽，不替換或修改遊戲原本的函式。
  const board = document.createElement('section');
  board.id = 'hwg-board';
  board.setAttribute('aria-labelledby', 'hwg-title');
  board.innerHTML = `
    <div class="hwg-heading"><h2 id="hwg-title">🏆 植髮排行榜</h2><button type="button" class="hwg-refresh">更新排行</button></div>
    <p class="hwg-subtitle">依留下的頭髮數排名，顯示前 10 名。</p>
    <label for="hwg-name">你的暱稱（最多 20 個字元）</label>
    <div class="hwg-form"><input id="hwg-name" type="text" maxlength="20" autocomplete="nickname" placeholder="輸入暱稱"><button type="button" class="hwg-submit" disabled>完成遊戲後提交成績</button></div>
    <p class="hwg-status" role="status" aria-live="polite"></p>
    <ol aria-label="排行榜前十名"></ol><p class="hwg-empty"></p>`;
  app.append(board);
  const nameInput = board.querySelector('input');
  const submitButton = board.querySelector('.hwg-submit');
  const refreshButton = board.querySelector('.hwg-refresh');
  const status = board.querySelector('.hwg-status');
  const list = board.querySelector('ol');
  const empty = board.querySelector('.hwg-empty');
  const resultLink = document.createElement('button');
  resultLink.type = 'button';
  resultLink.id = 'hwg-result-link';
  resultLink.textContent = '查看排行榜與提交成績';
  again.after(resultLink);
  resultLink.addEventListener('click', () => {
    board.scrollIntoView({ behavior: 'smooth', block: 'start' });
    nameInput.focus({ preventScroll: true });
  });
  try { nameInput.value = localStorage.getItem(NAME_KEY) || ''; } catch (_) { /* 瀏覽器可能停用儲存空間。 */ }

  let endpoint = '';
  try {
    const url = new URL(SUPABASE_URL);
    if (url.protocol === 'https:' && url.hostname.endsWith('.supabase.co') && (SUPABASE_PUBLIC_KEY.startsWith('sb_publishable_') || SUPABASE_PUBLIC_KEY.startsWith('eyJ'))) {
      endpoint = url.origin + '/rest/v1/' + TABLE;
    }
  } catch (_) { /* 尚未設定，畫面會提示。 */ }
  const headers = { apikey: SUPABASE_PUBLIC_KEY };
  // 舊式 anon JWT 需作為 Bearer token；新版 publishable key 只放在 apikey。
  if (SUPABASE_PUBLIC_KEY.startsWith('eyJ')) headers.Authorization = 'Bearer ' + SUPABASE_PUBLIC_KEY;
  let pendingScore = null;
  let submitted = false;
  let submitting = false;
  let round = 0;
  let coreState = 'loading';
  coreReady.then(core => {
    coreState = core ? 'ready' : 'failed';
    if (!core) message('排行榜核心載入失敗，請重新整理頁面。');
    updateSubmit();
  });

  function message(text) { status.textContent = text; }
  function updateSubmit() {
    submitButton.disabled = coreState !== 'ready' || pendingScore === null || submitted || submitting;
    submitButton.textContent = coreState === 'failed' ? '排行榜暫時無法使用' : coreState === 'loading' ? '載入排行榜中…' : submitting ? '提交中…' : submitted ? '本局已提交' : pendingScore === null ? '完成遊戲後提交成績' : '提交 ' + pendingScore.toLocaleString('zh-TW') + ' 根';
  }

  // 監聽原遊戲結算視窗；分數文字由原遊戲先更新，再顯示結算視窗。
  const observer = new MutationObserver(() => {
    if (overlay.classList.contains('show')) {
      if (pendingScore !== null) return;
      const raw = result.textContent.trim();
      if (!/^\d[\d,]*\s*根$/.test(raw)) {
        message('無法讀取本局成績，請確認遊戲版本。');
        return;
      }
      const score = Number(raw.replace(/[^\d]/g, ''));
      if (!Number.isSafeInteger(score) || score < 0 || score > MAX_SCORE) {
        message('本局成績超出可提交的範圍。');
        return;
      }
      round += 1;
      pendingScore = score;
      submitted = false;
      message('本局 ' + score.toLocaleString('zh-TW') + ' 根；輸入暱稱後即可提交。');
      updateSubmit();
    } else {
      pendingScore = null;
      submitted = false;
      updateSubmit();
    }
  });
  observer.observe(overlay, { attributes: true, attributeFilter: ['class'] });

  // 網站公開金鑰只提供受資料庫權限限制的匿名存取。
  async function refresh() {
    if (!endpoint) {
      empty.textContent = '尚未設定排行榜連線，請先填入 Supabase 專案網址和公開金鑰。';
      return;
    }
    refreshButton.disabled = true;
    try {
      const query = '?select=player_name,score,created_at&order=score.desc,created_at.asc&limit=10';
      const response = await fetch(endpoint + query, { headers, cache: 'no-store' });
      if (!response.ok) throw new Error('HTTP ' + response.status);
      const rows = await response.json();
      if (!Array.isArray(rows)) throw new Error('資料格式錯誤');
      const core = await coreReady;
      if (!core) { empty.textContent = '排行榜核心載入失敗，請稍後重試。'; return; }
      // 資料庫提供候選紀錄，C++ 依分數及同分時的提交時間排序。
      core.leaderboard_clear();
      for (const row of rows) {
        const score = Number(row.score), submittedAt = Date.parse(row.created_at);
        if (!core.score_valid(score) || !Number.isFinite(submittedAt) || core.leaderboard_add(score, submittedAt) < 0)
          throw new Error('無效的排行榜紀錄');
      }
      const orderedRows = Array.from({ length: core.leaderboard_count() },
        (_, rank) => rows[core.leaderboard_index(rank)]);
      list.replaceChildren();
      orderedRows.forEach((row, index) => {
        const item = document.createElement('li');
        const rank = document.createElement('span');
        const name = document.createElement('span');
        const score = document.createElement('span');
        rank.className = 'hwg-rank'; rank.textContent = String(index + 1);
        name.className = 'hwg-name'; name.textContent = String(row.player_name ?? '');
        score.className = 'hwg-score'; score.textContent = Number(row.score).toLocaleString('zh-TW') + ' 根';
        item.append(rank, name, score);
        list.append(item);
      });
      empty.textContent = rows.length ? '' : '目前還沒有成績，來當第一名吧！';
    } catch (_) {
      empty.textContent = '暫時無法讀取排行榜，請檢查網路、連線設定與資料庫權限。';
    } finally { refreshButton.disabled = false; }
  }

  refreshButton.addEventListener('click', refresh);
  submitButton.addEventListener('click', async () => {
    if (pendingScore === null || submitted || submitting) return;
    if (!endpoint) { message('尚未設定排行榜連線，請先填入 Supabase 專案網址和公開金鑰。'); return; }
    const playerName = nameInput.value.trim();
    if (!playerName || Array.from(playerName).length > 20) { message('請輸入 1 至 20 個字元的暱稱。'); nameInput.focus(); return; }
    const core = await coreReady;
    if (!core) { message('排行榜核心載入失敗，請重新整理頁面。'); return; }
    // 載入期間可能已開始新一局，或另一個點擊已在送出。
    if (pendingScore === null || submitted || submitting) return;
    const score = pendingScore;
    if (!core.score_valid(score)) { message('本局成績超出可提交的範圍。'); return; }
    const encodedName = new TextEncoder().encode(playerName);
    if (encodedName.length > core.name_buffer_capacity()) {
      message('請輸入 1 至 20 個字元的暱稱。'); return;
    }
    // C++ 驗證 UTF-8 與字元數；JS 只負責把瀏覽器文字轉成位元組。
    new Uint8Array(core.memory.buffer, core.name_buffer(), encodedName.length).set(encodedName);
    if (!core.name_valid(encodedName.length)) {
      message('暱稱格式不正確，請重新輸入。'); nameInput.focus(); return;
    }
    const submittingRound = round;
    try { localStorage.setItem(NAME_KEY, playerName); } catch (_) { /* 不影響成績提交。 */ }
    submitting = true;
    updateSubmit();
    try {
      const response = await fetch(endpoint, {
        method: 'POST', headers: { ...headers, 'Content-Type': 'application/json', Prefer: 'return=minimal' },
        body: JSON.stringify({ player_name: playerName, score })
      });
      if (!response.ok) {
        // 伺服器明確拒絕請求時沒有寫入，可以修正設定後重試。
        if (round === submittingRound) message('提交失敗（HTTP ' + response.status + '），請檢查設定後重試。');
        return;
      }
      if (round === submittingRound) { submitted = true; message('成績已提交！'); }
      await refresh();
    } catch (_) {
      // 網路中斷時無法知道伺服器是否已寫入，鎖定本局以避免重複送出。
      if (round === submittingRound) { submitted = true; message('提交結果無法確認；請更新排行榜查看，避免重複提交。'); }
    } finally { submitting = false; updateSubmit(); }
  });
  refresh();
})();
