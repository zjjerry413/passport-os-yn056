#pragma once

#include "radio_player.h"

#include <cstddef>

struct RadioLocation {
    char country_code[4];
    char region[48];
    char city[48];
    char search_city[48];
};

using RadioCatalogCancelled = bool (*)();

// Locates the radio from its public network address and loads playable MP3
// stations for the detected city. If the directory has no city result, it
// automatically falls back to the surrounding region/province.
std::size_t radio_catalog_discover(RadioStation *stations, std::size_t capacity,
                                   RadioLocation *location,
                                   RadioCatalogCancelled cancelled = nullptr);

// True for a Chinese city or province name (Chinese or pinyin, optional 市/县)
// the directory search understands; used to validate voice requests.
bool radio_catalog_known_place(const char *name);

// True when a station name contains the spoken station query. Known national
// station aliases are handled here so voice selection and catalog search agree.
bool radio_catalog_station_matches(const char *station_name, const char *query);

// Searches playable Chinese stations by station name without requiring a city.
// Curated presets are returned before the public directory results.
std::size_t radio_catalog_search_station(const char *query, RadioStation *stations,
                                         std::size_t capacity, RadioLocation *location,
                                         RadioCatalogCancelled cancelled = nullptr);

// Loads the most popular playable stations for a user-selected Chinese city.
// This skips IP geolocation and is used by the on-device city selector.
std::size_t radio_catalog_discover_city(const char *city, RadioStation *stations,
                                        std::size_t capacity,
                                        RadioLocation *location);

// Preferred profile location skips IP geolocation; empty city uses IP instead.
// Sparse local results are topped up with province results and curated presets.
// Voice requests may pass station keywords (including "" for any local station):
// stop directory lookups once that station is found, then add presets locally.
std::size_t radio_catalog_discover_location(const RadioLocation &preferred,
                                           RadioStation *stations, std::size_t capacity,
                                           RadioLocation *location,
                                           RadioCatalogCancelled cancelled = nullptr,
                                           const char *voice_station = nullptr);

// ---- On-device region browser -------------------------------------------
// A browsable region entry. Selecting a group drills into its children;
// selecting a leaf yields a location that can be queried for stations.
enum RadioRegionAction : uint8_t {
    kRegionActionNone = 0,
    kRegionActionLocation = 1,  // leaf: query city/region/country_code
};
struct RadioRegion {
    char label[24];        // Chinese display name
    char city[48];         // leaf: city name (Chinese) for the directory query
    char region[48];       // leaf: province name (Chinese)
    char country_code[4];  // leaf: CN/HK/MO/TW or a foreign code
    uint8_t action;        // RadioRegionAction
};

constexpr std::size_t kRadioForeignCountries = 8;
extern const RadioRegion kRadioForeignRegions[kRadioForeignCountries];

// Province list (34 province-level entries). Writes up to `capacity` entries
// into `out`; returns the number written.
std::size_t radio_catalog_provinces(RadioRegion *out, std::size_t capacity);
// Cities of a province (Chinese name). Writes up to `capacity`; returns count.
std::size_t radio_catalog_cities(const char *province, RadioRegion *out, std::size_t capacity);

// Loads the curated CCTV TV-audio preset catalog (no network).
std::size_t radio_catalog_tv_audio(RadioStation *stations, std::size_t capacity);
// Loads user-defined custom radio stations from NVS (no network).
std::size_t radio_catalog_custom(RadioStation *stations, std::size_t capacity);
