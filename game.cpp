#include "HairGame.h"
#include <cmath>
#include <cstdlib>

// 1. Store the ID and position of a new hair.
Hair::Hair(int number, double px, double py) : id(number), x(px), y(py) {}

// 2. Compare the hair counts first. If they tie, compare the clicks.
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
    // Keep the best score when a new round starts.
}

void HairGame::start() {
    reset();
    running = true;
}

// 3. Each rule gives {minimum clicks per second, hairs lost if below the goal}.
Rule HairGame::ruleAt(int time) const {
    switch (time / 10) {
        case 0:
        case 1:
            return {0, 0};    // First 20 seconds: no penalty.
        case 2:
        case 3:
            return {4, 30};   // Seconds 20 to 39.
        case 4:
            return {5, 30};   // Seconds 40 to 49.
        default:
            return {7, 30};   // Seconds 50 to 59.
    }
}

// 4. Check each completed second, even if the screen skips a frame.
void HairGame::tick(double seconds) {
    if (!running || seconds <= 0 || !std::isfinite(seconds)) return;
    elapsed += seconds;
    if (elapsed > duration) elapsed = duration;

    // Correct tiny rounding errors near whole seconds.
    if (std::abs(elapsed - std::round(elapsed)) < 1e-9)
        elapsed = std::round(elapsed);

    while (second + 1 <= elapsed) {
        Rule rule = ruleAt(second);
        if (clicks < rule.goal) {
            removeHairs(rule.penalty);
        }
        // Start the next second with zero clicks.
        clicks = 0;
        ++second;
    }
    if (second == duration) finish();
}

void HairGame::removeHairs(int amount) {
    for (int i = 0; i < amount; ++i) {
        if (hairs.empty()) break;
        int index = std::rand() % count();
        dropped.push_back(hairs[index]);  // Save the position for the falling hair animation.
        hairs[index] = hairs.back();      // Fill the gap with the last hair.
        hairs.pop_back();
    }
}

// 5. A point is inside if a ray to its right crosses an odd number of edges.
bool HairGame::inScalp(double x, double y) const {
    if (!std::isfinite(x) || !std::isfinite(y)) return false;
    constexpr double p[][2] = {
        {222,427},{226,384},{241,359},{268,334},{294,314},
        {331,295},{368,283},{407,278},{450,287},{484,305},
        {517,328},{545,360},{566,394},{577,435},{576,459},
        {562,470},{538,467},{505,454},{468,434},{431,426},
        {400,429},{360,440},{327,460},{291,477},{251,482},{224,472}
    };
    const int n = sizeof(p) / sizeof(p[0]); // Number of points in the scalp outline.
    bool inside = false;
    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n; // Connect the last point to the first.
        double x1 = p[next][0], y1 = p[next][1];
        double x2 = p[i][0], y2 = p[i][1];

        // Skip edges that do not cross the horizontal line.
        if ((y1 > y) == (y2 > y)) continue;

        // Find where the edge crosses the line.
        double fraction = (y - y1) / (y2 - y1);
        double crossX = x1 + fraction * (x2 - x1);
        if (crossX > x) inside = !inside;
    }
    return inside;
}

// Pick a random number from 0 up to, but not including, 1.
static double random01() {
    return std::rand() / (RAND_MAX + 1.0);
}

bool HairGame::plant(double x, double y) {
    if (!running || !inScalp(x, y)) return false;
    const double pi = 3.141592653589793;
    for (int i = 0; i < perClick; ++i) {
        double px = x, py = y;
        // Try up to 12 positions. If none work, use the original click.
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
    // Ten hairs still count as one click.
    ++clicks;
    ++totalClicks;
    return true;
}

// 6. Compare scores after checking the final second.
void HairGame::finish() {
    running = false;
    Result current{count(), totalClicks};
    record = current > best;
    if (record) best = current;
}

// 7. Use the midpoint between two speeds to choose which half to search.
int HairGame::nearestAnimal(double speed, int left, int right) const {
    const double speeds[] = {0.16, 18, 23, 40, 52, 68, 76, 92, 108};
    if (left == right) return left;  // Stop when only one animal remains.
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
    return averageCps() * 4 * 3.6; // Each click represents 4 meters. Multiply by 3.6 to get km/h.
}

// 8. Read the hair before adding or removing any hairs.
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
