#include <algorithm>
#include <cmath>
#include <vector>
using namespace std;

// Hair We Go! v3 — the game rules live in C++, not in the webpage.
// Positions use the SVG's fixed viewBox: 360 x 390.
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
    int densityPenalties = 0;
    int speedPenalties = 0;
    int eventSerial = 0;
    int lastEventType = 0;           // 1: slow; 2: too dense
    int lastEventLoss = 0;
    int phase = 0;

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
        if (type == 2) ++densityPenalties;
    }

    void slowPenalty() {
        int removed = 0;
        for (int i = 0; i < 3 && !hairs.empty(); ++i) {
            // Deterministic pseudo-random placement selection.
            int index = (droppedTotal * 17 + static_cast<int>(hairs.size()) * 5)
                        % static_cast<int>(hairs.size());
            removeHairAt(index);
            ++removed;
        }
        recordPenalty(1, removed);
    }

    void densityPenalty(double x, double y) {
        const double radiusSquared = 20.0 * 20.0;
        vector<int> near;
        for (int i = 0; i < static_cast<int>(hairs.size()); ++i) {
            double dx = hairs[i].x - x;
            double dy = hairs[i].y - y;
            if (dx * dx + dy * dy <= radiusSquared) near.push_back(i);
        }
        if (near.size() <= 6) return;

        // Alternate between losing two and three hairs.
        int targetLoss = 2 + (densityPenalties % 2);
        int removed = 0;
        // Delete in descending index order so the indices stay valid.
        for (int i = static_cast<int>(near.size()) - 1;
             i >= 0 && removed < targetLoss; --i) {
            removeHairAt(near[i]);
            ++removed;
        }
        recordPenalty(2, removed);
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
        densityPenalties = 0;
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
                slowSeconds = 0.0;   // Two seconds to adapt to new difficulty.
            }

            if (inGracePeriod()) {
                slowSeconds = 0.0;
                continue;
            }

            if (recentClicks() < requiredClicks()) {
                slowSeconds += step;
                if (slowSeconds >= 1.9999999) {
                    slowSeconds -= 2.0;
                    slowPenalty();
                }
            } else {
                slowSeconds = 0.0;
            }
        }
    }

    bool inScalp(double x, double y) const {
        double dx = (x - 180.0) / 92.0;
        double dy = (y - 112.0) / 76.0;
        return dx * dx + dy * dy <= 1.0 && y <= 174.0;
    }

    bool plant(double x, double y) {
        if (!running || !inScalp(x, y)) return false;
        hairs.push_back({nextId++, x, y});
        clickTimes.push_back(elapsed);
        ++plantedTotal;
        ++revision;
        densityPenalty(x, y);         // Repeatedly planting at the same spot hurts.
        return true;
    }

    bool inGracePeriod() const {
        return elapsed < 4.0 || elapsed - phaseStartedAt < 2.0;
    }
    bool slowWarning() const {
        return running && !inGracePeriod() && recentClicks() < requiredClicks();
    }
    int recentClicks() const { return static_cast<int>(clickTimes.size()); }
    int requiredClicks() const { return goalFor(phase); }
    int currentPhase() const { return phase; }
    double slowProgress() const { return min(1.0, slowSeconds / 2.0); }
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
