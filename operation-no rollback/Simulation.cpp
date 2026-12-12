#include "Simulation.h"

#include <algorithm>
#include <vector>

namespace
{
    // Rough connected people per continent in millions, in the same order as the Continent enum.
    constexpr std::array<double, kContinentCount> kPeopleInMillions = { 550.0, 400.0, 700.0, 650.0, 3000.0, 40.0 };

    struct Link
    {
        Continent first;
        Continent second;
        LinkMedium medium;
    };

    // Which continents are connected, and how the hack travels between them.
    // The routes drawn for these links live in assets/link_paths.csv.
    const std::vector<Link> kLinks =
    {
        { Continent::NorthAmerica, Continent::SouthAmerica, LinkMedium::Flight },
        { Continent::NorthAmerica, Continent::Europe,       LinkMedium::Cable },
        { Continent::NorthAmerica, Continent::Asia,         LinkMedium::Cable },
        { Continent::SouthAmerica, Continent::Africa,       LinkMedium::Cable },
        { Continent::Europe,       Continent::Africa,       LinkMedium::Cable },
        { Continent::Europe,       Continent::Asia,         LinkMedium::Flight },
        { Continent::Africa,       Continent::Asia,         LinkMedium::Cable },
        { Continent::Asia,         Continent::Oceania,      LinkMedium::Flight }
    };

    constexpr double kStartingFraction = 0.0005;     // share of a continent hacked on the first day
    constexpr double kSpreadRatePerDay = 0.08;
    constexpr double kJumpChancePerDay = 0.15;       // multiplied by how much of the source is hacked
    constexpr double kDataPerMillionPerDay = 0.1;
    constexpr double kWorldHackedThreshold = 0.95;   // a continent this hacked counts as fully red
    constexpr double kLowestLuck = 0.5;
    constexpr double kHighestLuck = 1.5;
}

Simulation::Simulation(unsigned randomSeed)
    : random_(randomSeed)
{
    for (std::size_t index = 0; index < kContinentCount; ++index)
    {
        continents_[index].people = kPeopleInMillions[index];
    }
}

void Simulation::startZeroDay(Continent origin)
{
    if (hasStarted_ || origin == Continent::None)
    {
        return;
    }

    hasStarted_ = true;
    seedContinent(origin);
    events_.push_back({ day_, Continent::None, origin, LinkMedium::Cable });
}

void Simulation::advanceOneDay()
{
    if (!hasStarted_)
    {
        return;
    }

    ++day_;
    growInsideContinents();
    jumpBetweenContinents();
    collectData();
}

bool Simulation::hasStarted() const
{
    return hasStarted_;
}

int Simulation::day() const
{
    return day_;
}

double Simulation::data() const
{
    return data_;
}

const std::vector<SpreadEvent>& Simulation::events() const
{
    return events_;
}

double Simulation::hackedFraction(Continent continent) const
{
    if (continent == Continent::None)
    {
        return 0.0;
    }

    const ContinentState& state = continents_[continentIndex(continent)];
    return state.hacked / state.people;
}

double Simulation::worldHackedFraction() const
{
    double hacked = 0.0;
    double people = 0.0;
    for (const ContinentState& state : continents_)
    {
        hacked += state.hacked;
        people += state.people;
    }

    return hacked / people;
}

bool Simulation::isWorldHacked() const
{
    return hasStarted_ && std::all_of(kAllContinents.begin(), kAllContinents.end(),
        [this](Continent continent)
        {
            return hackedFraction(continent) >= kWorldHackedThreshold;
        });
}

// Growth is proportional to how much is hacked times how much is left to hack,
// which gives the slow start, fast middle and slow finish of an S-curve.
void Simulation::growInsideContinents()
{
    for (ContinentState& continent : continents_)
    {
        if (continent.hacked <= 0.0)
        {
            continue;
        }

        const double fraction = continent.hacked / continent.people;
        const double luck = randomBetween(kLowestLuck, kHighestLuck);
        continent.hacked += continent.hacked * kSpreadRatePerDay * (1.0 - fraction) * luck;
        continent.hacked = std::min(continent.hacked, continent.people);
    }
}

void Simulation::jumpBetweenContinents()
{
    // Jumps are decided from the state at the start of the day, so one day can't chain across the whole map.
    const std::array<double, kContinentCount> fractionsAtStartOfDay = allFractions();

    for (const Link& link : kLinks)
    {
        tryJump(link.first, link.second, link.medium, fractionsAtStartOfDay);
        tryJump(link.second, link.first, link.medium, fractionsAtStartOfDay);
    }
}

void Simulation::tryJump(Continent from, Continent to, LinkMedium medium,
                         const std::array<double, kContinentCount>& fractionsAtStartOfDay)
{
    const bool alreadyReached = continents_[continentIndex(to)].hacked > 0.0;
    if (alreadyReached)
    {
        return;
    }

    const double chance = fractionsAtStartOfDay[continentIndex(from)] * kJumpChancePerDay;
    if (randomBetween(0.0, 1.0) < chance)
    {
        seedContinent(to);
        events_.push_back({ day_, from, to, medium });
    }
}

void Simulation::collectData()
{
    double totalHacked = 0.0;
    for (const ContinentState& state : continents_)
    {
        totalHacked += state.hacked;
    }

    data_ += totalHacked * kDataPerMillionPerDay;
}

void Simulation::seedContinent(Continent continent)
{
    ContinentState& state = continents_[continentIndex(continent)];
    state.hacked = state.people * kStartingFraction;
}

std::array<double, kContinentCount> Simulation::allFractions() const
{
    std::array<double, kContinentCount> fractions{};
    for (const Continent continent : kAllContinents)
    {
        fractions[continentIndex(continent)] = hackedFraction(continent);
    }

    return fractions;
}

double Simulation::randomBetween(double lowest, double highest)
{
    return std::uniform_real_distribution<double>(lowest, highest)(random_);
}
