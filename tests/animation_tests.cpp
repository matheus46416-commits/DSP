#include "AnimationLibrary.h"
#include "OverlayMotionTraits.h"
#include <QCoreApplication>
#include <cmath>
#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <limits>
#include <map>
#include <vector>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/geometric.hpp>
#include <iostream>
static bool importedRegression() {
    aiScene scene;
    scene.mRootNode = new aiNode("root");
    scene.mRootNode->mTransformation.b2 = 2.F;
    scene.mRootNode->mTransformation.a4 = 10.F;
    scene.mNumAnimations = 1;
    scene.mAnimations = new aiAnimation*[1]{new aiAnimation};
    auto *animation = scene.mAnimations[0];
    animation->mName = aiString("b00");
    animation->mDuration = 4.;
    animation->mTicksPerSecond = 2.;
    animation->mNumChannels = 1;
    animation->mChannels = new aiNodeAnim*[1]{new aiNodeAnim};
    auto *channel = animation->mChannels[0];
    channel->mNodeName = aiString("root");
    channel->mNumPositionKeys = 2;
    channel->mPositionKeys = new aiVectorKey[2];
    channel->mPositionKeys[0].mTime = 0.;
    channel->mPositionKeys[0].mValue = aiVector3D(10, 0, 0);
    channel->mPositionKeys[1].mTime = 4.;
    channel->mPositionKeys[1].mValue = aiVector3D(14, 0, 0);
    AnimationLibrary library;
    if (!library.loadAssimp(&scene, QJsonObject{{"idle", "b00"}, {"attack", "b00"}}) ||
        library.duration("idle", 0.) != 2.) return false;
    const auto a = library.sampleImportedNode("idle", "root", 0.);
    const auto b = library.sampleImportedNode("idle", "root", 1.);
    const auto end = library.sampleImportedNode("attack", "root", 2., false);
    const auto loop = library.sampleImportedNode("idle", "root", 2., true);
    if (a[1][1] != 2.F || b[1][1] != 2.F || b[3][0] != 12.F ||
        end[3][0] != 14.F || loop != a) return false;
    for (const auto &m : {a, b, end, loop})
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                if (!std::isfinite(m[c][r])) return false;
    scene.mNumMeshes = 1;
    scene.mMeshes = new aiMesh*[1]{new aiMesh};
    scene.mRootNode->mNumMeshes = 1;
    scene.mRootNode->mMeshes = new unsigned int[1]{0};
    auto *mesh = scene.mMeshes[0];
    mesh->mNumVertices = 2;
    mesh->mVertices = new aiVector3D[2]{{0, 0, 0}, {0, 2, 0}};
    mesh->mNumBones = 1;
    mesh->mBones = new aiBone*[1]{new aiBone};
    auto *bone = mesh->mBones[0];
    bone->mName = aiString("root");
    bone->mNumWeights = 1;
    bone->mWeights = new aiVertexWeight[1]{{0, .5F}};
    // The first point is skinned with a non-unit weight and the second
    // follows the rigid node. Both must be fitted in the same space.
    glm::mat4 fit(1.F);
    if (!AnimationLibrary::fitAssimp(&scene, 3.F, glm::mat4(1.F), fit)) return false;
    const auto bottom = fit * glm::vec4(10, 0, 0, 1);
    const auto top = fit * glm::vec4(10, 4, 0, 1);
    if (glm::length(glm::vec3(bottom)) > 1.e-5F ||
        glm::length(glm::vec3(top) - glm::vec3(0, 3, 0)) > 1.e-5F) return false;
    return !AnimationLibrary::fitAssimp(&scene, 0.F, glm::mat4(1.F), fit);
}

static glm::mat4 testMatrix(const aiMatrix4x4 &m) {
    return glm::mat4(m.a1,m.b1,m.c1,m.d1, m.a2,m.b2,m.c2,m.d2,
                     m.a3,m.b3,m.c3,m.d3, m.a4,m.b4,m.c4,m.d4);
}

