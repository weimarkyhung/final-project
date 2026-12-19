namespace {
constexpr int kMaxScore = 1000000;
constexpr int kMaxRows = 10;
constexpr int kMaxNameBytes = 80;
unsigned char name_bytes[kMaxNameBytes];
struct Entry { int score; double timestamp; int original_index; };
Entry ranked[kMaxRows];
int row_count = 0;
}

extern "C" {

// Check the range before converting to an integer.
int score_valid(double score) {
  return score >= 0 && score <= kMaxScore && score == static_cast<int>(score);
}

unsigned char* name_buffer() { return name_bytes; }
int name_buffer_capacity() { return kMaxNameBytes; }

// Validate UTF-8 and count Unicode code points.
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

void leaderboard_clear() { row_count = 0; }
// Sort by score descending, then submission time ascending.
int leaderboard_add(int score, double timestamp) {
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
int leaderboard_index(int rank) {
  return rank >= 0 && rank < row_count ? ranked[rank].original_index : -1;
}
}
