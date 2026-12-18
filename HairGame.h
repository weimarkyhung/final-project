#pragma once
#include <vector>

// Each hair has an ID and a position for the animation.
struct Hair {
    int id;
    double x, y;
    Hair(int number, double px, double py);
};

struct Rule {
    int goal;       // Minimum clicks per second.
    int penalty;    // Maximum hairs lost in one second.
};

struct Result {
    int hairs = 0;
    int clicks = 0;
    bool operator>(const Result& other) const;
};

class HairGame {
public:
    void reset();
    void start();
    void tick(double seconds);
    bool plant(double x, double y);
    bool inScalp(double x, double y) const;

    // The web page can read these values without changing the counters.
    int status() const;
    double timeLeft() const;
    int count() const;
    int totalPlanted() const;
    int totalDropped() const;
    int validClicks() const;
    double averageCps() const;
    double speedKmh() const;
    int animalIndex() const;
    int bestCount() const;
    bool newRecord() const;

    const Hair* hairAt(int index) const;
    const Hair* dropAt(int index) const;
    int droppedCount() const;
    void clearDrops();

private:
    static constexpr int duration = 60;
    static constexpr int perClick = 10;
    std::vector<Hair> hairs;
    std::vector<Hair> dropped;
    double elapsed = 0;
    int second = 0;
    int clicks = 0;        // Valid clicks this second.
    int totalClicks = 0;   // Valid clicks this round. Losing hair does not change this count.
    bool running = false;
    Result best;
    bool record = false;

    Rule ruleAt(int time) const;
    void removeHairs(int amount);
    void finish();
    int nearestAnimal(double speed, int left, int right) const;
};
