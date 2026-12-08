#pragma once
#include <Geode/Geode.hpp>
#include "Themes.hpp"

class AutoDecoEngine {
public:
    // Applies a theme to every solid/hazard in the editor. Returns created objects.
    static std::vector<GameObject*> apply(
        LevelEditorLayer* lel, DecoTheme const& theme, int intensityPercent
    );
    static void revert(LevelEditorLayer* lel, std::vector<GameObject*> const& created);
};
