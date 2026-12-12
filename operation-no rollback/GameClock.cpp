#include "GameClock.h"

#include <algorithm>

int speedMultiplier(GameSpeed speed)
{
    switch (speed)
    {
        case GameSpeed::Paused:  return 0;
        case GameSpeed::Normal:  return 1;
        case GameSpeed::Fast:    return 2;
        case GameSpeed::Fastest: return 3;
    }

    return 0;
}

void GameClock::setSpeed(GameSpeed speed)
{
    speed_ = speed;
    if (speed != GameSpeed::Paused)
    {
        speedBeforePause_ = speed;
    }
}

void GameClock::togglePause()
{
    setSpeed(speed_ == GameSpeed::Paused ? speedBeforePause_ : GameSpeed::Paused);
}

GameSpeed GameClock::speed() const
{
    return speed_;
}

int GameClock::update(float elapsedSeconds)
{
    if (speed_ == GameSpeed::Paused)
    {
        return 0;
    }

    accumulatedSeconds_ += std::min(elapsedSeconds, kMaxFrameSeconds);

    const float secondsPerDay = 1.f / static_cast<float>(speedMultiplier(speed_));
    int daysPassed = 0;
    while (accumulatedSeconds_ >= secondsPerDay)
    {
        accumulatedSeconds_ -= secondsPerDay;
        ++daysPassed;
    }

    return daysPassed;
}
