#pragma once
#include <QString>
inline bool usesHumanoidMobMotion(const QString &path) {
    return (path.startsWith("models/Minecraft/") && path.endsWith("/steve.dae")) ||
           path == "models/Minecraft/Evoker/evoker.obj";
}

