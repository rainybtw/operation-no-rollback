#pragma once

#include "Continent.h"
#include "SpreadEvent.h"

#include <array>
#include <random>
#include <vector>

// The rules of the world, with no drawing. Every number here is a placeholder
// to be tuned in playtests.
class Simulation
{
public:
    explicit Simulation(unsigned randomSeed);

    void startZeroDay(Continent origin);
    void advanceOneDay();

    bool hasStarted() const;
    int day() const;
    double data() const;

    // Everything that happened to the spread so far, oldest first.
    const std::vector<SpreadEvent>& events() const;

    double hackedFraction(Continent continent) const;   // 0 = untouched, 1 = everyone
    double worldHackedFraction() const;
    bool isWorldHacked() const;

private:
    struct ContinentState
    {
        double people = 0.0;   // connected people, in millions
        double hacked = 0.0;   // how many of them are hacked, in millions
    };

    void growInsideContinents();
    void jumpBetweenContinents();
    void tryJump(Continent from, Continent to, LinkMedium medium,
                 const std::array<double, kContinentCount>& fractionsAtStartOfDay);
    void collectData();
    void seedContinent(Continent continent);

    std::array<double, kContinentCount> allFractions() const;
    double randomBetween(double lowest, double highest);

    std::array<ContinentState, kContinentCount> continents_;
    std::vector<SpreadEvent> events_;
    std::mt19937 random_;
    bool hasStarted_ = false;
    int day_ = 0;
    double data_ = 0.0;
};
