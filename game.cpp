#include <algorithm>
#include <cmath>
#include <vector>
using namespace std;

// Hair We Go! v5.1 — faster, escalating speed penalties; no density penalty.
// Positions use the original supplied image coordinate system (1012 x 1107).
struct Hair {
    int id;
    double x;
    double y;
};

struct FallenHair {
    double x;
    double y;
};

class HairGame {
private:
    vector<Hair> hairs;
    vector<double> clickTimes;       // Elapsed times of successful clicks.
    vector<FallenHair> dropped;      // Events waiting for the browser to animate.

    double remaining = 60.0;
    double elapsed = 0.0;
    double phaseStartedAt = 0.0;
    double slowSeconds = 0.0;
    bool running = false;
    bool finished = false;

    int nextId = 1;
    int revision = 0;                // Changes whenever displayed hairs change.
    int plantedTotal = 0;
    int droppedTotal = 0;
    int speedPenalties = 0;
    int eventSerial = 0;
    int lastEventType = 0;           // 1: slow (density penalty was removed)
    int lastEventLoss = 0;
    int phase = 0;

    static constexpr double LOSS_INTERVAL = 1.2; // Faster: once every 1.2 slow seconds.
    static constexpr double INITIAL_GRACE = 3.0; // Initial free seconds.
    static constexpr double PHASE_GRACE = 1.0;   // Grace after difficulty change.

    static int phaseFor(double secondsLeft) {
        if (secondsLeft > 45.0000001) return 0;
        if (secondsLeft > 30.0000001) return 1;
        if (secondsLeft > 15.0000001) return 2;
        return 3;
    }

    // Number of successful clicks required in the past four seconds.
    static int goalFor(int currentPhase) {
        const int goals[] = {6, 8, 10, 12};
        return goals[currentPhase];
    }

    void pruneClickTimes() {
        // Keep only recent events to avoid an ever-growing vector.
        clickTimes.erase(remove_if(clickTimes.begin(), clickTimes.end(),
            [this](double t) { return t <= elapsed - 4.0; }), clickTimes.end());
    }

    void removeHairAt(int index) {
        if (index < 0 || index >= static_cast<int>(hairs.size())) return;
        dropped.push_back({hairs[index].x, hairs[index].y});
        hairs.erase(hairs.begin() + index);
        ++droppedTotal;
        ++revision;
    }

    // Called only after some hairs were actually removed.
    void recordPenalty(int type, int removed) {
        if (removed <= 0) return;
        ++eventSerial;
        lastEventType = type;
        lastEventLoss = removed;
        if (type == 1) ++speedPenalties;
    }

    void slowPenalty() {
        int removed = 0;
        // Lose more hairs in later phases (5 / 6 / 7 / 8).
        const int lossAmount = 5 + phase;
        for (int i = 0; i < lossAmount && !hairs.empty(); ++i) {
            // Deterministic pseudo-random placement selection.
            int index = (droppedTotal * 17 + static_cast<int>(hairs.size()) * 5)
                        % static_cast<int>(hairs.size());
            removeHairAt(index);
            ++removed;
        }
        recordPenalty(1, removed);
    }


public:
    void reset() {
        hairs.clear();
        clickTimes.clear();
        dropped.clear();
        remaining = 60.0;
        elapsed = 0.0;
        phaseStartedAt = 0.0;
        slowSeconds = 0.0;
        running = false;
        finished = false;
        nextId = 1;
        plantedTotal = 0;
        droppedTotal = 0;
        speedPenalties = 0;
        eventSerial = 0;
        lastEventType = 0;
        lastEventLoss = 0;
        phase = 0;
        ++revision;
    }

    void start() {
        reset();
        running = true;
    }

    void tick(double dt) {
        if (!running || dt <= 0.0 || !std::isfinite(dt)) return;
        // Small simulation steps avoid counting the initial grace period as "slow".
        // They also handle background-tab pauses and stage boundaries correctly.
        while (dt > 0.000000001 && running) {
            double step = min(dt, 0.1);
            dt -= step;
            elapsed += step;
            remaining = max(0.0, 60.0 - elapsed);
            pruneClickTimes();

            if (remaining <= 0.000000001) {
                remaining = 0.0;
                running = false;
                finished = true;
                break;
            }

            int newPhase = phaseFor(remaining);
            if (newPhase != phase) {
                phase = newPhase;
                phaseStartedAt = elapsed;
                slowSeconds = 0.0;   // New phase grants PHASE_GRACE seconds.
            }

            if (inGracePeriod()) {
                slowSeconds = 0.0;
                continue;
            }

            if (recentClicks() < requiredClicks()) {
                slowSeconds += step;
                if (slowSeconds >= LOSS_INTERVAL - 0.0000001) {
                    slowSeconds -= LOSS_INTERVAL;
                    slowPenalty();
                }
            } else {
                slowSeconds = 0.0;
            }
        }
    }

