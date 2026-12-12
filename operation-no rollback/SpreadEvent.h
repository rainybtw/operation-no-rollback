#pragma once

#include "Continent.h"

#include <string_view>

enum class LinkMedium
{
    Cable,    // travels through undersea internet cables
    Flight,   // travels with people on aircraft
    Land      // spreads across a land border
};

// Reads naturally after a verb: "reached Europe via undersea cable".
inline std::string_view mediumPhrase(LinkMedium medium)
{
    switch (medium)
    {
        case LinkMedium::Cable:  return "via undersea cable";
        case LinkMedium::Flight: return "via air travel";
        case LinkMedium::Land:   return "across a land border";
    }

    return "";
}

// Something that happened to the spread. `from` is None when the zero-day is first released.
struct SpreadEvent
{
    int day = 0;
    Continent from = Continent::None;
    Continent to = Continent::None;
    LinkMedium medium = LinkMedium::Cable;
};
