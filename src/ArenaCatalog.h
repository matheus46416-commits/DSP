#pragma once
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QImage>
#include <algorithm>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QList>
#include <QRandomGenerator>
#include <QRect>
#include <QRegularExpression>
#include <QStringList>

namespace dsp {
struct ArenaAnimation {
    QStringList frames;
    QRect animationRect;
    int intervalMs=100;
    QString gif, sheet;
    int columns=0, rows=0, frameCount=0;
};
struct ArenaDefinition {
    QString id, name, boss, image;
    QList<ArenaAnimation> animations;
    ArenaAnimation background;
    QSize canvasSize;
};

// Decoded timeline shared by the renderer and regression tests.
struct ArenaTimeline {
    QList<QImage> frames;
    QList<qint64> ends;
    bool append(const QImage &frame,int delay) {
        if (frame.isNull() || delay<=0) return false;
        frames.append(frame);
        ends.append((ends.isEmpty()?0:ends.last())+delay);
        return true;
    }
    qsizetype indexAt(qint64 elapsed) const {
        if (ends.isEmpty()) return 0;
        const auto position=std::max(qint64(0),elapsed)%ends.last();
        return std::upper_bound(ends.cbegin(),ends.cend(),position)-ends.cbegin();
    }
};
inline ArenaTimeline decodeArenaAnimation(const ArenaAnimation &layer) {
    ArenaTimeline result;
    if (!layer.gif.isEmpty()) {
        QImageReader reader(layer.gif);
        if (reader.format()!="gif") return {};
        while (reader.canRead()) {
            const auto frame=reader.read();
            const int delay=reader.nextImageDelay();
            if (!result.append(frame,delay>0?delay:100)) return {};
        }
    } else if (!layer.sheet.isEmpty()) {
        const QImage sheet(layer.sheet);
        if (sheet.isNull() || layer.columns<=0 || layer.rows<=0 ||
            sheet.width()%layer.columns || sheet.height()%layer.rows ||
            layer.frameCount<=0 || qint64(layer.frameCount)>qint64(layer.columns)*layer.rows) return {};
        const int w=sheet.width()/layer.columns,h=sheet.height()/layer.rows;
        for (int i=0;i<layer.frameCount;++i)
            if (!result.append(sheet.copy((i%layer.columns)*w,(i/layer.columns)*h,w,h),layer.intervalMs)) return {};
    } else {
        for (const auto &path : layer.frames)
            if (!result.append(QImage(path),layer.intervalMs)) return {};
    }
    return result;
}

class ArenaCatalog {
    QMap<QString,ArenaDefinition> entries;
    QStringList remaining, previousPool;
    QString lastArena;
    static bool validId(const QString &id) {
        static const QRegularExpression pattern("^[A-Za-z0-9][A-Za-z0-9_-]{0,79}$");
        return pattern.match(id).hasMatch();
    }
    static bool integer(const QJsonValue &value,int low,int high) {
        return value.isDouble() && value.toDouble()>=low &&
               value.toDouble()<=high && value.toDouble()==value.toInt();
    }
    // Asset paths are relative to the installation root (parent of catalog/).
    // Canonicalize before checking containment, including symlink targets.
    static QString asset(const QString &root,const QJsonValue &value) {
        if (!value.isString()) return {};
        const QString relative=value.toString();
        if (relative.isEmpty() || QDir::isAbsolutePath(relative) ||
            relative.contains(':') || relative.contains('\\')) return {};
        const QString path=QFileInfo(QDir(root).filePath(relative)).canonicalFilePath();
        const QString prefix=QDir::cleanPath(root)+"/";
        if (path.isEmpty() || !path.startsWith(prefix,
#ifdef Q_OS_WIN
            Qt::CaseInsensitive
#else
            Qt::CaseSensitive
#endif
            ) || !QFileInfo(path).isFile()) return {};
        QImageReader reader(path);
        if (!reader.canRead()) return {};
        return path;
    }
    static bool parseSheet(const QString &root,const QJsonValue &value,ArenaAnimation &layer,QSize &size) {
        if (!value.isObject()) return false;
        const auto sheet=value.toObject();
        layer.sheet=asset(root,sheet.value("image"));
        if (layer.sheet.isEmpty() || !integer(sheet.value("columns"),1,32768) ||
            !integer(sheet.value("rows"),1,32768) || !integer(sheet.value("intervalMs"),16,60000)) return false;
        layer.columns=sheet.value("columns").toInt();
        layer.rows=sheet.value("rows").toInt();
        const qint64 count=qint64(layer.columns)*layer.rows;
        if (count>2147483647 || (sheet.contains("frameCount") &&
            !integer(sheet.value("frameCount"),1,int(count)))) return false;
        layer.frameCount=sheet.contains("frameCount")?sheet.value("frameCount").toInt():int(count);
        layer.intervalMs=sheet.value("intervalMs").toInt();
        QImageReader reader(layer.sheet);
        const auto dimensions=reader.size();
        if (!dimensions.isValid() || dimensions.width()%layer.columns ||
            dimensions.height()%layer.rows || dimensions.width()<layer.columns ||
            dimensions.height()<layer.rows) return false;
        size=QSize(dimensions.width()/layer.columns,dimensions.height()/layer.rows);
        return true;
    }
    static bool parse(const QFileInfo &file,const QString &root,ArenaDefinition &out) {
        QFile input(file.absoluteFilePath());
        if (file.isSymLink() || !input.open(QIODevice::ReadOnly))
            return false;
        QJsonParseError error;
        const auto doc=QJsonDocument::fromJson(input.readAll(),&error);
        if (error.error!=QJsonParseError::NoError || !doc.isObject()) return false;
        const auto j=doc.object();
        out.id=j.value("id").toString();
        out.name=j.value("name").toString().trimmed();
        if (!integer(j.value("version"),1,1) || !validId(out.id) ||
            out.id!=file.completeBaseName() || out.name.isEmpty() ||
            (!j.value("boss").isNull() && !j.value("boss").isString())) return false;
        // Explicit null means ordinary arena, never infer a boss from its filename.
        if (j.value("boss").isString()) {
            out.boss=j.value("boss").toString();
            if (!validId(out.boss)) return false;
        }
        if (j.contains("image")==j.contains("spriteSheet")) return false;
        if (j.contains("spriteSheet")) {
            if (!parseSheet(root,j.value("spriteSheet"),out.background,out.canvasSize)) return false;
            out.image=out.background.sheet;
        } else {
            out.image=asset(root,j.value("image"));
            if (out.image.isEmpty()) return false;
            QImageReader reader(out.image);
            out.canvasSize=reader.size();
            if (reader.format()=="gif") out.background.gif=out.image;
        }
        if (!out.canvasSize.isValid()) return false;
        out.background.animationRect=QRect(QPoint(0,0),out.canvasSize);
        // Legacy single animation and new ordered list are mutually exclusive.
        if (j.contains("animation") && j.contains("animations")) return false;
        QJsonArray animations;
        if (j.contains("animation")) {
            if (!j.value("animation").isObject()) return false;
            animations.append(j.value("animation"));
        } else if (j.contains("animations")) {
            if (!j.value("animations").isArray()) return false;
            animations=j.value("animations").toArray();
        }
        const QRect bounds(QPoint(0,0),out.canvasSize);
        for (const auto &value : animations) {
            if (!value.isObject()) return false;
            const auto animation=value.toObject();
            const auto rect=animation.value("rect").toArray();
            if (rect.size()!=4 ||
                !integer(rect[0],0,32768) || !integer(rect[1],0,32768) ||
                !integer(rect[2],1,32768) || !integer(rect[3],1,32768)) return false;
            const int sources=int(animation.contains("frames"))+int(animation.contains("gif"))+
                              int(animation.contains("spriteSheet"));
            if (sources!=1) return false;
            ArenaAnimation layer;
            layer.animationRect=QRect(rect[0].toInt(),rect[1].toInt(),rect[2].toInt(),rect[3].toInt());
            if (!bounds.contains(layer.animationRect)) return false;
            if (animation.contains("gif")) {
                layer.gif=asset(root,animation.value("gif"));
                if (layer.gif.isEmpty() || QImageReader(layer.gif).format()!="gif" ||
                    animation.contains("intervalMs")) return false;
            } else if (animation.contains("spriteSheet")) {
                QSize cellSize;
                if (animation.contains("intervalMs") ||
                    !parseSheet(root,animation.value("spriteSheet"),layer,cellSize)) return false;
            } else {
                const auto frames=animation.value("frames").toArray();
                if (!integer(animation.value("intervalMs"),16,60000) ||
                    frames.isEmpty() || frames.size()>512) return false;
                layer.intervalMs=animation.value("intervalMs").toInt();
                for (const auto &frame : frames) {
                    const QString path=asset(root,frame);
                    if (path.isEmpty()) return false;
                    layer.frames.append(path);
                }
            }
            out.animations.append(layer);
        }
        return true;
    }
public:
    // A missing or empty directory is authoritative: never restore built-ins.
    void load(const QString &catalogDirectory) {
        entries.clear();
        remaining.clear();
        previousPool.clear();
        lastArena.clear();
        const QDir directory(QDir(catalogDirectory).filePath("arenas"));
        const QString root=QFileInfo(QDir(catalogDirectory).filePath("..")).canonicalFilePath();
        if (!directory.exists() || root.isEmpty()) return;
        for (const auto &file : directory.entryInfoList({"*.json"},QDir::Files,QDir::Name)) {
            ArenaDefinition definition;
            if (!parse(file,root,definition) || entries.contains(definition.id)) {
                qWarning()<<"DSP arena: invalid definition ignored"<<file.absoluteFilePath();
                continue;
            }
            entries.insert(definition.id,definition);
        }
    }
    const ArenaDefinition *find(const QString &id) const {
        const auto it=entries.constFind(id);
        return it==entries.cend()?nullptr:&it.value();
    }
    QStringList ids() const { return entries.keys(); }
    QStringList bossIds(const QString &boss) const {
        QStringList ids;
        if (boss.isEmpty()) return ids;
        for (const auto &entry : entries)
            if (entry.boss==boss) ids.append(entry.id);
        return ids;
    }
    QStringList available(const QStringList &unlockedBosses={}) const {
        QStringList ids;
        for (const auto &entry : entries)
            if (entry.boss.isEmpty() || unlockedBosses.contains(entry.boss))
                ids.append(entry.id);
        return ids;
    }
    const ArenaDefinition *select(const QString &boss,const QStringList &unlockedBosses={}) {
        auto *random=QRandomGenerator::global();
        if (!boss.isEmpty()) {
            const auto ids=bossIds(boss);
            // Boss encounters without an assigned arena still run, without a background.
            return ids.isEmpty()?nullptr:find(ids.at(random->bounded(int(ids.size()))));
        }
        const auto pool=available(unlockedBosses);
        if (pool!=previousPool) {
            previousPool=pool;
            remaining.clear();
        }
        if (remaining.isEmpty()) remaining=pool;
        if (remaining.isEmpty()) return nullptr;
        int index=random->bounded(int(remaining.size()));
        if (remaining.size()>1 && remaining[index]==lastArena)
            index=(index+1+random->bounded(int(remaining.size())-1))%remaining.size();
        lastArena=remaining.takeAt(index);
        return find(lastArena);
    }
};
} // namespace dsp
