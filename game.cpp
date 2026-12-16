#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace std;

// Hair We Go! v7: every valid click plants TEN individual hairs.
// Scoring, the hit region, timing and penalties all live in C++.
// Coordinates follow the 1012 x 1107 character artwork.
struct Hair { int id; double x, y; };
struct FallenHair { double x, y; };

class HairGame {
private:
    vector<Hair> hairs;
    vector<double> clickTimes;  // One timestamp per successful CLICK, not per hair.
    vector<FallenHair> dropped;
    double elapsed = 0.0;
    double remaining = 60.0;
    bool running = false;
    bool finished = false;
    int nextAuditSecond = 21;
    int nextId = 1;
    int revision = 0;
    int plantedTotal = 0;
    int droppedTotal = 0;
    int eventSerial = 0;
    int lastEventType = 0;
    int lastEventLoss = 0;
    uint32_t rngState = 0x6D2B79F5u;

    static int goalAt(double t) {
        // Elapsed seconds: [0,20): safe, [20,40): 4/s,
        // [40,50): 5/s, [50,60): 6/s.
        if (t < 20.0) return 0;
        if (t < 40.0) return 4;
        if (t < 50.0) return 5;
        return 6;
    }
    uint32_t randomUInt() {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return rngState;
    }
    double random01() { return static_cast<double>(randomUInt()) / 4294967296.0; }

    int countClicksDuring(double start, double end) const {
        int n = 0;
        for (double t : clickTimes) if (t >= start && t < end) ++n;
        return n;
    }
    void removeThirty() {
        int removed = 0;
        for (int i = 0; i < 30 && !hairs.empty(); ++i) {
            int k = static_cast<int>(randomUInt() % hairs.size());
            dropped.push_back({hairs[k].x, hairs[k].y});
            hairs[k] = hairs.back();
            hairs.pop_back();
            ++removed;
        }
        if (removed > 0) {
            droppedTotal += removed;
            ++revision;
            ++eventSerial;
            lastEventType = 1;
            lastEventLoss = removed;
        }
    }
    void auditSecond(int secondStart) {
        const int required = goalAt(static_cast<double>(secondStart));
        if (required == 0) return; // The FIRST 20 seconds are always safe.
        if (countClicksDuring(static_cast<double>(secondStart),
                              static_cast<double>(secondStart + 1)) < required)
            removeThirty();
    }

public:
    void reset() {
        hairs.clear(); clickTimes.clear(); dropped.clear();
        elapsed = 0.0; remaining = 60.0;
        running = false; finished = false; nextAuditSecond = 21;
        nextId = 1; plantedTotal = 0; droppedTotal = 0;
        eventSerial = 0; lastEventType = 0; lastEventLoss = 0;
        rngState = 0x6D2B79F5u; ++revision;
    }
    void start() { reset(); running = true; }
    void tick(double dt) {
        if (!running || !std::isfinite(dt) || dt <= 0.0) return;
        const double target = min(60.0, elapsed + dt);
        while (nextAuditSecond <= 60 && target >= nextAuditSecond - 1e-9) {
            auditSecond(nextAuditSecond - 1);
            ++nextAuditSecond;
        }
        elapsed = target;
        remaining = max(0.0, 60.0 - elapsed);
        // Only keep the last couple seconds of click timestamps.
        clickTimes.erase(remove_if(clickTimes.begin(), clickTimes.end(),
          [this](double t) { return t < elapsed - 2.0; }), clickTimes.end());
        if (remaining <= 1e-9) {
            remaining = 0.0; running = false; finished = true;
        }
    }
    bool inScalp(double x, double y) const {
        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        // Hand-defined hair-bearing polygon for the supplied bald Saitama art.
        constexpr double p[][2] = {
            {222,427},{226,384},{241,359},{268,334},{294,314},
            {331,295},{368,283},{407,278},{450,287},{484,305},
            {517,328},{545,360},{566,394},{577,435},{576,459},
            {562,470},{538,467},{505,454},{468,434},{431,426},
            {400,429},{360,440},{327,460},{291,477},{251,482},{224,472}
        };
        constexpr int n = static_cast<int>(sizeof(p) / sizeof(p[0]));
        bool inside = false;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            const double xi=p[i][0], yi=p[i][1], xj=p[j][0], yj=p[j][1];
            if ((yi > y) != (yj > y) &&
                x < (xj-xi)*(y-yi)/(yj-yi)+xi) inside=!inside;
        }
        return inside;
    }
    bool plant(double x, double y) {
        if (!running || !inScalp(x, y)) return false;
        for (int i = 0; i < 10; ++i) {
            // Cluster 10 separate roots around the tap, inside the scalp only.
            double hx=x, hy=y;
            for (int tries=0; tries<12; ++tries) {
                constexpr double PI = 3.14159265358979323846;
                const double a=random01()*2*PI;
                const double r=6.0+sqrt(random01())*22.0;
                const double cx=x+cos(a)*r, cy=y+sin(a)*r;
                if (inScalp(cx,cy)) { hx=cx; hy=cy; break; }
            }
            hairs.push_back({nextId++,hx,hy});
        }
        clickTimes.push_back(elapsed);
        plantedTotal += 10;
        ++revision;
        return true;
    }
    double timeLeft() const { return remaining; }
    int status() const { return finished ? 2 : running ? 1 : 0; }
    int count() const { return static_cast<int>(hairs.size()); }
    int totalPlanted() const { return plantedTotal; }
    int totalDropped() const { return droppedTotal; }
    int currentPhase() const { return elapsed < 20 ? 0 : elapsed < 40 ? 1 : elapsed < 50 ? 2 : 3; }
    int requiredClicks() const { return goalAt(elapsed); }
    int recentClicks() const { return countClicksDuring(max(0.0,elapsed-1.0),elapsed+1e-7); }
    bool inGracePeriod() const { return elapsed < 20.0; }
    bool slowWarning() const { return running && requiredClicks()>0 && recentClicks()<requiredClicks(); }
    double slowProgress() const { return elapsed - floor(elapsed); }
    int dataRevision() const { return revision; }
    int hairId(int i) const { return i>=0 && i<count() ? hairs[i].id : -1; }
    double xAt(int i) const { return i>=0 && i<count() ? hairs[i].x : -1; }
    double yAt(int i) const { return i>=0 && i<count() ? hairs[i].y : -1; }
    int droppedCount() const { return static_cast<int>(dropped.size()); }
    double dropX(int i) const { return i>=0 && i<droppedCount() ? dropped[i].x : -1; }
    double dropY(int i) const { return i>=0 && i<droppedCount() ? dropped[i].y : -1; }
    void clearDrops() { dropped.clear(); }
    int eventSequence() const { return eventSerial; }
    int eventType() const { return lastEventType; }
    int eventLoss() const { return lastEventLoss; }
};
static HairGame game;

