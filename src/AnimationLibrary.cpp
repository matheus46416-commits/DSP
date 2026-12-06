#include "AnimationLibrary.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
bool AnimationLibrary::load(const QString &p) {
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QJsonParseError e;
    auto d = QJsonDocument::fromJson(f.readAll(), &e);
    if (e.error || !d.isObject())
        return false;
    clips = d.object();
    sampleValid = false;
    firstBones = {};
    secondBones = {};
    return !clips.isEmpty();
}
static void pose(const QJsonObject &j, glm::vec3 &p, glm::quat &q, glm::vec3 &s) {
    auto a = j["p"].toArray(), b = j["q"].toArray(), c = j["s"].toArray();
    p = a.size() == 3 ? glm::vec3(a[0].toDouble(), a[1].toDouble(), a[2].toDouble()) : glm::vec3(0);
    q = b.size() == 4
            ? glm::quat(b[0].toDouble(), b[1].toDouble(), b[2].toDouble(), b[3].toDouble())
            : glm::quat(1, 0, 0, 0);
    s = c.size() == 3 ? glm::vec3(c[0].toDouble(), c[1].toDouble(), c[2].toDouble()) : glm::vec3(1);
}
struct FrameSpan {
    QJsonObject first, second;
    float weight = 0;
};

static FrameSpan frameSpan(const QJsonArray &frames, double time) {
    if (frames.isEmpty())
        return {};
    int hi = 0;
    while (hi < frames.size() - 1 && frames[hi].toObject()["t"].toDouble() < time)
        ++hi;
    auto a = frames[std::max(0, hi - 1)].toObject();
    auto b = frames[hi].toObject();
    double start = a["t"].toDouble(), end = b["t"].toDouble();
    float weight = end > start ? std::clamp((time - start) / (end - start), 0., 1.) : 0;
    return {a, b, weight};
}

float AnimationLibrary::frontalBlend(const QString &clip, double time) const {
    const auto [a, b, w] = frameSpan(clips[clip].toObject()["frames"].toArray(), time);
    return std::clamp(glm::mix(float(a["frontal"].toDouble()), float(b["frontal"].toDouble()), w),
                      0.0F, 1.0F);
}

bool AnimationLibrary::firing(const QString &clip, double time) const {
    for (const auto &shot : clips["shots"].toObject()[clip].toArray()) {
        if (const double elapsed = time - shot.toDouble(); elapsed >= 0 && elapsed < .065)
            return true;
    }
    return false;
}

glm::mat4 AnimationLibrary::sample(const QString &clip, const QString &bone, double t) const {
    if (!sampleValid || sampledClip != clip || sampledTime != t) {
        const auto [first, second, weight] = frameSpan(clips[clip].toObject()["frames"].toArray(), t);
        sampledClip = clip;
        sampledTime = t;
        firstBones = first["bones"].toObject();
        secondBones = second["bones"].toObject();
        sampleWeight = weight;
        sampleValid = true;
    }
    const float w = sampleWeight;
    glm::vec3 p0, p1, s0, s1;
    glm::quat q0, q1;
    pose(firstBones.value(bone).toObject(), p0, q0, s0);
    pose(secondBones.value(bone).toObject(), p1, q1, s1);
    return glm::translate(glm::mat4(1), glm::mix(p0, p1, w)) *
           glm::mat4_cast(glm::normalize(glm::slerp(q0, q1, w))) *
           glm::scale(glm::mat4(1), glm::mix(s0, s1, w));
}
