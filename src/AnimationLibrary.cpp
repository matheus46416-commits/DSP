#include "AnimationLibrary.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <assimp/anim.h>
#include <assimp/scene.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
bool AnimationLibrary::load(const QString &p) {
    importedScene = nullptr;
    importedNames.clear();
    nativeTracks.clips.clear();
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

bool AnimationLibrary::loadAssimp(const aiScene *scene, const QJsonObject &mapping, const QString &glbPath) {
    importedScene = nullptr;
    importedNames.clear();
    nativeTracks.clips.clear();
    if (!scene || !scene->mRootNode || mapping.isEmpty()) return false;
    QMap<QString, QString> resolved;
    for (auto it = mapping.begin(); it != mapping.end(); ++it) {
        if (!it.value().isString() || it.value().toString().isEmpty()) return false;
        const QByteArray wanted = it.value().toString().toUtf8();
        bool found = false;
        for (unsigned int i = 0; i < scene->mNumAnimations; ++i) {
            const aiAnimation *animation = scene->mAnimations[i];
            if (animation && animation->mName == aiString(wanted.constData()) &&
                std::isfinite(animation->mDuration) && animation->mDuration > 0. && animation->mNumChannels > 0) {
                resolved.insert(it.key(), it.value().toString()); found = true; break;
            }
        }
        if (!found) return false;
    }
    if (!resolved.contains(QStringLiteral("idle"))) return false;
    if (!glbPath.isEmpty()) {
        if (!nativeTracks.load(glbPath, mapping)) return false;
        for (auto clip=nativeTracks.clips.cbegin();clip!=nativeTracks.clips.cend();++clip)
            for(auto node=clip.value().nodes.cbegin();node!=clip.value().nodes.cend();++node)
                if(!scene->mRootNode->FindNode(aiString(node.key().toUtf8().constData()))) return false;
    }
    clips = QJsonObject{};
    sampleValid = false;
    importedScene = scene; importedNames = resolved; return true;
}

static const aiAnimation *findAnimation(const aiScene *scene, const QMap<QString, QString> &names,
                                        const QString &action) {
    if (!scene || !names.contains(action)) return nullptr;
    const QByteArray wanted = names.value(action).toUtf8();
    for (unsigned int i = 0; i < scene->mNumAnimations; ++i)
        if (scene->mAnimations[i] && scene->mAnimations[i]->mName == aiString(wanted.constData()))
            return scene->mAnimations[i];
    return nullptr;
}

double AnimationLibrary::duration(const QString &clip, double fallback) const {
    if (const auto it = nativeTracks.clips.constFind(clip); it != nativeTracks.clips.cend()) return it.value().duration;
    if (const auto *a = findAnimation(importedScene, importedNames, clip)) {
        const double rate = a->mTicksPerSecond > 0. ? a->mTicksPerSecond : 25.;
        const double value = a->mDuration / rate;
        if (std::isfinite(value) && value > 0.) return value;
    }
    const double value = clips.value(clip).toObject().value("duration").toDouble();
    return value > 0. ? value : fallback;
}

bool AnimationLibrary::hasImportedNodeChannel(const QString &action, const QString &node) const {
    if (const auto it = nativeTracks.clips.constFind(action); it != nativeTracks.clips.cend()) return it.value().nodes.contains(node);
    const auto *a = findAnimation(importedScene, importedNames, action);
    if (!a) return false;
    const QByteArray wanted = node.toUtf8();
    for (unsigned int i = 0; i < a->mNumChannels; ++i)
        if (a->mChannels[i] && a->mChannels[i]->mNodeName == aiString(wanted.constData())) return true;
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
    if (const auto clip = nativeTracks.clips.constFind(action); clip != nativeTracks.clips.cend()) {
        const auto track = clip.value().nodes.constFind(node);
        if (track == clip.value().nodes.cend()) return glm::mat4(1.F);
        const double t = std::isfinite(seconds) ? std::max(0., seconds) : 0.;
        const double d = clip.value().duration;
        return track.value().sample(loop ? std::fmod(t,d) : std::min(t,d));
    }
    const auto *a = findAnimation(importedScene, importedNames, action);
    if (!a) return glm::mat4(1.F);
    const QByteArray wanted = node.toUtf8(); const aiNodeAnim *channel = nullptr;
    for (unsigned int i = 0; i < a->mNumChannels; ++i)
        if (a->mChannels[i] && a->mChannels[i]->mNodeName == aiString(wanted.constData())) { channel = a->mChannels[i]; break; }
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
// Fit in the same world space as the imported skinning palette. Do not
// flatten the live scene or apply the mesh transform a second time.
bool AnimationLibrary::fitAssimp(const aiScene *scene, float renderSize,
                                 const glm::mat4 &orientation, glm::mat4 &fit) {
    if (!scene || !scene->mRootNode || !std::isfinite(renderSize) || renderSize <= 0.F)
        return false;
    const auto global = [](const aiNode *node) {
        aiMatrix4x4 transform;
        for (; node; node = node->mParent)
            transform = node->mTransformation * transform;
        return transform;
    };
    glm::vec3 low(std::numeric_limits<float>::max()), high(std::numeric_limits<float>::lowest());
    bool any = false;
    const auto visit = [&](auto &&self, const aiNode *node) -> bool {
        for (unsigned int m = 0; m < node->mNumMeshes; ++m) {
            if (node->mMeshes[m] >= scene->mNumMeshes) return false;
            const auto *mesh = scene->mMeshes[node->mMeshes[m]];
            if (!mesh || !mesh->mVertices) return false;
            std::vector<aiVector3D> points(mesh->mNumVertices);
            std::vector<float> weights(mesh->mNumVertices, 0.F);
            for (unsigned int i = 0; i < mesh->mNumBones; ++i) {
                const auto *bone = mesh->mBones[i];
                if (!bone) return false;
                const auto *joint = scene->mRootNode->FindNode(bone->mName);
                if (!joint) return false;
                const auto skin = global(joint) * bone->mOffsetMatrix;
                for (unsigned int k = 0; k < bone->mNumWeights; ++k) {
                    const auto &w = bone->mWeights[k];
                    if (w.mVertexId >= mesh->mNumVertices || !std::isfinite(w.mWeight) || w.mWeight < 0.F)
                        return false;
                    points[w.mVertexId] += (skin * mesh->mVertices[w.mVertexId]) * w.mWeight;
                    weights[w.mVertexId] += w.mWeight;
                }
            }
            const auto rigid = global(node);
            for (unsigned int i = 0; i < mesh->mNumVertices; ++i) {
                const auto v = weights[i] > 0.F ? points[i] / weights[i] : rigid * mesh->mVertices[i];
                const glm::vec3 point = orientation * glm::vec4(v.x, v.y, v.z, 1.F);
                if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
                    return false;
                low = glm::min(low, point);
                high = glm::max(high, point);
                any = true;
            }
        }
        for (unsigned int i = 0; i < node->mNumChildren; ++i)
            if (!self(self, node->mChildren[i])) return false;
        return true;
    };
    if (!visit(visit, scene->mRootNode) || !any) return false;
    const auto size = high - low;
    const float extent = std::max(size.y, std::hypot(size.x, size.z));
    if (!std::isfinite(extent) || extent <= 0.F) return false;
    const glm::vec3 ground(low.x + size.x / 2.F, low.y, low.z + size.z / 2.F);
    const float scale = renderSize / extent;
    if (!std::isfinite(scale) || scale <= 0.F) return false;
    fit = glm::scale(glm::mat4(1.F), glm::vec3(scale)) *
          glm::translate(glm::mat4(1.F), -ground) * orientation;
    return true;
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
