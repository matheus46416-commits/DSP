#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <optional>
namespace dsp {
inline QString moveAction(const QJsonValue &value) {
    return value.isString() ? value.toString() : value.toObject().value("action").toString();
}
struct MoveTiming { double duration, effect; };
inline std::optional<MoveTiming> moveTiming(const QJsonValue &value, const QJsonObject &actions) {
    const auto obj = value.toObject();
    const auto action = moveAction(value);
    if (action.isEmpty() || (!obj.contains("effect_frame") && !obj.contains("effect_ms"))) return {};
    if (obj.contains("effect_frame") && obj.contains("effect_ms")) return {};
    const auto frames = actions.value(action).toArray();
    int total = 0, effect = -1;
    if (obj.contains("effect_frame")) {
        const int index = obj.value("effect_frame").toInt(-1);
        if (index < 1 || index > frames.size() || frames.size() > 256) return {};
        for (qsizetype i=0; i<frames.size(); ++i) {
            if (!frames[i].isObject()) return {};
            const int ms = frames[i].toObject().value("duration_ms").toInt(100);
            if (ms < 1 || ms > 60000) return {};
            if (i == index-1) effect = total;
            total += ms;
        }
        if (obj.contains("duration_ms") && obj.value("duration_ms").toInt(-1) != total) return {};
    } else {
        total = obj.value("duration_ms").toInt(-1);
        effect = obj.value("effect_ms").toInt(-1);
    }
    if (total < 1 || total > 60000 || effect < 0 || effect >= total) return {};
    return MoveTiming{total/1000., effect/1000.};
}
}
