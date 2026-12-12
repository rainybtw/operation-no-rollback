#include "Camera.h"
#include "GameClock.h"
#include "Hud.h"
#include "MapController.h"
#include "Simulation.h"
#include "SpreadView.h"
#include "WorldMap.h"

#include <SFML/Graphics.hpp>

#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>

namespace
{
    constexpr unsigned kWindowWidth = 1280;
    constexpr unsigned kWindowHeight = 720;
    constexpr unsigned kFramesPerSecond = 60;
    const char* const kWindowTitle = "No Rollback";

    const char* const kAssetsFolder = "assets";
    const char* const kPictureFile = "assets/world_base_cool.png";
    const char* const kMaskFile = "assets/continent_mask.png";
    const char* const kFontFile = "C:/Windows/Fonts/consola.ttf";   // placeholder until we pick a font

    const sf::Color kBackgroundColor(5, 9, 19);

    // Highlights stay neutral white and blue. Red belongs to the hack alone.
    const sf::Color kHoverTint(255, 255, 255, 28);
    const sf::Color kSelectedTint(150, 200, 255, 70);

    void handleKeyPressed(const sf::Event::KeyPressed& pressed, GameClock& clock)
    {
        switch (pressed.code)
        {
            case sf::Keyboard::Key::Space: clock.togglePause();                 break;
            case sf::Keyboard::Key::Num1:  clock.setSpeed(GameSpeed::Normal);   break;
            case sf::Keyboard::Key::Num2:  clock.setSpeed(GameSpeed::Fast);     break;
            case sf::Keyboard::Key::Num3:  clock.setSpeed(GameSpeed::Fastest);  break;
            default:                                                            break;
        }
    }

    void processEvents(sf::RenderWindow& window, Camera& camera, MapController& controller, GameClock& clock)
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
            {
                camera.resizeWindow(resized->size);
            }
            else if (const auto* pressed = event->getIf<sf::Event::KeyPressed>())
            {
                handleKeyPressed(*pressed, clock);
            }

            controller.handleEvent(*event);
        }
    }

    // Before the zero-day exists, a click on land releases it right there. Afterwards a click selects a continent.
    void handleMapClick(MapController& controller, Simulation& simulation, SpreadView& spreadView)
    {
        const std::optional<MapClick> click = controller.takeClick();
        if (!click)
        {
            return;
        }

        if (simulation.hasStarted())
        {
            controller.toggleSelection(click->continent);
            return;
        }

        spreadView.setReleasePoint(click->worldPosition);
        simulation.startZeroDay(click->continent);
    }

    void advanceSimulation(Simulation& simulation, GameClock& clock, float elapsedSeconds)
    {
        if (!simulation.hasStarted())
        {
            return;
        }

        const int daysPassed = clock.update(elapsedSeconds);
        for (int day = 0; day < daysPassed; ++day)
        {
            simulation.advanceOneDay();
        }
    }

    void updateHighlights(WorldMap& map, const MapController& controller)
    {
        map.clearTints();
        map.addTint(controller.hovered(), kHoverTint);
        map.addTint(controller.selected(), kSelectedTint);
    }

    // How much of the map one screen pixel covers. Lets dots and glows keep the same size on screen at any zoom.
    float worldUnitsPerPixel(const sf::RenderWindow& window, const Camera& camera)
    {
        const float windowWidth = static_cast<float>(std::max(window.getSize().x, 1u));
        return camera.viewSize().x / windowWidth;
    }

    void drawFrame(sf::RenderWindow& window, WorldMap& map, const SpreadView& spreadView, const Camera& camera,
                   Hud& hud, const Simulation& simulation, const GameClock& clock, Continent hovered)
    {
        window.clear(kBackgroundColor);

        window.setView(sf::View(camera.center(), camera.viewSize()));
        map.draw(window);
        spreadView.draw(window, simulation, makeMapScale(worldUnitsPerPixel(window, camera), camera.zoom()));

        window.setView(sf::View(sf::FloatRect(sf::Vector2f(0.f, 0.f), sf::Vector2f(window.getSize()))));
        hud.draw(window, simulation, clock, hovered);

        window.display();
    }
}

int main()
{
    sf::RenderWindow window(sf::VideoMode({kWindowWidth, kWindowHeight}), kWindowTitle);
    window.setFramerateLimit(kFramesPerSecond);

    WorldMap map;
    if (!map.load(kPictureFile, kMaskFile))
    {
        return EXIT_FAILURE;
    }

    SpreadView spreadView;
    if (!spreadView.load(kAssetsFolder))
    {
        return EXIT_FAILURE;
    }

    sf::Font font;
    if (!font.openFromFile(kFontFile))
    {
        std::cerr << "Could not load the font " << kFontFile << "\n";
        return EXIT_FAILURE;
    }

    const unsigned randomSeed = std::random_device{}();
    std::cout << "Random seed: " << randomSeed << "\n";   // note it down to replay a game exactly

    Simulation simulation(randomSeed);
    GameClock clock;
    Camera camera(map.size(), window.getSize());
    MapController controller(camera, map);
    Hud hud(font);
    sf::Clock frameTimer;

    while (window.isOpen())
    {
        processEvents(window, camera, controller, clock);
        handleMapClick(controller, simulation, spreadView);
        controller.update();

        const float elapsedSeconds = frameTimer.restart().asSeconds();
        advanceSimulation(simulation, clock, elapsedSeconds);

        const bool isPaused = clock.speed() == GameSpeed::Paused;
        spreadView.update(simulation, isPaused ? 0.f : elapsedSeconds);

        updateHighlights(map, controller);
        drawFrame(window, map, spreadView, camera, hud, simulation, clock, controller.hovered());
    }

    return EXIT_SUCCESS;
}
