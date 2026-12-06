#include <algorithm>
#include <cmath>
#include <vector>
using namespace std;

struct Hair { double x, y; };
class HairGame {
private:
    vector<Hair> hairs;
    double remaining = 60.0;
    bool running = false;
    bool finished = false;
public:
    void start() { hairs.clear(); remaining = 60.0; running = true; finished = false; }
    void reset() { hairs.clear(); remaining = 60.0; running = false; finished = false; }
    void tick(double seconds) {
        if (!running || seconds <= 0) return;
        remaining = max(0.0, remaining - seconds);
        if (remaining == 0.0) { running = false; finished = true; }
    }
    bool inScalp(double x, double y) const {
        // Coordinates correspond to the SVG 360 x 390 canvas.
        double dx = (x - 180.0) / 92.0;
        double dy = (y - 112.0) / 76.0;
        return dx * dx + dy * dy <= 1.0 && y <= 174.0;
    }
    bool plant(double x, double y) {
        if (!running || !inScalp(x, y)) return false;
        hairs.push_back({x, y});
        return true;
    }
    int count() const { return static_cast<int>(hairs.size()); }
    double timeLeft() const { return remaining; }
    int status() const { return finished ? 2 : running ? 1 : 0; }
    double xAt(int i) const { return i >= 0 && i < count() ? hairs[i].x : -1; }
    double yAt(int i) const { return i >= 0 && i < count() ? hairs[i].y : -1; }
};
static HairGame game;
extern "C" {
    void game_start() { game.start(); }
    void game_reset() { game.reset(); }
    void game_tick(double dt) { game.tick(dt); }
    int game_plant(double x, double y) { return game.plant(x,y) ? 1 : 0; }
    int game_count() { return game.count(); }
    double game_time_left() { return game.timeLeft(); }
    int game_status() { return game.status(); }
    int game_valid(double x, double y) { return game.inScalp(x,y) ? 1 : 0; }
    double game_hair_x(int i) { return game.xAt(i); }
    double game_hair_y(int i) { return game.yAt(i); }
}
#ifdef NATIVE_TEST
#include <iostream>
int main(){
    game_start();
    cout << "Outside scalp accepted? " << game_plant(10,10) << '\n';
    cout << "Inside scalp accepted? " << game_plant(180,100) << '\n';
    game_tick(1.0);
    cout << "Hair count: " << game_count() << ", seconds left: " << game_time_left() << '\n';
}
#endif
