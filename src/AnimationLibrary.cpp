#include "AnimationLibrary.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <assimp/anim.h>
#include <assimp/scene.h>
#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
bool AnimationLibrary::load(const QString &p) {
    importedScene = nullptr;
    importedNames.clear();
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

bool AnimationLibrary::loadAssimp(const aiScene *scene, const QJsonObject &mapping) {
    importedScene = nullptr;
    importedNames.clear();
    if (!scene || !scene->mRootNode || mapping.isEmpty()) return false;
    QMap<QString, QString> resolved;
    for (auto it = mapping.begin(); it != mapping.end(); ++it) {
        if (!it.value().isString() || it.value().toString().isEmpty()) return false;
        const QByteArray wanted = it.value().toString().toUtf8();
        bool found = false;
        for (unsigned int i = 0; i < scene->mNumAnimations; ++i) {
            const aiAnimation *animation = scene->mAnimations[i];
            if (animation && animation->mName == wanted.constData() &&
                std::isfinite(animation->mDuration) && animation->mDuration > 0. && animation->mNumChannels > 0) {
                resolved.insert(it.key(), it.value().toString()); found = true; break;
            }
        }
        if (!found) return false;
    }
    if (!resolved.contains(QStringLiteral("idle"))) return false;
    clips = QJsonObject{};
    sampleValid = false;
    importedScene = scene; importedNames = resolved; return true;
}

static const aiAnimation *findAnimation(const aiScene *scene, const QMap<QString, QString> &names,
                                        const QString &action) {
    if (!scene || !names.contains(action)) return nullptr;
    const QByteArray wanted = names.value(action).toUtf8();
    for (unsigned int i = 0; i < scene->mNumAnimations; ++i)
        if (scene->mAnimations[i] && scene->mAnimations[i]->mName == wanted.constData())
            return scene->mAnimations[i];
    return nullptr;
}

double AnimationLibrary::duration(const QString &clip, double fallback) const {
    if (const auto *a = findAnimation(importedScene, importedNames, clip)) {
        const double rate = a->mTicksPerSecond > 0. ? a->mTicksPerSecond : 25.;
        const double value = a->mDuration / rate;
        if (std::isfinite(value) && value > 0.) return value;
    }
    const double value = clips.value(clip).toObject().value("duration").toDouble();
    return value > 0. ? value : fallback;
}

bool AnimationLibrary::hasImportedNodeChannel(const QString &action, const QString &node) const {
    const auto *a = findAnimation(importedScene, importedNames, action);
    if (!a) return false;
    const QByteArray wanted = node.toUtf8();
    for (unsigned int i = 0; i < a->mNumChannels; ++i)
        if (a->mChannels[i] && a->mChannels[i]->mNodeName == wanted.constData()) return true;
    return false;
}

static aiVector3D sampleVector(const aiVectorKey *keys, unsigned int count, double t,
                               const aiVector3D &fallback) {
    if (!count) return fallback;
    if (count == 1 || t <= keys[0].mTime) return keys[0].mValue;
    if (t >= keys[count - 1].mTime) return keys[count - 1].mValue;
    unsigned int hi = 1; while (hi < count && keys[hi].mTime < t) ++hi;
    const auto &a = keys[hi - 1]; const auto &b = keys[hi];
    const double span = b.mTime - a.mTime;
    return a.mValue + (b.mValue - a.mValue) * (span > 0. ? float((t-a.mTime)/span) : 0.F);
}

static aiQuaternion sampleRotation(const aiQuatKey *keys, unsigned int count, double t,
                                   const aiQuaternion &fallback) {
    if (!count) return fallback;
    if (count == 1 || t <= keys[0].mTime) return keys[0].mValue;
    if (t >= keys[count - 1].mTime) return keys[count - 1].mValue;
    unsigned int hi = 1; while (hi < count && keys[hi].mTime < t) ++hi;
    const auto &a = keys[hi - 1]; const auto &b = keys[hi];
    const double span = b.mTime - a.mTime;
    aiQuaternion result;
    aiQuaternion::Interpolate(result, a.mValue, b.mValue, span > 0. ? float((t-a.mTime)/span) : 0.F);
    result.Normalize(); return result;
}

glm::mat4 AnimationLibrary::sampleImportedNode(const QString &action, const QString &node, double seconds, bool loop) const {
    const auto *a = findAnimation(importedScene, importedNames, action);
    if (!a) return glm::mat4(1.F);
    const QByteArray wanted = node.toUtf8(); const aiNodeAnim *channel = nullptr;
    for (unsigned int i = 0; i < a->mNumChannels; ++i)
        if (a->mChannels[i] && a->mChannels[i]->mNodeName == wanted.constData()) { channel = a->mChannels[i]; break; }
    if (!channel) return glm::mat4(1.F);
    const double rate = a->mTicksPerSecond > 0. ? a->mTicksPerSecond : 25.;
    double ticks = std::isfinite(seconds) ? std::max(0., seconds) * rate : 0.;
    if (a->mDuration > 0.)
        ticks = loop ? std::fmod(ticks, a->mDuration) : std::min(ticks, a->mDuration);
    aiVector3D bindPosition(0,0,0), bindScale(1,1,1);
    aiQuaternion bindRotation;
    if (const auto *bindNode = importedScene->mRootNode->FindNode(channel->mNodeName))
        bindNode->mTransformation.Decompose(bindScale, bindRotation, bindPosition);
    const aiVector3D p = sampleVector(channel->mPositionKeys, channel->mNumPositionKeys, ticks, bindPosition);
    const aiVector3D sc = sampleVector(channel->mScalingKeys, channel->mNumScalingKeys, ticks, bindScale);
    const aiQuaternion r = sampleRotation(channel->mRotationKeys, channel->mNumRotationKeys, ticks, bindRotation);
    const glm::quat q(r.w, r.x, r.y, r.z);
    return glm::translate(glm::mat4(1.F), glm::vec3(p.x,p.y,p.z)) * glm::mat4_cast(glm::normalize(q)) *
           glm::scale(glm::mat4(1.F), glm::vec3(sc.x,sc.y,sc.z));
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
