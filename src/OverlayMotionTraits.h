#pragma once
#include <QString>
#include <algorithm>
#include <cmath>

// Preserve the original 16% step at 60 Hz; cap long stalls.
inline float wanderYawBlend(float seconds) {
    return 1.F - std::pow(.84F, 60.F * std::clamp(seconds, 0.F, .1F));
}
// Invalid override retains established cadence.
inline int renderIntervalMs(bool sprite, int requestedFps) {
    return requestedFps >= 15 && requestedFps <= 60
        ? (1000 + requestedFps / 2) / requestedFps : (sprite ? 33 : 25);
}
inline bool usesHumanoidMobMotion(const QString &path) {
    return (path.startsWith("models/Minecraft/") && path.endsWith("/steve.dae")) ||
           path == "models/Minecraft/Evoker/evoker.obj";
}

