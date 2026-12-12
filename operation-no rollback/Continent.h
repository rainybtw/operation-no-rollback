#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

// Each value is the number stored in the red channel of continent_mask.png.
enum class Continent : std::uint8_t
{
    None = 0,
    NorthAmerica,
    SouthAmerica,
    Europe,
    Africa,
    Asia,
    Oceania
};

inline constexpr std::size_t kContinentCount = 6;

inline constexpr std::array<Continent, kContinentCount> kAllContinents =
{
    Continent::NorthAmerica,
    Continent::SouthAmerica,
    Continent::Europe,
    Continent::Africa,
    Continent::Asia,
    Continent::Oceania
};

// Position of a real continent in arrays that hold one entry per continent (None has no position).
inline std::size_t continentIndex(Continent continent)
{
    return static_cast<std::size_t>(continent) - 1;
}

inline std::string_view continentName(Continent continent)
{
    switch (continent)
    {
        case Continent::NorthAmerica: return "North America";
        case Continent::SouthAmerica: return "South America";
        case Continent::Europe:       return "Europe";
        case Continent::Africa:       return "Africa";
        case Continent::Asia:         return "Asia";
        case Continent::Oceania:      return "Oceania";
        case Continent::None:         break;
    }

    return "";
}
