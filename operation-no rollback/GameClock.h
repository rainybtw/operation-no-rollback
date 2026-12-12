#pragma once

enum class GameSpeed
{
    Paused,
    Normal,    // 1 game day per real second
    Fast,      // 2 days per second
    Fastest    // 3 days per second
};

// How many game days pass per real second at this speed.
int speedMultiplier(GameSpeed speed);

// Converts real time into whole game days. The simulation always moves in equal
// one-day steps, so the game behaves the same on fast and slow computers.
class GameClock
{
public:
    // Frames that took longer than this are treated as if they took exactly this long,
    // so a hiccup (window drag, lag spike) can't make the game jump ahead.
    static constexpr float kMaxFrameSeconds = 0.25f;

    void setSpeed(GameSpeed speed);
    void togglePause();
    GameSpeed speed() const;

    // Returns how many whole days passed during this frame. Leftover time carries over to the next frame.
    int update(float elapsedSeconds);

private:
    GameSpeed speed_ = GameSpeed::Normal;
    GameSpeed speedBeforePause_ = GameSpeed::Normal;
    float accumulatedSeconds_ = 0.f;
};
