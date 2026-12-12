#include "SpreadView.h"

#include "Glow.h"
#include "Simulation.h"

#include <iostream>

bool SpreadView::load(const std::filesystem::path& assetsFolder)
{
    if (!createGlowTexture(glow_))
    {
        std::cerr << "Could not create the glow texture.\n";
        return false;
    }

    return dots_.load(assetsFolder / "cities.csv") && pulses_.load(assetsFolder / "link_paths.csv");
}

void SpreadView::setReleasePoint(sf::Vector2f releasePoint)
{
    releasePoint_ = releasePoint;
}

void SpreadView::update(const Simulation& simulation, float elapsedSeconds)
{
    animationSeconds_ += elapsedSeconds;
    pulses_.update(elapsedSeconds);

    const std::vector<SpreadEvent>& events = simulation.events();
    for (; shownEventCount_ < events.size(); ++shownEventCount_)
    {
        showEvent(events[shownEventCount_]);
    }
}

void SpreadView::draw(sf::RenderTarget& target, const Simulation& simulation, const MapScale& scale) const
{
    dots_.draw(target, glow_, simulation, scale, animationSeconds_);
    pulses_.draw(target, glow_, scale);
}

void SpreadView::showEvent(const SpreadEvent& event)
{
    const bool isRelease = event.from == Continent::None;
    if (isRelease)
    {
        dots_.setEntryPoint(event.to, releasePoint_);
        return;
    }

    pulses_.spawn(event.from, event.to);
    dots_.setEntryPoint(event.to, pulses_.arrivalPoint(event.from, event.to));
}
