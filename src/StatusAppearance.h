#pragma once
#include <QVector4D>
#include <QString>
namespace dsp::status {
inline QVector4D appearanceTint(const QString &status) {
    if (status == "charm") return {1.F,.32F,.72F,.78F};
    if (status == "freeze") return {.28F,.62F,1.F,.82F};
    if (status == "poison") return {.65F,.22F,.9F,.8F};
    if (status == "infection") return {.28F,.9F,.3F,.8F};
    if (status == "stone") return {.5F,.5F,.5F,1.F};
    return {};
}
inline bool usesLowHpIdle(const QString &status) {
    return status == "charm" || status == "panic" || status == "stun" ||
           status == "poison" || status == "fear" || status == "infection";
}
}
