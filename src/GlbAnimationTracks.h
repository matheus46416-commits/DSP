#pragma once
#include <QByteArray>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QtEndian>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

// Read animation accessors directly, preserving the glTF interpolation mode.
// Assimp still owns geometry, materials and inverse-bind matrices.
class GlbAnimationTracks {
public:
    enum class Mode { Linear, Step, Cubic };
    struct Track {
        Mode mode = Mode::Linear;
        bool rotation = false;
        std::vector<double> time;
        std::vector<glm::vec4> value;
        glm::vec4 sample(double seconds) const {
            const size_t stride = mode == Mode::Cubic ? 3 : 1;
            const size_t center = stride == 3 ? 1 : 0;
            const auto key = [&](size_t i) { return value[i * stride + center]; };
            if (seconds <= time.front()) return key(0);
            if (seconds >= time.back()) return key(time.size() - 1);
            const size_t hi = size_t(std::upper_bound(time.begin(), time.end(), seconds) - time.begin());
            const size_t lo = hi - 1;
            const double span = time[hi] - time[lo];
            const float u = float((seconds - time[lo]) / span);
            const auto a = key(lo), b = key(hi);
            if (mode == Mode::Step) return a;
            if (mode == Mode::Cubic) {
                const float u2 = u*u, u3 = u2*u;
                return (2*u3-3*u2+1)*a + (u3-2*u2+u)*float(span)*value[lo*3+2]
                     + (-2*u3+3*u2)*b + (u3-u2)*float(span)*value[hi*3];
            }
            if (rotation) {
                const auto q = glm::slerp(glm::quat(a.w,a.x,a.y,a.z), glm::quat(b.w,b.x,b.y,b.z), u);
                return {q.x,q.y,q.z,q.w};
            }
            return a + (b-a)*u;
        }
    };
    struct Node {
        glm::vec3 p{0.F}, s{1.F};
        glm::quat q{1.F,0.F,0.F,0.F};
        QMap<QString, Track> tracks;
        glm::mat4 sample(double t) const {
            auto pos = p, scale = s;
            auto rot = q;
            for (auto it = tracks.cbegin(); it != tracks.cend(); ++it) {
                const auto v = it.value().sample(t);
                if (it.key() == "translation") pos = glm::vec3(v);
                else if (it.key() == "scale") scale = glm::vec3(v);
                else if (it.key() == "rotation") {
                    const auto candidate = glm::quat(v.w,v.x,v.y,v.z);
                    if (glm::dot(candidate,candidate) > 1.e-12F) rot = glm::normalize(candidate);
                }
            }
            return glm::translate(glm::mat4(1.F),pos) * glm::mat4_cast(rot) *
                   glm::scale(glm::mat4(1.F),scale);
        }
    };
    struct Clip { double duration = 0.; QMap<QString, Node> nodes; };
    QMap<QString, Clip> clips;
    bool load(const QString &path, const QJsonObject &mapping) {
        clips.clear();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return false;
        const auto raw = f.readAll();
        const auto u32 = [&](qsizetype pos) { return qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(raw.constData()+pos)); };
        if (raw.size() < 28 || raw.left(4) != "glTF" || u32(4) != 2 ||
            quint64(u32(8)) != quint64(raw.size()) || u32(16) != 0x4e4f534aU) return false;
        const qsizetype jsonLength = u32(12);
        if (jsonLength > raw.size()-28 || u32(24+jsonLength) != 0x004e4942U) return false;
        const qsizetype binStart = 28 + jsonLength, binLength = u32(20+jsonLength);
        if (binLength > raw.size()-binStart) return false;
        const auto doc = QJsonDocument::fromJson(raw.mid(20,jsonLength));
        if (!doc.isObject()) return false;
        const auto root = doc.object();
        const auto accessors = root["accessors"].toArray(), views = root["bufferViews"].toArray();
        const auto nodes = root["nodes"].toArray(), anims = root["animations"].toArray();
        const auto arrayObject = [](const QJsonArray &a, int index) { return index >= 0 && index < a.size() ? a.at(index).toObject() : QJsonObject{}; };
        const auto read = [&](int index, int components, std::vector<glm::vec4> &out) {
            const auto a = arrayObject(accessors,index);
            const auto view = arrayObject(views,a.value("bufferView").toInt(-1));
            const QString type = components == 1 ? "SCALAR" : components == 3 ? "VEC3" : "VEC4";
            if (a.value("componentType").toInt() != 5126 || a.value("type").toString() != type ||
                a.contains("sparse") || view.isEmpty() || view.value("buffer").toInt(-1) != 0) return false;
            const qint64 count = a.value("count").toInt(-1);
            const qint64 viewOffset = view.value("byteOffset").toInt(0), viewLength = view.value("byteLength").toInt(-1);
            const qint64 offset = a.value("byteOffset").toInt(0), stride = view.value("byteStride").toInt(4*components);
            if (count <= 0 || count > 1000000 || viewOffset < 0 || viewLength < 0 ||
                viewOffset+viewLength > binLength || offset < 0 || stride < 4*components ||
                offset+(count-1)*stride+4*components > viewLength) return false;
            out.resize(size_t(count),glm::vec4(0.F));
            for (qint64 i=0;i<count;++i) for(int c=0;c<components;++c) {
                const quint32 bits = u32(binStart+viewOffset+offset+i*stride+4*c);
                float value;
                std::memcpy(&value,&bits,sizeof(value));
                if (!std::isfinite(value)) return false;
                out[size_t(i)][c] = value;
            }
            return true;
        };
        const auto v3 = [](const QJsonValue &v, glm::vec3 fallback) {
            const auto a=v.toArray();
            return a.size()==3 ? glm::vec3(a[0].toDouble(),a[1].toDouble(),a[2].toDouble()) : fallback;
        };
        for (auto m=mapping.begin();m!=mapping.end();++m) {
            QJsonObject animation;
            for (const auto &a:anims) if(a.toObject()["name"].toString()==m.value().toString()) {animation=a.toObject();break;}
            if (animation.isEmpty()) return false;
            Clip clip;
            const auto samplers=animation["samplers"].toArray();
            for (const auto &item:animation["channels"].toArray()) {
                const auto channel=item.toObject(), target=channel["target"].toObject();
                const auto property=target["path"].toString();
                if (property=="weights") continue; // skeletal animation only
                if (property!="translation" && property!="rotation" && property!="scale") return false;
                const auto n=arrayObject(nodes,target.value("node").toInt(-1));
                const auto name=n.value("name").toString();
                if (name.isEmpty() || n.contains("matrix")) return false;
                auto &node=clip.nodes[name];
                if (node.tracks.contains(property)) return false;
                node.p=v3(n.value("translation"),glm::vec3(0.F));
                node.s=v3(n.value("scale"),glm::vec3(1.F));
                const auto q=n.value("rotation").toArray();
                if(q.size()==4) node.q=glm::normalize(glm::quat(q[3].toDouble(),q[0].toDouble(),q[1].toDouble(),q[2].toDouble()));
                Track track;
                track.rotation=property=="rotation";
                const auto sampler=arrayObject(samplers,channel.value("sampler").toInt(-1));
                const auto mode=sampler.value("interpolation").toString("LINEAR");
                if(mode=="STEP") track.mode=Mode::Step;
                else if(mode=="CUBICSPLINE") track.mode=Mode::Cubic;
                else if(mode!="LINEAR") return false;
                std::vector<glm::vec4> times;
                if(!read(sampler.value("input").toInt(-1),1,times) ||
                   !read(sampler.value("output").toInt(-1),track.rotation?4:3,track.value) ||
                   track.value.size()!=times.size()*(track.mode==Mode::Cubic?3:1)) return false;
                for(const auto &t:times) {
                    if(t.x<0 || (!track.time.empty() && t.x<=track.time.back())) return false;
                    track.time.push_back(t.x);
                }
                clip.duration=std::max(clip.duration,track.time.back());
                node.tracks.insert(property,std::move(track));
            }
            if(clip.nodes.isEmpty() || clip.duration<=0.) return false;
            clips.insert(m.key(),std::move(clip));
        }
        return clips.contains("idle");
    }
};