extern "C" {
    void game_start(){game.start();}
    void game_reset(){game.reset();}
    void game_tick(double dt){game.tick(dt);}
    int game_plant(double x,double y){return game.plant(x,y)?1:0;}
    int game_count(){return game.count();}
    double game_time_left(){return game.timeLeft();}
    int game_status(){return game.status();}
    int game_valid(double x,double y){return game.inScalp(x,y)?1:0;}
    int game_hair_id(int i){return game.hairId(i);}
    double game_hair_x(int i){return game.xAt(i);}
    double game_hair_y(int i){return game.yAt(i);}
    int game_revision(){return game.dataRevision();}
    int game_recent_clicks(){return game.recentClicks();}
    int game_required_clicks(){return game.requiredClicks();}
    int game_phase(){return game.currentPhase();}
    int game_in_grace(){return game.inGracePeriod()?1:0;}
    int game_slow_warning(){return game.slowWarning()?1:0;}
    double game_slow_progress(){return game.slowProgress();}
    int game_total_planted(){return game.totalPlanted();}
    int game_total_dropped(){return game.totalDropped();}
    int game_dropped_count(){return game.droppedCount();}
    double game_dropped_x(int i){return game.dropX(i);}
    double game_dropped_y(int i){return game.dropY(i);}
    void game_clear_drops(){game.clearDrops();}
    int game_event_sequence(){return game.eventSequence();}
    int game_event_type(){return game.eventType();}
    int game_event_loss(){return game.eventLoss();}
}
