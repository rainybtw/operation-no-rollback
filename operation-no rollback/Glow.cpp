#include "Glow.h"

#include <SFML/Graphics/Image.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    constexpr unsigned kGlowTextureSize = 64;
}

bool createGlowTexture(sf::Texture& texture)
{
    sf::Image image(sf::Vector2u(kGlowTextureSize, kGlowTextureSize), sf::Color::Transparent);
    const float middle = (static_cast<float>(kGlowTextureSize) - 1.f) / 2.f;

    for (unsigned y = 0; y < kGlowTextureSize; ++y)
    {
        for (unsigned x = 0; x < kGlowTextureSize; ++x)
        {
            const float distance = std::hypot(static_cast<float>(x) - middle, static_cast<float>(y) - middle);
            const float closeness = 1.f - std::min(distance / middle, 1.f);
            const float brightness = closeness * closeness;   // squared, so the edge fades smoothly
            image.setPixel(sf::Vector2u(x, y), sf::Color(255, 255, 255, static_cast<std::uint8_t>(brightness * 255.f)));
        }
    }

    if (!texture.loadFromImage(image))
    {
        return false;
    }

    texture.setSmooth(true);
    return true;
}

void appendGlowQuad(sf::VertexArray& vertices, const sf::Texture& glow, sf::Vector2f center,
                    float halfSize, sf::Color color)
{
    const float textureSize = static_cast<float>(glow.getSize().x);

    const sf::Vertex topLeft{ sf::Vector2f(center.x - halfSize, center.y - halfSize), color, sf::Vector2f(0.f, 0.f) };
    const sf::Vertex topRight{ sf::Vector2f(center.x + halfSize, center.y - halfSize), color, sf::Vector2f(textureSize, 0.f) };
    const sf::Vertex bottomLeft{ sf::Vector2f(center.x - halfSize, center.y + halfSize), color, sf::Vector2f(0.f, textureSize) };
    const sf::Vertex bottomRight{ sf::Vector2f(center.x + halfSize, center.y + halfSize), color, sf::Vector2f(textureSize, textureSize) };

    vertices.append(topLeft);
    vertices.append(topRight);
    vertices.append(bottomLeft);
    vertices.append(topRight);
    vertices.append(bottomRight);
    vertices.append(bottomLeft);
}
