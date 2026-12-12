"""No Rollback: builds the game data files that sit next to the map images.

Outputs (in ./assets):
  cities.csv       x,y,population,continent      one row per city shown as a dot
  link_paths.csv   from,to,medium,segment,x,y    the route each spread pulse follows

Coordinates are map pixels (the same pixels as world_base_*.png and continent_mask.png).
Run make_map.py first, because the mask decides which continent each city belongs to.

Usage: python make_game_data.py
"""
import csv

import numpy as np
from PIL import Image

import make_map as maps

MIN_CITY_POPULATION = 150_000
MEDIUM_CODES = {"cable": 0, "flight": 1, "land": 2}   # keep in sync with LinkMedium in Simulation.h

NA, SA, EU, AF, AS, OC = (maps.CONTINENT_IDS[name] for name in
                          ("North America", "South America", "Europe", "Africa", "Asia", "Oceania"))

# (from, to, medium, hub city in `from`, hub city in `to`, index into CABLE_ROUTES or None)
LINKS = [
    (NA, SA, "flight", "Miami", "Sao Paulo", None),
    (NA, EU, "cable", "New York", "London", 0),
    (NA, AS, "cable", "Los Angeles", "Tokyo", 13),
    (SA, AF, "cable", "Sao Paulo", "Lagos", 4),
    (EU, AF, "cable", "Marseille", "Cairo", 7),
    (EU, AS, "flight", "Frankfurt", "Dubai", None),
    (AF, AS, "cable", "Cairo", "Mumbai", 8),
    (AS, OC, "flight", "Singapore", "Sydney", None),
]


def load_mask():
    return np.array(Image.open(f"{maps.OUTPUT_DIR}/continent_mask.png"))[:, :, 0]


def continent_at(mask, lon, lat):
    x, y = maps.to_pixels(lon, lat)
    if not (0 <= x < maps.MAP_WIDTH and 0 <= y < maps.MAP_HEIGHT):
        return 0
    return int(mask[int(y), int(x)])


def write_cities(mask, places):
    rows = []
    for place in places:
        population = place["properties"].get("pop_max") or 0
        lon, lat = place["geometry"]["coordinates"][:2]
        continent = continent_at(mask, lon, lat)
        if population >= MIN_CITY_POPULATION and continent != 0:
            x, y = maps.to_pixels(lon, lat)
            rows.append((round(x, 1), round(y, 1), int(population), continent))
    with open(f"{maps.OUTPUT_DIR}/cities.csv", "w", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(["x", "y", "population", "continent"])
        writer.writerows(rows)
    per_continent = {name: sum(1 for r in rows if r[3] == cid) for name, cid in maps.CONTINENT_IDS.items()}
    print("cities.csv:", len(rows), "cities", per_continent)


def find_city(places, name, expected_continent, mask):
    """Biggest city whose ASCII name matches, and that lies on the expected continent."""
    matches = []
    for place in places:
        properties = place["properties"]
        if properties.get("nameascii") == name:
            lon, lat = place["geometry"]["coordinates"][:2]
            if continent_at(mask, lon, lat) == expected_continent:
                matches.append((properties.get("pop_max") or 0, (lon, lat)))
    if not matches:
        raise SystemExit(f"city not found on the expected continent: {name}")
    return max(matches)[1]


def link_waypoints(start, end, cable_index):
    if cable_index is None:
        return None
    route = [tuple(point) for point in maps.CABLE_ROUTES[cable_index]]
    first_distance = (route[0][0] - start[0]) ** 2 + (route[0][1] - start[1]) ** 2
    last_distance = (route[-1][0] - start[0]) ** 2 + (route[-1][1] - start[1]) ** 2
    if last_distance < first_distance:
        route.reverse()                       # the cable should run from the start hub to the end hub
    return [start] + route + [end]


def path_segments(start, end, cable_index):
    waypoints = link_waypoints(start, end, cable_index)
    if waypoints is None:
        points, _ = maps.great_circle(start, end, samples=60)
    else:
        points = maps.smooth_curve(maps.unwrap_longitudes(waypoints), samples=16)
        points[:, 0] = (points[:, 0] + 180) % 360 - 180
    return maps.split_at_dateline(points)


def write_link_paths(mask, places):
    rows = []
    for source, target, medium, source_city, target_city, cable_index in LINKS:
        start = find_city(places, source_city, source, mask)
        end = find_city(places, target_city, target, mask)
        for segment_number, segment in enumerate(path_segments(start, end, cable_index)):
            for lon, lat in segment:
                x, y = maps.to_pixels(lon, lat)
                rows.append((source, target, MEDIUM_CODES[medium], segment_number, round(x, 1), round(y, 1)))
        print(f"link {source}->{target} {medium:6s} {source_city} -> {target_city}")
    with open(f"{maps.OUTPUT_DIR}/link_paths.csv", "w", newline="") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(["from", "to", "medium", "segment", "x", "y"])
        writer.writerows(rows)
    print("link_paths.csv:", len(rows), "points")
    return rows


def main():
    mask = load_mask()
    places = maps.load_features("ne_10m_populated_places_simple")
    write_cities(mask, places)
    write_link_paths(mask, places)


if __name__ == "__main__":
    main()