// Compare the geometry, not just matrix finiteness. Reference bounds were
// independently calculated from each supplied GLB's first b00 TRS values,
// JOINTS_0, WEIGHTS_0 and inverseBindMatrices, in glTF world coordinates.
static bool initialGeometry(const aiScene *scene, const AnimationLibrary &library, const QString &id) {
    std::map<std::string, glm::mat4> transforms;
    std::vector<glm::mat4> owners(scene->mNumMeshes,glm::mat4(1.F));
    const auto visit = [&](auto &&self, const aiNode *node, const glm::mat4 &parent) -> void {
        const QString name = QString::fromUtf8(node->mName.C_Str());
        const auto local = library.hasImportedNodeChannel("idle",name)
            ? library.sampleImportedNode("idle",name,0.,false) : testMatrix(node->mTransformation);
        const auto global = parent * local;
        transforms.emplace(node->mName.C_Str(),global);
        for (unsigned i=0;i<node->mNumMeshes;++i) owners.at(node->mMeshes[i])=global;
        for (unsigned i=0;i<node->mNumChildren;++i) self(self,node->mChildren[i],global);
    };
    visit(visit,scene->mRootNode,glm::mat4(1.F));
    glm::vec3 low(std::numeric_limits<float>::max()), high(std::numeric_limits<float>::lowest());
    for (unsigned i=0;i<scene->mNumMeshes;++i) {
        const auto *mesh=scene->mMeshes[i];
        std::vector<glm::vec3> points(mesh->mNumVertices,glm::vec3(0.F));
        std::vector<float> weights(mesh->mNumVertices,0.F);
        for (unsigned j=0;j<mesh->mNumBones;++j) {
            const auto *bone=mesh->mBones[j];
            const auto transform=transforms.find(bone->mName.C_Str());
            if(transform==transforms.end()) return false;
            const auto skin=transform->second*testMatrix(bone->mOffsetMatrix);
            for(unsigned k=0;k<bone->mNumWeights;++k) {
                const auto &w=bone->mWeights[k];
                if(w.mVertexId>=mesh->mNumVertices) return false;
                const auto &v=mesh->mVertices[w.mVertexId];
                points[w.mVertexId]+=glm::vec3(skin*glm::vec4(v.x,v.y,v.z,1.F))*w.mWeight;
                weights[w.mVertexId]+=w.mWeight;
            }
        }
        for(unsigned j=0;j<mesh->mNumVertices;++j) {
            const auto &v=mesh->mVertices[j];
            const auto p=weights[j]>0.F?points[j]/weights[j]:glm::vec3(owners[i]*glm::vec4(v.x,v.y,v.z,1.F));
            if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)) return false;
            low=glm::min(low,p);high=glm::max(high,p);
        }
    }
    glm::vec3 expectedLow,expectedHigh;
    if(id=="Thor") {expectedLow={-1.2494F,-.0216F,-1.5064F};expectedHigh={1.4489F,2.3289F,.9612F};}
    else if(id=="JackFrost") {expectedLow={-.3676F,-.0002F,-.4215F};expectedHigh={.3676F,1.1115F,.4214F};}
    else {expectedLow={-.3399F,-.0004F,-.2807F};expectedHigh={.3322F,1.7606F,.3449F};}
    if(glm::length(low-expectedLow)>.035F||glm::length(high-expectedHigh)>.035F) {
        std::cerr << id.toStdString() << " first idle geometry mismatch: min "
                  << low.x << ',' << low.y << ',' << low.z << " max "
                  << high.x << ',' << high.y << ',' << high.z << '\n';
        return false;
    }
    return true;
}

static bool externalModelRegression(const QString &id) {
    const QString root = QStringLiteral(JACKFROST_SOURCE_DIR) + "/";
    QFile file(root + "catalog/characters/" + id + ".json");
    if (!file.open(QIODevice::ReadOnly)) return false;
    const auto data = QJsonDocument::fromJson(file.readAll()).object();
    const auto mapping = data.value("animationClips").toObject();
    if (mapping.isEmpty()) return false;
    const auto path = root + data.value("model").toString();
    if (!QFileInfo::exists(path)) {
        std::cerr << "Required external asset missing: " << path.toStdString() << '\n';
        return false;
    }
    Assimp::Importer importer;
    const auto *scene = importer.ReadFile(path.toStdString(), aiProcess_Triangulate | aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices | aiProcess_LimitBoneWeights | aiProcess_ImproveCacheLocality);
    AnimationLibrary library;
    glm::mat4 fit(1.F);
    if (!library.loadAssimp(scene, mapping, path) ||
        !AnimationLibrary::fitAssimp(scene, float(data.value("renderSize").toDouble()), glm::mat4(1.F), fit))
        return false;
    if (!initialGeometry(scene,library,id)) return false;
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            if (!std::isfinite(fit[c][r])) return false;
    for (auto it = mapping.begin(); it != mapping.end(); ++it) {
        const double duration = library.duration(it.key(), 0.);
        if (!std::isfinite(duration) || duration <= 0.) return false;
        bool changed = false;
        const auto visit = [&](auto &&self, const aiNode *node) -> bool {
            const QString name = QString::fromUtf8(node->mName.C_Str());
            if (library.hasImportedNodeChannel(it.key(), name)) {
                const auto initial = library.sampleImportedNode(it.key(), name, 0., false);
                for (int frame = 0; frame <= 8; ++frame) {
                    const auto m = library.sampleImportedNode(it.key(), name, duration * frame / 8., false);
                    for (int c = 0; c < 4; ++c)
                        for (int r = 0; r < 4; ++r) {
                            if (!std::isfinite(m[c][r])) return false;
                            if (std::abs(m[c][r] - initial[c][r]) > 1.e-5F) changed = true;
                        }
                }
            }
            for (unsigned int i = 0; i < node->mNumChildren; ++i)
                if (!self(self, node->mChildren[i])) return false;
            return true;
        };
        if (!visit(visit, scene->mRootNode) || !changed) return false;
    }
    return true;
}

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
    if (!importedRegression()) return 12;
    GlbAnimationTracks::Track cubic;
    cubic.mode = GlbAnimationTracks::Mode::Cubic;
    cubic.time = {0.,2.};
    cubic.value = {glm::vec4(0),glm::vec4(1),glm::vec4(2),glm::vec4(0),glm::vec4(3),glm::vec4(0)};
    if (cubic.sample(0.).x != 1.F || cubic.sample(2.).x != 3.F ||
        std::abs(cubic.sample(1.).x-2.5F)>1.e-5F) return 14;
    GlbAnimationTracks::Track step;
    step.mode = GlbAnimationTracks::Mode::Step;
    step.time = {0.,2.};
    step.value = {glm::vec4(1),glm::vec4(3)};
    if (step.sample(1.).x != 1.F || step.sample(2.).x != 3.F) return 15;
    for (const QString &id : {QStringLiteral("Thor"), QStringLiteral("JackFrost"), QStringLiteral("DemiFiend")})
        if (!externalModelRegression(id)) return 13;
    std::cout << samples
              << " animation samples finite and rigid; missing animation returns identity\n";
}
