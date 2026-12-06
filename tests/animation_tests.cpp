#include "AnimationLibrary.h"
#include "OverlayMotionTraits.h"
#include <QCoreApplication>
#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    AnimationLibrary library;
    if (!library.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/animations/clips.json"))
        return 1;
    int samples = 0;
    for (const QString &name : QStringList{"attack", "hurt", "victory", "exorcise"}) {
        if (!library.contains(name))
            return 2;
        double duration = name == "attack"    ? 1.2
                          : name == "hurt"    ? .65
                          : name == "victory" ? 2.4
                                              : 1.6;
        for (int i = 0; i <= 120; ++i) {
            auto m = library.sample(name, "node-Bone22", duration * i / 120);
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    if (!std::isfinite(m[c][r]))
                        return 3;
            if (std::abs(glm::determinant(glm::mat3(m)) - 1) > 1e-4)
                return 4;
            ++samples;
        }
    }
    auto missing = library.sample("missing", "missing", 0);
    if (missing != glm::mat4(1))
        return 5;
    if (library.frontalBlend("victory", 1.25) != 0 ||
        library.frontalBlend("missing", 1.25) != 0)
        return 6;
    if (!library.load(QStringLiteral(JACKFROST_SOURCE_DIR) + "/animations/thor.json"))
        return 7;
    const auto midway = library.frontalBlend("victory", .515);
    if (library.frontalBlend("victory", 0) != 0 ||
        library.frontalBlend("victory", 1.25) != 1 ||
        library.frontalBlend("victory", 2.4) != 0 || std::abs(midway - .5F) > .01F)
        return 8;
    if (std::abs(wanderYawBlend(1.F / 60.F) - .16F) > 1.e-6F ||
        wanderYawBlend(0.F) != 0.F || wanderYawBlend(-1.F) != 0.F ||
        wanderYawBlend(10.F) != wanderYawBlend(.1F))
        return 9;
    const auto simulate = [](int fps) {
        float yaw = 0.F;
        for (int i = 0; i < fps / 5; ++i)
            yaw += wanderYawBlend(1.F / fps) * (90.F - yaw);
        return yaw;
    };
    if (std::abs(simulate(30) - simulate(60)) > .001F ||
        std::abs(simulate(120) - simulate(60)) > .001F)
        return 10;
    if (renderIntervalMs(true, 0) != 33 || renderIntervalMs(false, 0) != 25 ||
        renderIntervalMs(true, 60) != 17 || renderIntervalMs(false, 30) != 33 ||
        renderIntervalMs(false, 61) != 25 || renderIntervalMs(true, -1) != 33)
        return 11;
    std::cout << samples
              << " animation samples finite and rigid; missing animation returns identity\n";
}
