#pragma once
#include <QJsonObject>
#include <QMap>
#include <QString>
#include <glm/mat4x4.hpp>
#include "GlbAnimationTracks.h"
struct aiScene;
class AnimationLibrary {
    QJsonObject clips;
    mutable QString sampledClip;
    mutable double sampledTime = 0.;
    mutable bool sampleValid = false;
    mutable QJsonObject firstBones, secondBones;
    mutable float sampleWeight = 0.F;
    const aiScene *importedScene = nullptr;
    QMap<QString, QString> importedNames;
    GlbAnimationTracks nativeTracks;

  public:
    bool load(const QString &path);
    bool loadAssimp(const aiScene *scene, const QJsonObject &mapping, const QString &glbPath = {});
    bool usesImportedAnimations() const { return !importedNames.isEmpty(); }
    bool hasImportedNodeChannel(const QString &action, const QString &node) const;
    glm::mat4 sampleImportedNode(const QString &action, const QString &node, double time, bool loop = true) const;
    static bool fitAssimp(const aiScene *scene, float renderSize, const glm::mat4 &orientation, glm::mat4 &fit);
    bool contains(const QString &name) const {
        return importedScene ? importedNames.contains(name) : clips.contains(name);
    }
    double duration(const QString &clip, double fallback) const;
    bool continuousIdle() const { return importedScene || clips["continuousIdle"].toBool(); }
    bool usesImportedMaterials() const { return clips["importedMaterials"].toBool(); }
    QJsonObject rig() const { return clips["rig"].toObject(); }
    QJsonObject rigidRigMeshes() const { return clips["rigMeshes"].toObject(); }
    QJsonObject muzzles() const { return clips["muzzles"].toObject(); }
    bool firing(const QString &clip, double time) const;
    float frontalBlend(const QString &clip, double time) const;
    glm::mat4 sample(const QString &clip, const QString &bone, double time) const;
};
