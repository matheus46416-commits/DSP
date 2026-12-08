#pragma once
#include <QJsonObject>
#include <QString>
#include <glm/mat4x4.hpp>
class AnimationLibrary {
    QJsonObject clips;
    mutable QString sampledClip;
    mutable double sampledTime = 0.;
    mutable bool sampleValid = false;
    mutable QJsonObject firstBones, secondBones;
    mutable float sampleWeight = 0.F;

  public:
    bool load(const QString &path);
    bool contains(const QString &name) const {
        return clips.contains(name);
    }
    double duration(const QString &clip, double fallback) const {
        const double value = clips.value(clip).toObject().value("duration").toDouble();
        return value > 0. ? value : fallback;
    }
    bool continuousIdle() const { return importedScene || clips["continuousIdle"].toBool(); }
    bool usesImportedMaterials() const { return clips["importedMaterials"].toBool(); }
    QJsonObject rig() const { return clips["rig"].toObject(); }
    QJsonObject rigidRigMeshes() const { return clips["rigMeshes"].toObject(); }
    QJsonObject muzzles() const { return clips["muzzles"].toObject(); }
    bool firing(const QString &clip, double time) const;
    float frontalBlend(const QString &clip, double time) const;
    glm::mat4 sample(const QString &clip, const QString &bone, double time) const;
};
