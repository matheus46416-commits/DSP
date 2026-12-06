#include "AnimationLibrary.h"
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
    std::cout << samples
              << " animation samples finite and rigid; missing animation returns identity\n";
}