    bool inScalp(double x, double y) const {
        // The scalp is a polygon following Saitama's head contour.
        // Image coordinates match assets/saitama.webp (1012 x 1107).
        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        constexpr double polygon[][2] = {
            {222.0, 427.0},
            {226.0, 384.0},
            {241.0, 359.0},
            {268.0, 334.0},
            {294.0, 314.0},
            {331.0, 295.0},
            {368.0, 283.0},
            {407.0, 278.0},
            {450.0, 287.0},
            {484.0, 305.0},
            {517.0, 328.0},
            {545.0, 360.0},
            {566.0, 394.0},
            {577.0, 435.0},
            {576.0, 459.0},
            {562.0, 470.0},
            {538.0, 467.0},
            {505.0, 454.0},
            {468.0, 434.0},
            {431.0, 426.0},
            {400.0, 429.0},
            {360.0, 440.0},
            {327.0, 460.0},
            {291.0, 477.0},
            {251.0, 482.0},
            {224.0, 472.0}
        };
        constexpr int n = sizeof(polygon) / sizeof(polygon[0]);
        bool inside = false;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            const double xi = polygon[i][0], yi = polygon[i][1];
            const double xj = polygon[j][0], yj = polygon[j][1];
            // Ray casting: toggle when horizontal ray crosses an edge.
            if ((yi > y) != (yj > y) &&
                x < (xj - xi) * (y - yi) / (yj - yi) + xi) {
                inside = !inside;
            }
        }
        return inside;
    }

    bool plant(double x, double y) {
        if (!running || !inScalp(x, y)) return false;
        hairs.push_back({nextId++, x, y});
        clickTimes.push_back(elapsed);
        ++plantedTotal;
        ++revision;
        // No penalty for repeatedly planting the same location.
        return true;
    }

    bool inGracePeriod() const {
        return elapsed < INITIAL_GRACE || elapsed - phaseStartedAt < PHASE_GRACE;
    }
    bool slowWarning() const {
        return running && !inGracePeriod() && recentClicks() < requiredClicks();
    }
    int recentClicks() const { return static_cast<int>(clickTimes.size()); }
    int requiredClicks() const { return goalFor(phase); }
    int currentPhase() const { return phase; }
    double slowProgress() const { return min(1.0, slowSeconds / LOSS_INTERVAL); }
    double timeLeft() const { return remaining; }
    int status() const { return finished ? 2 : running ? 1 : 0; }
    int count() const { return static_cast<int>(hairs.size()); }
    int totalPlanted() const { return plantedTotal; }
    int totalDropped() const { return droppedTotal; }
    int dataRevision() const { return revision; }
    int hairId(int i) const { return i >= 0 && i < count() ? hairs[i].id : -1; }
    double xAt(int i) const { return i >= 0 && i < count() ? hairs[i].x : -1; }
    double yAt(int i) const { return i >= 0 && i < count() ? hairs[i].y : -1; }
    int droppedCount() const { return static_cast<int>(dropped.size()); }
    double dropX(int i) const { return i >= 0 && i < droppedCount() ? dropped[i].x : -1; }
    double dropY(int i) const { return i >= 0 && i < droppedCount() ? dropped[i].y : -1; }
    void clearDrops() { dropped.clear(); }
    int eventSequence() const { return eventSerial; }
    int eventType() const { return lastEventType; }
    int eventLoss() const { return lastEventLoss; }
};

static HairGame game;

// C ABI for Emscripten cwrap(): the actual rules remain in the C++ class.
extern "C" {
    void game_start() { game.start(); }
    void game_reset() { game.reset(); }
    void game_tick(double dt) { game.tick(dt); }
    int game_plant(double x, double y) { return game.plant(x, y) ? 1 : 0; }
    int game_count() { return game.count(); }
    double game_time_left() { return game.timeLeft(); }
    int game_status() { return game.status(); }
    int game_valid(double x, double y) { return game.inScalp(x, y) ? 1 : 0; }
    int game_hair_id(int i) { return game.hairId(i); }
    double game_hair_x(int i) { return game.xAt(i); }
    double game_hair_y(int i) { return game.yAt(i); }
    int game_revision() { return game.dataRevision(); }
    int game_recent_clicks() { return game.recentClicks(); }
    int game_required_clicks() { return game.requiredClicks(); }
    int game_phase() { return game.currentPhase(); }
    int game_in_grace() { return game.inGracePeriod() ? 1 : 0; }
    int game_slow_warning() { return game.slowWarning() ? 1 : 0; }
    double game_slow_progress() { return game.slowProgress(); }
    int game_total_planted() { return game.totalPlanted(); }
    int game_total_dropped() { return game.totalDropped(); }
    int game_dropped_count() { return game.droppedCount(); }
    double game_dropped_x(int i) { return game.dropX(i); }
    double game_dropped_y(int i) { return game.dropY(i); }
    void game_clear_drops() { game.clearDrops(); }
    int game_event_sequence() { return game.eventSequence(); }
    int game_event_type() { return game.eventType(); }
    int game_event_loss() { return game.eventLoss(); }
}

#ifdef NATIVE_TEST
#include <iostream>
int main() {
    game_start();
    cout << "Outside scalp accepted? " << game_plant(10, 10) << '\n';
    cout << "Inside scalp accepted? " << game_plant(180, 100) << '\n';
    game_tick(1.0);
    cout << "Hair count: " << game_count() << ", seconds left: "
         << game_time_left() << '\n';
}
#endif
