#pragma once

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

// Creates a soft round spot of light: bright in the middle, fading to nothing at the edge.
bool createGlowTexture(sf::Texture& texture);

// Adds a square (two triangles) that shows the glow texture, centered on `center`.
// Drawn with additive blending, overlapping glows add up like real light.
void appendGlowQuad(sf::VertexArray& vertices, const sf::Texture& glow, sf::Vector2f center,
                    float halfSize, sf::Color color);
