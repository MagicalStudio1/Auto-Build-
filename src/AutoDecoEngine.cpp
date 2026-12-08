#include "AutoDecoEngine.hpp"
using namespace geode::prelude;

// Deterministic hash -> [0,1): same layout + theme gives same result every time.
static float hash01(float x, float y, int salt) {
    uint32_t h = static_cast<uint32_t>(x * 73856093.f) ^ static_cast<uint32_t>(y * 19349663.f) ^ (salt * 83492791u);
    h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
    return (h & 0xFFFFFF) / float(0x1000000);
}

static void place(
    LevelEditorLayer* lel, GameObject* src, std::vector<DecoRule> const& rules,
    float intensity, int salt, std::vector<GameObject*>& out
) {
    auto pos = src->getPosition();
    for (size_t i = 0; i < rules.size(); ++i) {
        auto const& r = rules[i];
        if (hash01(pos.x, pos.y, salt + static_cast<int>(i)) > r.chance * intensity) continue;

        auto deco = lel->createObject(r.objectID, ccp(pos.x + r.offsetX, pos.y + r.offsetY), true);
        if (!deco) continue;
        deco->setScale(r.scale);
        deco->m_zOrder = r.zOrder;
        // Colour channel assignment: verify field names against current bindings.
        if (r.colorChannel && deco->m_baseColor) deco->m_baseColor->m_colorID = r.colorChannel;
        out.push_back(deco);
    }
}

std::vector<GameObject*> AutoDecoEngine::apply(
    LevelEditorLayer* lel, DecoTheme const& theme, int intensityPercent
) {
    std::vector<GameObject*> created;
    float intensity = std::clamp(intensityPercent, 0, 100) / 100.f;
    if (intensity <= 0.f) return created;

    // Snapshot first: we add objects while iterating.
    std::vector<GameObject*> sources;
    for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) sources.push_back(obj);

    int salt = static_cast<int>(std::hash<std::string>{}(theme.name) & 0xFFFF);
    for (auto obj : sources) {
        switch (obj->m_objectType) {
            case GameObjectType::Solid:  place(lel, obj, theme.onSolid, intensity, salt, created); break;
            case GameObjectType::Hazard: place(lel, obj, theme.onHazard, intensity, salt, created); break;
            default: break;
        }
    }
    return created;
}

void AutoDecoEngine::revert(LevelEditorLayer* lel, std::vector<GameObject*> const& created) {
    for (auto obj : created) lel->removeObject(obj, true);
}
