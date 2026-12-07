#pragma once
#include "InteractionManager.h"
#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <algorithm>
#include <utility>

namespace dsp {
// Decode the immutable resource manifest once, rather than traversing JSON
// objects and arrays for every visible particle and projectile on every paint.
class InteractionEffectFrames {
    struct Clip {
        QList<QString> files;
        bool smooth = false;
    };
    QHash<QString, Clip> clips;
public:
    struct Frame {
        QString file;
        bool smooth;
    };

    explicit InteractionEffectFrames(const QJsonObject &manifest) {
        for (auto it = manifest.constBegin(); it != manifest.constEnd(); ++it) {
            const auto entry = it.value().toObject();
            const auto frames = entry.value("frames").toArray();
            Clip clip;
            clip.smooth = entry.value("filter").toString() == "smooth";
            clip.files.reserve(frames.size());
            for (const auto &frame : frames)
                clip.files.append(frame.toObject().value("file").toString());
            clips.insert(it.key(), std::move(clip));
        }
    }

    std::optional<Frame> select(const InteractionSprite &sprite, double age,
                                double remaining) const {
        const bool ending = !sprite.ending.isEmpty() && remaining < .75;
        const auto clip = clips.constFind(ending ? sprite.ending : sprite.id);
        if (clip == clips.constEnd())
            return std::nullopt;
        const int first = std::clamp(sprite.first, 0, int(clip->files.size()));
        const int count = std::min(sprite.count, int(clip->files.size()) - first);
        if (count <= 0)
            return std::nullopt;
        const int tick = std::max(0, int((ending ? .75 - remaining : age) * sprite.fps));
        const int index = first + (sprite.loop && !ending ? tick % count : std::min(count - 1, tick));
        return Frame{clip->files[index], clip->smooth};
    }
};
} // namespace dsp
