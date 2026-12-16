#include "HairGame.h"
#include <cmath>
#include <cstdlib>

// 1. 建立一根頭髮。冒號後方把參數存進成員。
Hair::Hair(int number, double px, double py) : id(number), x(px), y(py) {}

// 2. 比成績時，先比留下的髮量，同分再比有效點擊。
bool Result::operator>(const Result& other) const {
    if (hairs == other.hairs) {
        return clicks > other.clicks;
    } else {
        return hairs > other.hairs;
    }
}

void HairGame::reset() {
    hairs.clear();
    dropped.clear();
    elapsed = 0;
    second = 0;
    clicks = 0;
    totalClicks = 0;
    running = false;
    record = false;
    // 保留 best，這樣同一頁面可以連玩好幾局。
}

void HairGame::start() {
    reset();
    running = true;
}

// 3. 依照這一秒的開始時間選規則。回傳順序為 {最低次數, 最多掉髮量}。
Rule HairGame::ruleAt(int time) const {
    switch (time / 10) {  // 整數除法，例如 53 / 10 等於 5
        case 0:
        case 1: return {0, 0};
        case 2:
        case 3: return {4, 30};
        case 4: return {5, 30};
        default: return {7, 50};
    }
}

// 4. 每滿一秒才結算。若畫面卡住兩秒，while 會補算兩次。
void HairGame::tick(double seconds) {
    if (!running || seconds <= 0 || !std::isfinite(seconds)) return;
    elapsed += seconds;
    if (elapsed > duration) elapsed = duration;

    // 避免多次小數相加讓 60 秒變成 59.99999999999 秒。
    if (std::abs(elapsed - std::round(elapsed)) < 1e-9)
        elapsed = std::round(elapsed);

    while (second + 1 <= elapsed) {
        Rule rule = ruleAt(second);
        if (clicks < rule.goal) {
            removeHairs(rule.penalty);
        }
        clicks = 0;
        ++second;
    }
    if (second == duration) finish();
}

void HairGame::removeHairs(int amount) {
    for (int i = 0; i < amount; ++i) {
        if (hairs.empty()) break;
        int index = std::rand() % count();
        dropped.push_back(hairs[index]);  // 記住座標，留給掉髮動畫
        hairs[index] = hairs.back();      // 最後一根補上空位
        hairs.pop_back();
    }
}

// 5. 沿用原始頭皮輪廓。從點擊處往右畫水平線，穿過奇數條邊代表在內部。
bool HairGame::inScalp(double x, double y) const {
    if (!std::isfinite(x) || !std::isfinite(y)) return false;
    constexpr double p[][2] = {
        {222,427},{226,384},{241,359},{268,334},{294,314},
        {331,295},{368,283},{407,278},{450,287},{484,305},
        {517,328},{545,360},{566,394},{577,435},{576,459},
        {562,470},{538,467},{505,454},{468,434},{431,426},
        {400,429},{360,440},{327,460},{291,477},{251,482},{224,472}
    };
    const int n = sizeof(p) / sizeof(p[0]); // 總共有幾個頂點
    bool inside = false;
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n; // 最後一點接回第一點
        double x1 = p[next][0], y1 = p[next][1];
        double x2 = p[i][0], y2 = p[i][1];

        // 兩端都在同一側，就不會穿過這條邊。水平邊也會在這裡跳過。
        if ((y1 > y) == (y2 > y)) continue;

// 先算交點在這條邊上的比例，再換成水平座標。
        double fraction = (y - y1) / (y2 - y1);
        double crossX = x1 + fraction * (x2 - x1);
        if (crossX > x) inside = !inside;
    }
    return inside;
}

// 隨機取 0 到 1 之間的小數，用來分散髮根位置。
static double random01() {
    return std::rand() / (RAND_MAX + 1.0);
}

bool HairGame::plant(double x, double y) {
    if (!running || !inScalp(x, y)) return false;
    const double pi = 3.141592653589793;
    for (int i = 0; i < perClick; ++i) {
        double px = x, py = y;
        // 最多找 12 次，找不到就使用原本有效的點擊位置。
        for (int attempt = 0; attempt < 12; ++attempt) {
            double angle = random01() * 2 * pi;
            double distance = 6 + std::sqrt(random01()) * 22;
            double newX = x + std::cos(angle) * distance;
            double newY = y + std::sin(angle) * distance;
            if (inScalp(newX, newY)) {
                px = newX;
                py = newY;
                break;
            }
        }
        int id = totalPlanted() + i + 1;
        hairs.push_back(Hair(id, px, py));
    }
    ++clicks;
    ++totalClicks;
    return true;
}

// 6. 最後一秒扣完頭髮才比較紀錄。
void HairGame::finish() {
    running = false;
    Result current{count(), totalClicks};
    record = current > best;
    if (record) best = current;
}

// 7. 動物速度由小到大。比較相鄰兩種速度的中點，每次排除一半候選。
int HairGame::nearestAnimal(double speed, int left, int right) const {
    const double speeds[] = {0.16, 18, 23, 40, 52, 68, 76, 92, 108};
    if (left == right) return left;  // 只剩一種，停止遞迴
    int mid = (left + right) / 2;
    double boundary = (speeds[mid] + speeds[mid + 1]) / 2;
    if (speed <= boundary) {
        return nearestAnimal(speed, left, mid);
    } else {
        return nearestAnimal(speed, mid + 1, right);
    }
}

int HairGame::animalIndex() const {
    if (totalClicks == 0) return -1;
    return nearestAnimal(speedKmh(), 0, 8);
}

int HairGame::status() const {
    if (running) return 1;
    if (second == duration) return 2;
    return 0;
}

double HairGame::timeLeft() const { return duration - elapsed; }
int HairGame::count() const { return static_cast<int>(hairs.size()); }
int HairGame::validClicks() const { return totalClicks; }
int HairGame::totalPlanted() const { return totalClicks * perClick; }
int HairGame::totalDropped() const { return totalPlanted() - count(); }
int HairGame::bestCount() const { return best.hairs; }
bool HairGame::newRecord() const { return record; }

double HairGame::averageCps() const {
    if (elapsed == 0) return 0;
    return totalClicks / elapsed;
}

double HairGame::speedKmh() const {
    return averageCps() * 4 * 3.6; // 遊戲假設每次前進 4 公尺
}

// 8. 只借用一根頭髮的位置，網頁讀完即用，不跨下一次增減頭髮保存指標。
const Hair* HairGame::hairAt(int index) const {
    if (index < 0 || index >= count()) return nullptr;
    return &hairs[index];
}
const Hair* HairGame::dropAt(int index) const {
    if (index < 0 || index >= droppedCount()) return nullptr;
    return &dropped[index];
}
int HairGame::droppedCount() const { return static_cast<int>(dropped.size()); }
void HairGame::clearDrops() { dropped.clear(); }
