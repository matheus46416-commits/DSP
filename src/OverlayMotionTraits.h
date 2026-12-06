#pragma once
#include <QString>
#include <algorithm>
#include <cmath>

// Preserve the original 16% step at 60 Hz; cap long stalls.
inline float wanderYawBlend(float seconds) {
    return 1.F - std::pow(.84F, 60.F * std::clamp(seconds, 0.F, .1F));
}
inline bool usesHumanoidMobMotion(const QString &path) {
    return (path.startsWith("models/Minecraft/") && path.endsWith("/steve.dae")) ||
           path == "models/Minecraft/Evoker/evoker.obj";
}

