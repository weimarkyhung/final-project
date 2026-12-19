// Hair We Go! 排行榜核心。網頁 UI、網路與資料庫由 JavaScript 處理。
// 不依賴標準函式庫，可獨立編譯為 WebAssembly。
namespace {
constexpr int kMaxScore = 1000000;
constexpr int kMaxRows = 10;
constexpr int kMaxNameBytes = 80; // 20 個 Unicode 字元，每個最多 4 個位元組
unsigned char name_bytes[kMaxNameBytes];
struct Entry { int score; double timestamp; int original_index; };
Entry ranked[kMaxRows];
int row_count = 0;
}

extern "C" {

// 接收浮點數避免 JavaScript 傳入超大數值時先被轉成 32 位元整數。
// 範圍判斷放在轉型之前，也會拒絕 NaN 和正負無窮大。
int score_valid(double score) {
  return score >= 0 && score <= kMaxScore && score == static_cast<int>(score);
}

// JS 使用 TextEncoder 將已去除前後空白的暱稱寫入這個緩衝區。
unsigned char* name_buffer() { return name_bytes; }
int name_buffer_capacity() { return kMaxNameBytes; }

// 驗證 UTF-8，計算 Unicode code point；拒絕空值、格式錯誤及超過 20 個字元。
int name_valid(int length) {
  if (length <= 0 || length > kMaxNameBytes) return 0;
  int count = 0;
  for (int i = 0; i < length;) {
    unsigned char first = name_bytes[i];
    unsigned int codepoint;
    int width;
    if (first <= 0x7f) { codepoint = first; width = 1; }
    else if (first >= 0xc2 && first <= 0xdf) { codepoint = first & 0x1f; width = 2; }
    else if (first >= 0xe0 && first <= 0xef) { codepoint = first & 0x0f; width = 3; }
    else if (first >= 0xf0 && first <= 0xf4) { codepoint = first & 0x07; width = 4; }
    else return 0;
    if (i + width > length) return 0;
    for (int j = 1; j < width; ++j) {
      unsigned char next = name_bytes[i + j];
      if ((next & 0xc0) != 0x80) return 0;
      codepoint = (codepoint << 6) | (next & 0x3f);
    }
    if ((width == 2 && codepoint < 0x80) ||
        (width == 3 && codepoint < 0x800) ||
        (width == 4 && codepoint < 0x10000) ||
        (codepoint >= 0xd800 && codepoint <= 0xdfff) || codepoint > 0x10ffff ||
        codepoint == 0) return 0;
    i += width;
    if (++count > 20) return 0;
  }
  return 1;
}

// 排名使用穩定插入排序：分數高者在前；同分時較早提交者在前。
void leaderboard_clear() { row_count = 0; }
int leaderboard_add(int score, double timestamp) {
  // Date.parse 的毫秒結果應為有限數字，拒絕 NaN 與正負無窮大。
  if (!score_valid(score) || !(timestamp >= -8.64e15 && timestamp <= 8.64e15) || row_count >= kMaxRows) return -1;
  const int original_index = row_count;
  int position = row_count++;
  while (position > 0 && (ranked[position - 1].score < score ||
      (ranked[position - 1].score == score && ranked[position - 1].timestamp > timestamp))) {
    ranked[position] = ranked[position - 1];
    --position;
  }
  ranked[position] = {score, timestamp, original_index};
  return original_index;
}
int leaderboard_count() { return row_count; }
// 回傳對應輸入列的索引；rank 從 0 開始。
int leaderboard_index(int rank) {
  return rank >= 0 && rank < row_count ? ranked[rank].original_index : -1;
}
}
