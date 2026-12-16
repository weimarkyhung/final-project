#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
#else
#define API
#endif

struct Hair { int id; double x, y; };
struct FallenHair { double x, y; };

class HairGame {
    struct Rule { int phase, clicks, loss; };
    static Rule ruleAt(double t) {
        if (t < 20) return {0, 0, 0};
        if (t < 40) return {1, 4, 30};
        if (t < 50) return {2, 5, 30};
        return {3, 7, 50};
    }
    std::vector<Hair> hairs;
    std::vector<FallenHair> dropped;
    static constexpr int duration = 60, perClick = 10;
    double elapsed = 0;
    int second = 0, clicks = 0, totalClicks = 0, droppedTotal = 0;
    int revision = 0, eventSerial = 0, lastLoss = 0;
    bool running = false;
    std::uint32_t rngState = 0x6D2B79F5u;

    std::uint32_t randomUInt() {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return rngState;
    }
    double random01() { return randomUInt() / 4294967296.0; }

    // Both the warning and the end-of-second check use this same test.
    bool belowGoal(const Rule& rule) const { return clicks < rule.clicks; }
    void removeHairs(int penalty) {
        int removed = std::min(penalty, count());
        if (!removed) return;
        for (int i = 0; i < removed; ++i) {
            Hair& h = hairs[randomUInt() % hairs.size()];
            dropped.push_back({h.x, h.y});
            h = hairs.back();
            hairs.pop_back();
        }
        droppedTotal += removed;
        lastLoss = removed;
        ++eventSerial;
        ++revision;
    }
public:
    void reset() {
        hairs.clear();
        dropped.clear();
        elapsed = 0;
        second = clicks = totalClicks = droppedTotal = 0;
        eventSerial = lastLoss = 0;
        running = false;
        rngState = 0x6D2B79F5u;
        ++revision;
    }
    void start() { reset(); running = true; }
    void tick(double dt) {
        if (!running || !std::isfinite(dt) || dt <= 0) return;
        elapsed = std::min<double>(duration, elapsed + dt);
        // Snap tiny accumulated frame-time errors to the same boundary for all queries.
        if (std::abs(elapsed - std::round(elapsed)) < 1e-9)
            elapsed = std::round(elapsed);
        while (second < duration && second + 1 <= elapsed) {
            const Rule rule = ruleAt(second);
            if (belowGoal(rule)) removeHairs(rule.loss);
            ++second;
            clicks = 0;
        }
        if (second == duration) running = false;
    }
    bool inScalp(double x, double y) const {
        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        constexpr double p[][2] = {
            {222,427},{226,384},{241,359},{268,334},{294,314},
            {331,295},{368,283},{407,278},{450,287},{484,305},
            {517,328},{545,360},{566,394},{577,435},{576,459},
            {562,470},{538,467},{505,454},{468,434},{431,426},
            {400,429},{360,440},{327,460},{291,477},{251,482},{224,472}
        };
        constexpr int n = sizeof(p) / sizeof(p[0]);
        bool inside = false;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            const double xi=p[i][0], yi=p[i][1], xj=p[j][0], yj=p[j][1];
            if ((yi > y) != (yj > y) &&
                x < (xj-xi)*(y-yi)/(yj-yi)+xi) inside = !inside;
        }
        return inside;
    }
    bool plant(double x, double y) {
        if (!running || !inScalp(x,y)) return false;
        for (int i = 0; i < perClick; ++i) {
            double hx=x, hy=y;
            for (int tries=0; tries<12; ++tries) {
                constexpr double pi = 3.14159265358979323846;
                double a=random01()*2*pi, r=6+std::sqrt(random01())*22;
                double cx=x+std::cos(a)*r, cy=y+std::sin(a)*r;
                if (inScalp(cx,cy)) { hx=cx; hy=cy; break; }
            }
            hairs.push_back({totalPlanted()+i+1,hx,hy});
        }
        ++clicks;
        ++totalClicks;
        ++revision;
        return true;
    }
    double timeLeft() const { return duration - elapsed; }
    int status() const { return running ? 1 : second == duration ? 2 : 0; }
    int count() const { return static_cast<int>(hairs.size()); }
    int totalPlanted() const { return totalClicks * perClick; }
    int totalDropped() const { return droppedTotal; }
    int currentPhase() const { return ruleAt(second).phase; }
    int requiredClicks() const { return ruleAt(second).clicks; }
    int penalty() const { return ruleAt(second).loss; }
    int recentClicks() const { return clicks; }
    bool inGracePeriod() const { return second < 20; }
    bool slowWarning() const { return running && belowGoal(ruleAt(second)); }
    double slowProgress() const { return elapsed - second; }
    int dataRevision() const { return revision; }
    int hairId(int i) const { return i>=0 && i<count() ? hairs[i].id : -1; }
    double xAt(int i) const { return i>=0 && i<count() ? hairs[i].x : -1; }
    double yAt(int i) const { return i>=0 && i<count() ? hairs[i].y : -1; }
    int droppedCount() const { return static_cast<int>(dropped.size()); }
    double dropX(int i) const { return i>=0 && i<droppedCount() ? dropped[i].x : -1; }
    double dropY(int i) const { return i>=0 && i<droppedCount() ? dropped[i].y : -1; }
    void clearDrops() { dropped.clear(); }
    int eventSequence() const { return eventSerial; }
    int eventType() const { return eventSerial ? 1 : 0; }
    int eventLoss() const { return lastLoss; }
    int validClicks() const { return totalClicks; }
    double averageCps() const { return elapsed > 0 ? totalClicks / elapsed : 0; }
    // Fictional distance of 4 metres per valid click.
    double speedKmh() const { return averageCps() * 4 * 3.6; }
};
static HairGame game;

extern "C" {
API void game_reset() { game.reset(); }
API void game_start() { game.start(); }
API void game_tick(double dt) { game.tick(dt); }
API int game_valid(double x, double y) { return game.inScalp(x, y); }
API int game_plant(double x, double y) { return game.plant(x, y); }
API double game_time_left() { return game.timeLeft(); }
API int game_status() { return game.status(); }
API int game_count() { return game.count(); }
API int game_total_planted() { return game.totalPlanted(); }
API int game_total_dropped() { return game.totalDropped(); }
API int game_phase() { return game.currentPhase(); }
API int game_required_clicks() { return game.requiredClicks(); }
API int game_penalty() { return game.penalty(); }
API int game_recent_clicks() { return game.recentClicks(); }
API int game_in_grace() { return game.inGracePeriod(); }
API int game_slow_warning() { return game.slowWarning(); }
API double game_slow_progress() { return game.slowProgress(); }
API int game_revision() { return game.dataRevision(); }
API int game_hair_id(int i) { return game.hairId(i); }
API double game_hair_x(int i) { return game.xAt(i); }
API double game_hair_y(int i) { return game.yAt(i); }
API int game_dropped_count() { return game.droppedCount(); }
API double game_dropped_x(int i) { return game.dropX(i); }
API double game_dropped_y(int i) { return game.dropY(i); }
API void game_clear_drops() { game.clearDrops(); }
API int game_event_sequence() { return game.eventSequence(); }
API int game_event_type() { return game.eventType(); }
API int game_event_loss() { return game.eventLoss(); }
API int game_valid_clicks() { return game.validClicks(); }
API double game_average_cps() { return game.averageCps(); }
API double game_speed_kmh() { return game.speedKmh(); }
}
