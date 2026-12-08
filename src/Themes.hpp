#pragma once
#include <Geode/Geode.hpp>
#include <vector>

// NOTE: object IDs below are PLACEHOLDERS. Tune them in-editor for each theme.
struct DecoRule {
    int objectID;      // decoration object to place
    float scale;       // relative scale
    float offsetX;     // offset from the source block (in units, 30 = 1 block)
    float offsetY;
    int zOrder;        // draw order (negative = behind)
    int colorChannel;  // GD color channel to assign (0 = leave default)
    float chance;      // 0..1 base probability, multiplied by intensity
};

struct DecoTheme {
    const char* name;
    std::vector<DecoRule> onSolid;   // rules applied to solid blocks
    std::vector<DecoRule> onHazard;  // rules applied to spikes/hazards
};

inline std::vector<DecoTheme> const& allThemes() {
    static std::vector<DecoTheme> const themes = {
        {"Nightmare", {{1, 0.5f, 0, 0, -3, 1005, 0.5f}}, {{8, 0.4f, 0, 15, -2, 1005, 0.3f}}},
        {"Neon",      {{1, 0.8f, 0, 0, -3, 1004, 0.6f}}, {{8, 0.3f, 0, 10, -2, 1004, 0.2f}}},
        {"Candy",     {{1, 0.6f, 0, 0, -3, 1003, 0.5f}}, {}},
        {"Voltage",   {{1, 0.7f, 0, 0, -3, 1002, 0.5f}}, {{8, 0.4f, 0, 12, -2, 1002, 0.3f}}},
        {"Frost",     {{1, 0.5f, 0, 0, -3, 1001, 0.5f}}, {{8, 0.3f, 0, 10, -2, 1001, 0.3f}}},
        {"Fortress",  {{1, 0.9f, 0, 0, -3, 1005, 0.4f}}, {}},
        {"Skyline",   {{1, 0.6f, 0, 0, -4, 1004, 0.4f}}, {}},
        {"Moonlit",   {{1, 0.5f, 0, 0, -3, 1003, 0.4f}}, {{8, 0.3f, 0, 10, -2, 1003, 0.2f}}},
    };
    return themes;
}
