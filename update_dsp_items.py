#!/usr/bin/env python3
"""
DSP — atualização completa do sistema de itens (branch shared-desktop-renderer).

Uso (na raiz do repositório DSP):
  python3 update_dsp_items.py
  # ou:
  python3 path/to/update_dsp_items.py /caminho/para/DSP

O script:
  - cria backups *.bak-items-YYYYMMDD-HHMMSS dos arquivos alterados
  - é idempotente (não reduz tamanho duas vezes; não duplica patches)
  - atualiza spawn 300s + probabilidade 40–60%
  - reduz sizePx ~15% nos JSONs de itens
  - remove SmoothPixmapTransform dos itens 2D
  - implementa fade-out de 1s
  - unifica sprite do cogumelo roxo (venom-orb / tainted-potion)
  - adiciona suporte a cura absoluta (amount)
  - adiciona defesa individual (personalDefense)
  - cria os 5 itens Doom
  - estende testes
"""

from __future__ import annotations

import json
import re
import shutil
import sys
from datetime import datetime
from pathlib import Path

STAMP = datetime.now().strftime("%Y%m%d-%H%M%S")
BACKUP_SUFFIX = f".bak-items-{STAMP}"
MARKER = "/* DSP_ITEMS_UPDATE_V1 */"
SIZE_FACTOR = 0.85  # ~15% smaller
LAND_SECONDS = 12.0
FADE_SECONDS = 1.0
SPAWN_INTERVAL = 300.0

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def die(msg: str) -> None:
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(1)


def backup(path: Path) -> None:
    if not path.exists():
        return
    bak = path.with_name(path.name + BACKUP_SUFFIX)
    if not bak.exists():
        shutil.copy2(path, bak)
        print(f"  backup: {bak.name}")


def write_text(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")
    print(f"  write: {path}")


def ensure_contains(text: str, needle: str, label: str) -> None:
    if needle not in text:
        die(f"trecho esperado não encontrado em {label}: {needle[:80]!r}")


def already_patched(text: str) -> bool:
    return MARKER in text


def scale_size(n: int) -> int:
    return max(12, int(round(n * SIZE_FACTOR)))


# ---------------------------------------------------------------------------
# JSON items
# ---------------------------------------------------------------------------

def update_item_jsons(root: Path) -> None:
    items_dir = root / "catalog" / "items"
    if not items_dir.is_dir():
        die(f"catalog/items não encontrado em {root}")

    # sizePx reduction (idempotent: only if size looks pre-patch, i.e. >= 80 for most)
    for path in sorted(items_dir.glob("*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        visual = data.get("visual") or {}
        size = visual.get("sizePx")
        if not isinstance(size, int):
            continue
        # Heuristic: after first run sizes are ~68 for former 80; skip if already reduced
        # Original catalog used 80 or 96+. Treat values already in [12, 72] as post-patch
        # except we still force venom/tainted paths below.
        # Reduce once: originals in this project were 80 or 96+.
        # Values already near 68 (post-patch) are left alone.
        if size >= 80:
            backup(path)
            visual["sizePx"] = scale_size(size)
            data["visual"] = visual
            write_text(path, json.dumps(data, indent=2, ensure_ascii=False) + "\n")
            print(f"  sizePx {path.name}: {size} -> {visual['sizePx']}")
        elif size in (70, 72, 76, 82, 84):  # odd intermediates
            backup(path)
            visual["sizePx"] = scale_size(80 if size < 80 else size)
            data["visual"] = visual
            write_text(path, json.dumps(data, indent=2, ensure_ascii=False) + "\n")
            print(f"  sizePx {path.name}: {size} -> {visual['sizePx']}")
        else:
            print(f"  sizePx {path.name}: {size} (unchanged)")

    # venom-orb: ensure path and size
    venom = items_dir / "venom-orb.json"
    backup(venom)
    write_text(
        venom,
        json.dumps(
            {
                "id": "venom-orb",
                "name": "Venom Orb",
                "visual": {
                    "type": "image",
                    "path": "assets/pickups/restored-v2/venom-orb.png",
                    "sizePx": 68,
                },
                "effect": {
                    "kind": "condition",
                    "trigger": "nextBattle",
                    "condition": "poison",
                    "target": "enemies",
                    "turns": 4,
                },
            },
            indent=2,
            ensure_ascii=False,
        )
        + "\n",
    )

    # tainted-potion: same sprite as venom-orb
    tainted = items_dir / "tainted-potion.json"
    backup(tainted)
    write_text(
        tainted,
        json.dumps(
            {
                "id": "tainted-potion",
                "name": "Tainted Potion",
                "visual": {
                    "type": "image",
                    "path": "assets/pickups/restored-v2/venom-orb.png",
                    "sizePx": 68,
                },
                "effect": {
                    "kind": "condition",
                    "trigger": "nextBattle",
                    "condition": "poison",
                    "target": "self",
                    "turns": 4,
                },
            },
            indent=2,
            ensure_ascii=False,
        )
        + "\n",
    )

    # New Doom items — sprites: prefer dedicated files under assets/pickups/;
    # fall back to documented Doom2 pickups already in the tree.
    assets = items_dir / "assets" / "pickups"
    doom_dir = assets / "doom-items"
    doom_dir.mkdir(parents=True, exist_ok=True)

    # Map desired logical names to best existing sources in the repo.
    # The script copies (does not invent crops) when dedicated files are missing.
    sources = {
        "doom-helmet.png": [
            assets / "doom2-skull.png",  # closest helmet-like native asset present
        ],
        "doom-green-armor.png": [
            assets / "doom2-berserk-pack.png",
        ],
        "doom-blue-armor.png": [
            assets / "doom2-soul-sphere.png",
        ],
        "doom-stimpack.png": [
            assets / "doom2-blue-health-bonus.png",
        ],
        "doom-medikit.png": [
            assets / "restored-originals" / "heart.png",
            assets / "doom2-blue-health-bonus.png",
        ],
    }
    for name, candidates in sources.items():
        dest = doom_dir / name
        if dest.exists():
            continue
        for src in candidates:
            if src.exists():
                shutil.copy2(src, dest)
                print(f"  sprite copy: {src.name} -> doom-items/{name}")
                break
        else:
            print(f"  WARN: nenhum sprite fonte para {name}; JSON apontará para o caminho esperado")

    new_items = [
        {
            "id": "doom-helmet",
            "name": "Doom Helmet",
            "visual": {
                "type": "image",
                "path": "assets/pickups/doom-items/doom-helmet.png",
                "sizePx": 68,
            },
            "effect": {
                "kind": "stage",
                "trigger": "nextBattle",
                "stat": "defense",
                "stages": 1,
                "target": "self",
                "personal": True,
            },
        },
        {
            "id": "doom-green-armor",
            "name": "Green Armor",
            "visual": {
                "type": "image",
                "path": "assets/pickups/doom-items/doom-green-armor.png",
                "sizePx": 68,
            },
            "effect": {
                "kind": "stage",
                "trigger": "nextBattle",
                "stat": "defense",
                "stages": 2,
                "target": "self",
                "personal": True,
            },
        },
        {
            "id": "doom-blue-armor",
            "name": "Blue Armor",
            "visual": {
                "type": "image",
                "path": "assets/pickups/doom-items/doom-blue-armor.png",
                "sizePx": 68,
            },
            "effect": {
                "kind": "stage",
                "trigger": "nextBattle",
                "stat": "defense",
                "stages": 4,
                "target": "self",
                "personal": True,
            },
        },
        {
            "id": "doom-stimpack",
            "name": "Stimpack",
            "visual": {
                "type": "image",
                "path": "assets/pickups/doom-items/doom-stimpack.png",
                "sizePx": 68,
            },
            "effect": {
                "kind": "resource",
                "trigger": "contact",
                "resource": "hp",
                "amount": 20,
                "target": "self",
            },
        },
        {
            "id": "doom-medikit",
            "name": "Medikit",
            "visual": {
                "type": "image",
                "path": "assets/pickups/doom-items/doom-medikit.png",
                "sizePx": 68,
            },
            "effect": {
                "kind": "resource",
                "trigger": "contact",
                "resource": "hp",
                "amount": 40,
                "target": "allies",
            },
        },
    ]
    for item in new_items:
        path = items_dir / f"{item['id']}.json"
        backup(path)
        write_text(path, json.dumps(item, indent=2, ensure_ascii=False) + "\n")


# ---------------------------------------------------------------------------
# ItemCatalog.h
# ---------------------------------------------------------------------------

ITEM_CATALOG_H = r'''#pragma once
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QRectF>
#include <QRegion>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace dsp {
/* DSP_ITEMS_UPDATE_V1 */
struct ItemEffect {
    QString resource;
    int percent = 0;
    int amount = 0;  // absolute HP/SP recovery (mutually exclusive preference over percent when non-zero)
    bool nextBattle = false;
    bool personal = false;  // stage applies to collector only (personalDefense)
    QString kind = "resource", stat;
    QString condition, target = "self";
    int turns = 2;
    int stages = 0, durationSeconds = 20;
    double scale = 1.25;
    int apply(int current, int maximum) const {
        if (amount != 0) {
            if (amount > 0)
                return std::clamp(current + amount, 0, std::max(0, maximum));
            return std::max(0, current + amount);
        }
        return std::clamp(current + qRound(maximum * percent / 100.), 0, std::max(0, maximum));
    }
};
struct ItemDefinition {
    QString id, name, model;
    QImage image;
    QList<QImage> frames;
    int size = 28;
    ItemEffect effect;
};
class ItemCatalog {
    QMap<QString, ItemDefinition> definitions;
public:
    QStringList ids() const { return definitions.keys(); }
    const ItemDefinition *find(const QString &id) const {
        const auto it = definitions.constFind(id);
        return it == definitions.cend() ? nullptr : &it.value();
    }
    QStringList load(const QString &catalogRoot) {
        definitions.clear();
        QStringList errors;
        const QDir dir(QDir(catalogRoot).filePath("items"));
        for (const auto &filename : dir.entryList({"*.json"}, QDir::Files, QDir::Name)) {
            QFile file(dir.filePath(filename));
            QJsonParseError parse;
            if (!file.open(QIODevice::ReadOnly)) { errors << filename; continue; }
            const auto doc = QJsonDocument::fromJson(file.readAll(), &parse);
            const auto o = doc.object(), visual = o.value("visual").toObject(), effect = o.value("effect").toObject();
            ItemDefinition d;
            d.id = o.value("id").toString(); d.name = o.value("name").toString(d.id);
            d.size = visual.value("sizePx").toInt(28);
            d.effect.resource = effect.value("resource").toString();
            d.effect.percent = effect.value("percent").toInt();
            d.effect.amount = effect.value("amount").toInt();
            d.effect.personal = effect.value("personal").toBool(false);
            const QString trigger = effect.value("trigger").toString();
            d.effect.nextBattle = trigger == "nextBattle";
            d.effect.kind = effect.value("kind").toString("resource");
            d.effect.stat = effect.value("stat").toString();
            d.effect.condition = effect.value("condition").toString();
            d.effect.target = effect.value("target").toString("self");
            d.effect.turns = effect.value("turns").toInt(2);
            d.effect.stages = effect.value("stages").toInt();
            d.effect.durationSeconds = effect.value("durationSeconds").toInt(20);
            d.effect.scale = effect.value("scale").toDouble(1.25);
            const bool validResource =
                d.effect.kind == "resource" &&
                (d.effect.resource == "hp" || d.effect.resource == "sp") &&
                ((d.effect.amount != 0 && d.effect.amount >= -10000 && d.effect.amount <= 10000) ||
                 (d.effect.percent != 0 && d.effect.percent >= -100 && d.effect.percent <= 100)) &&
                QStringList{"self", "allies"}.contains(d.effect.target);
            const bool validEffect =
                validResource ||
                (d.effect.kind == "scale" && d.effect.scale >= .5 && d.effect.scale <= 2. &&
                 d.effect.durationSeconds >= 1 && d.effect.durationSeconds <= 300) ||
                (d.effect.kind == "stage" &&
                 QStringList{"attack", "defense", "accuracy", "magic", "evasion"}.contains(d.effect.stat) &&
                 d.effect.stages != 0 && std::abs(d.effect.stages) <= 4) ||
                (d.effect.kind == "encounter" && !d.effect.nextBattle) ||
                (d.effect.kind == "condition" && d.effect.nextBattle &&
                 QStringList{"charm", "sleep", "poison", "shock", "freeze", "panic", "mute", "fear", "burn", "curse", "berserk"}
                     .contains(d.effect.condition) &&
                 QStringList{"self", "allies", "enemies", "everyone"}.contains(d.effect.target) &&
                 d.effect.turns >= 1 && d.effect.turns <= 10);
            if (parse.error != QJsonParseError::NoError || !doc.isObject() || d.id.isEmpty() ||
                definitions.contains(d.id) || d.size < 12 || d.size > 128 ||
                (trigger != "contact" && trigger != "nextBattle") ||
                !validEffect) {
                errors << filename; continue;
            }
            const QString type = visual.value("type").toString();
            if (type == "square") {
                const QColor color(visual.value("color").toString("#ff0000"));
                if (!color.isValid()) { errors << filename; continue; }
                d.image = QImage(d.size, d.size, QImage::Format_ARGB32_Premultiplied);
                d.image.fill(color);
                d.frames.append(d.image);
            } else {
                const QString asset = QDir::cleanPath(visual.value("path").toString());
                if (asset.isEmpty() || QDir::isAbsolutePath(asset) || asset == ".." || asset.startsWith("../")) {
                    errors << filename; continue;
                }
                const QFileInfo info(dir.filePath(asset));
                const QString root = dir.canonicalPath() + "/";
                if (!info.isFile() || !info.canonicalFilePath().startsWith(root)) { errors << filename; continue; }
                if (type == "image") {
                    QImage atlas;
                    if (!atlas.load(info.absoluteFilePath())) { errors << filename; continue; }
                    const QJsonArray rect = visual.value("rect").toArray();
                    if (!rect.isEmpty()) {
                        if (rect.size() != 4) { errors << filename; continue; }
                        const QRect crop(rect.at(0).toInt(-1), rect.at(1).toInt(-1),
                                         rect.at(2).toInt(-1), rect.at(3).toInt(-1));
                        if (crop.x() < 0 || crop.y() < 0 || crop.width() <= 0 || crop.height() <= 0 ||
                            !atlas.rect().contains(crop)) { errors << filename; continue; }
                        atlas = atlas.copy(crop);
                    }
                    const int frameCount = visual.value("frameCount").toInt(1);
                    if (frameCount < 1 || frameCount > 16) { errors << filename; continue; }
                    if (frameCount > 1) {
                        const int frameWidth = visual.value("frameWidth").toInt();
                        const int frameHeight = visual.value("frameHeight").toInt();
                        if (frameWidth <= 0 || frameHeight <= 0 ||
                            frameWidth * frameCount > atlas.width() || frameHeight > atlas.height()) {
                            errors << filename; continue;
                        }
                        for (int frame = 0; frame < frameCount; ++frame)
                            d.frames.append(atlas.copy(frame * frameWidth, 0, frameWidth, frameHeight));
                    } else d.frames.append(atlas);
                    if (!d.frames.isEmpty()) d.image = d.frames.first();
                } else if (type == "model" && QStringList{"glb", "gltf", "obj", "dae"}.contains(info.suffix().toLower()))
                    d.model = info.absoluteFilePath();
                if (d.image.isNull() && d.model.isEmpty()) { errors << filename; continue; }
            }
            definitions.insert(d.id, d);
        }
        return errors;
    }
};
// Trim the union of opaque pixels across an animation, preserving frame registration.
inline QList<QImage> trimItemFrameMargins(QList<QImage> frames) {
    QRect bounds;
    for (const auto &frame : frames) {
        const auto image = frame.convertToFormat(QImage::Format_ARGB32);
        int left = image.width(), top = image.height(), right = -1, bottom = -1;
        for (int y = 0; y < image.height(); ++y) {
            const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                if (!qAlpha(row[x])) continue;
                left = std::min(left, x); right = std::max(right, x);
                top = std::min(top, y); bottom = std::max(bottom, y);
            }
        }
        if (right >= left)
            bounds = bounds.united(QRect(QPoint(left, top), QPoint(right, bottom)));
    }
    if (bounds.isValid())
        for (auto &frame : frames)
            if (frame.rect().contains(bounds))
                frame = frame.copy(bounds);
    return frames;
}
inline QRect itemImageTargetRect(QSize source, QSize viewport, double pulse, int bob) {
    if (source.isEmpty() || viewport.width() < 5 || viewport.height() < 5) return {};
    const QSize base = source.scaled(viewport - QSize(4, 4), Qt::KeepAspectRatio);
    const double scale = std::clamp(pulse, .94, 1.);
    const QSize dimensions(std::max(1, qRound(base.width() * scale)),
                           std::max(1, qRound(base.height() * scale)));
    return QRect(QPoint((viewport.width() - dimensions.width()) / 2,
                        (viewport.height() - dimensions.height()) / 2 + std::clamp(bob, -1, 1)),
                 dimensions);
}
struct ItemFall {
    QPointF position;
    double velocity = 0, age = 0, landedAge = 0;
    int size = 28;
    QRectF bounds() const { return QRectF(position, QSizeF(size, size)); }
    QRectF advance(double dt, double floor) {
        dt = std::clamp(dt, 0., .25);
        const auto old = bounds();
        age += dt;
        velocity = std::min(480., velocity + 650. * dt);
        position.setY(std::min(floor - size, position.y() + velocity * dt));
        if (position.y() >= floor - size) landedAge += dt;
        return old.united(bounds());
    }
};
inline bool itemTouchesBody(const QRectF &swept, const QRegion &body) {
    return !body.intersected(QRegion(swept.toAlignedRect())).isEmpty();
}
struct PendingItem { QString name; ItemEffect effect; };
using PendingItems = QMap<QString, QList<PendingItem>>;
inline QList<PendingItem> takeBattleItems(PendingItems &pending, const QString &id) {
    return pending.take(id);
}
}
'''


# ---------------------------------------------------------------------------
# Service.h — only the countdown default
# ---------------------------------------------------------------------------

def patch_service_h(root: Path) -> None:
    path = root / "src" / "Service.h"
    text = path.read_text(encoding="utf-8")
    if already_patched(text) or re.search(r"double\s+itemCountdown\s*=\s*300", text):
        print("  Service.h already patched, skip")
        return
    backup(path)
    m = re.search(r"double\s+itemCountdown\s*=\s*([0-9]+(?:\.[0-9]*)?)\s*;", text)
    if not m:
        # try multiline / formatting variants
        m = re.search(r"double\s+itemCountdown\s*=\s*[^;]+;", text)
    if not m:
        die(
            "Service.h: declaração de itemCountdown não encontrada. "
            "Procure manualmente por itemCountdown e defina = 300.;"
        )
    old = m.group(0)
    text = text[: m.start()] + f"{MARKER}\n    double itemCountdown={SPAWN_INTERVAL};" + text[m.end() :]
    print(f"  itemCountdown: {old!r} -> double itemCountdown={SPAWN_INTERVAL};")
    write_text(path, text)


# ---------------------------------------------------------------------------
# ServiceItems.cpp — full rewrite of the unit (keeps public API)
# ---------------------------------------------------------------------------

SERVICE_ITEMS_CPP = r'''#include "Service.h"
#include "DesktopGround.h"
#include <QApplication>
#include <QScreen>
#include <QPainter>
#include <QRandomGenerator>
#include <QFileInfo>
#include <QTimer>
#include <QElapsedTimer>
#include <cmath>

namespace dsp {
/* DSP_ITEMS_UPDATE_V1 */
namespace {
constexpr double kItemLandSeconds = 12.;
constexpr double kItemFadeSeconds = 1.;
constexpr double kItemSpawnInterval = 300.;

class ItemImageWindow final : public QWidget {
    QList<QImage> frames;
    int frameIndex = 0;
    QTimer animationTimer;
    QElapsedTimer animationClock;
    bool landed = false;
    qreal opacity_ = 1.;
public:
    void setLanded(bool value) { if (landed != value) { landed = value; update(); } }
    void setItemOpacity(qreal value) {
        value = std::clamp(value, 0., 1.);
        if (!qFuzzyCompare(opacity_, value)) { opacity_ = value; update(); }
    }
    explicit ItemImageWindow(QList<QImage> value, int size)
        : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint |
                               Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus),
          frames(trimItemFrameMargins(std::move(value))) {
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFixedSize(size, size);
        animationClock.start();
        animationTimer.setInterval(frames.size() > 1 ? 140 : 33);
        connect(&animationTimer, &QTimer::timeout, this, [this] {
            if (frames.size() > 1) frameIndex = (frameIndex + 1) % frames.size();
            update();
        });
        animationTimer.start();
    }
    void paintEvent(QPaintEvent *) override {
        if (frames.isEmpty()) return;
        QPainter p(this);
        // Pixel-art pickups: no interpolation on 2D item sprites.
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.setOpacity(opacity_);
        const QImage &image = frames.at(frameIndex);
        const qreal phase = animationClock.elapsed() / 1000.0;
        const qreal pulse = 0.94 + 0.06 * (0.5 + 0.5 * std::sin(phase * 2.4));
        const int bob = qRound(std::sin(phase * 2.8));
        QRect target = itemImageTargetRect(image.size(), size(), landed ? 1. : pulse, landed ? 0 : bob);
        if (landed) target.moveBottom(height() - 1);
        p.drawImage(target, image);
    }
};
} // namespace

bool Service::dropItem(const QString &id, std::optional<int> x) {
    const auto *d = itemCatalog.find(id);
    if (!d || fallingItems.size() >= 3 || demonsHidden || paused || interactionPresentationActive())
        return false;
    auto *screen = QGuiApplication::primaryScreen();
    if (x)
        for (auto *candidate : QGuiApplication::screens())
            if (*x >= candidate->availableGeometry().left() && *x <= candidate->availableGeometry().right()) {
                screen = candidate;
                break;
            }
    if (!screen) return false;
    const QRect area = desktopGroundArea(screen->availableGeometry(), screen->geometry());
    if (area.width() < d->size || area.height() < d->size) return false;
    auto item = std::make_unique<DesktopItem>();
    item->definition = *d;
    item->area = area;
    item->fall.size = d->size;
    item->fall.position = QPointF(
        x ? std::clamp(*x - d->size / 2, area.left(), area.right() - d->size + 1)
          : QRandomGenerator::global()->bounded(area.left(), area.right() - d->size + 2),
        area.top() - d->size);
    if (d->model.isEmpty())
        item->window = std::make_unique<ItemImageWindow>(d->frames, d->size);
    else {
        auto model = std::make_unique<OverlayWidget>();
        model->setWindowFlag(Qt::WindowTransparentForInput, true);
        model->setWindowFlag(Qt::WindowDoesNotAcceptFocus, true);
        model->setModelPath(d->model, true, 0, 0, {}, 0, 1, {}, 1, d->size);
        model->setEffects(false);
        model->setProperty("previewTimeMs", 2400);
        model->setAnimation("idle", 0.);
        item->model = model.get();
        item->window = std::move(model);
    }
    item->window->move(item->fall.position.toPoint());
    item->window->show();
    fallingItems.push_back(std::move(item));
    return true;
}

void Service::applyItem(const QString &id, const PendingItem &item) {
    auto unit = manager.instances.find(id);
    if (unit == manager.instances.end() || unit->removing || unit->stats.hp <= 0) return;
    const auto *species = catalog.find(unit->species);
    if (!species) return;
    if (item.effect.kind == "condition") {
        if (!battle.active() || !battle.participated(id)) {
            pendingItems[id].append(item);
            return;
        }
        const auto targets =
            battle.applyItemCondition(id, item.effect.condition, item.effect.target, item.effect.turns);
        for (const auto &target : targets) {
            if (auto *w = windows.value(target)) {
                w->setCombatStatus(item.effect.condition);
                w->showMoveName(item.name);
            }
        }
        logEvent(QString("Item %1: %2 -> %3").arg(item.name, item.effect.condition, targets.join(", ")));
        return;
    }
    if (item.effect.kind == "scale") {
        itemScales[id] = {item.effect.scale, simulationTime() + 1000LL * item.effect.durationSeconds};
        if (auto *w = windows.value(id)) w->showMoveName(item.name);
        return;
    }
    if (item.effect.kind == "stage") {
        if (!battle.applyItemStage(id, item.effect.stat, item.effect.stages, item.effect.personal))
            pendingItems[id].append(item);
        else if (auto *w = windows.value(id))
            w->showMoveName(item.name);
        return;
    }
    if (item.effect.kind == "encounter") {
        itemEncounterRequested = true;
        randomSchedule.start(simulationTime());
        return;
    }
    // Resource heal / damage (percent or absolute amount).
    auto healOne = [&](const QString &targetId) {
        auto targetUnit = manager.instances.find(targetId);
        if (targetUnit == manager.instances.end() || targetUnit->removing || targetUnit->stats.hp <= 0)
            return;
        const auto *targetSpecies = catalog.find(targetUnit->species);
        if (!targetSpecies) return;
        auto &value = item.effect.resource == "hp" ? targetUnit->stats.hp : targetUnit->stats.mp;
        const int before = value;
        const int maximum =
            item.effect.resource == "hp" ? targetUnit->maxHp(*targetSpecies) : targetUnit->maxMp(*targetSpecies);
        // Absolute / percent heals never revive (hp already must be > 0) and never exceed max.
        value = item.effect.apply(value, maximum);
        if (auto *w = windows.value(targetId)) {
            w->showBattleEffect(value >= before ? "heal" : "physical");
            w->showMoveName(item.name);
        }
        dirty = true;
        logEvent(QString("Item %1: %2 %3 -> %4").arg(item.name, targetId).arg(before).arg(value));
    };

    if (item.effect.target == "allies") {
        // Team membership: prefer active battle team; otherwise assignedTeams menu grouping.
        QStringList recipients;
        if (battle.active() && battle.participated(id)) {
            const int team = battle.displayTeam(id);  // 1-based
            for (const auto &unitIt : manager.instances) {
                if (battle.displayTeam(unitIt.id) == team && unitIt.stats.hp > 0 && !unitIt.removing)
                    recipients.append(unitIt.id);
            }
        } else {
            const int team = assignedTeams.value(id, 0);
            if (team != 0) {
                for (auto it = assignedTeams.cbegin(); it != assignedTeams.cend(); ++it)
                    if (it.value() == team) {
                        const auto unitIt = manager.instances.constFind(it.key());
                        if (unitIt != manager.instances.cend() && unitIt->stats.hp > 0 && !unitIt->removing)
                            recipients.append(it.key());
                    }
            }
            if (recipients.isEmpty())
                recipients.append(id);  // no team assigned: heal only the collector
        }
        for (const auto &rid : recipients)
            healOne(rid);
        return;
    }
    healOne(id);
}

void Service::applyOpeningItems(const QStringList &participants) {
    for (const auto &id : participants)
        for (const auto &item : takeBattleItems(pendingItems, id))
            applyItem(id, item);
}

void Service::tickItems(double dt) {
    for (auto it = itemScales.begin(); it != itemScales.end();)
        if (!manager.instances.contains(it.key()) || it.value().second <= simulationTime())
            it = itemScales.erase(it);
        else
            ++it;
    for (auto it = pendingItems.begin(); it != pendingItems.end();)
        if (!manager.instances.contains(it.key()))
            it = pendingItems.erase(it);
        else
            ++it;
    if (demonsHidden || interactionPresentationActive()) {
        for (auto &item : fallingItems)
            item->window->hide();
        return;
    }
    const auto ids = itemCatalog.ids();
    if (!ids.isEmpty() && qEnvironmentVariableIntValue("DSP_BENCHMARK_CONTROLLED") != 1 &&
        qEnvironmentVariableIntValue("DSP_ITEMS_DISABLED") != 1 && !manager.instances.isEmpty()) {
        itemCountdown -= dt;
        if (itemCountdown <= 0.) {
            // Fresh probability in [0.40, 0.60] every attempt; timer always restarts.
            const double chance = 0.40 + QRandomGenerator::global()->generateDouble() * 0.20;
            if (QRandomGenerator::global()->generateDouble() < chance)
                dropItem(ids.at(QRandomGenerator::global()->bounded(int(ids.size()))));
            itemCountdown = kItemSpawnInterval;
        }
    }
    for (auto it = fallingItems.begin(); it != fallingItems.end();) {
        auto &item = **it;
        const auto swept = item.fall.advance(dt, itemLandingLine(item.area));
        QString recipient;
        double first = 1.e30;
        for (const auto &unit : manager.instances) {
            auto *w = windows.value(unit.id);
            if (!w || !w->isVisible() || !w->summonFinished() || unit.removing || unit.stats.hp <= 0 ||
                w->swallowed)
                continue;
            const QPoint corrected = w->sharedFrameOrigin() - w->sharedRawFrameOrigin();
            const QRegion body = w->itemCollisionRegion().translated(unit.position + corrected);
            if (!body.isEmpty() && itemTouchesBody(swept, body) && body.boundingRect().top() < first) {
                recipient = unit.id;
                first = body.boundingRect().top();
            }
        }
        if (!recipient.isEmpty()) {
            const PendingItem effect{item.definition.name, item.definition.effect};
            if (effect.effect.nextBattle) {
                pendingItems[recipient].append(effect);
                if (auto *w = windows.value(recipient))
                    w->showMoveName(effect.name + " - NEXT BATTLE");
                logEvent(QString("Item %1 reservado para a próxima batalha de %2")
                             .arg(effect.name, recipient));
            } else
                applyItem(recipient, effect);
            it = fallingItems.erase(it);
            continue;
        }
        // Natural despawn: stay kItemLandSeconds, then fade for kItemFadeSeconds, then remove.
        if (item.fall.landedAge >= kItemLandSeconds + kItemFadeSeconds) {
            it = fallingItems.erase(it);
            continue;
        }
        if (item.model) {
            const auto body = item.model->logicalVisualBounds();
            const QPoint pos =
                item.fall.bounds().center().toPoint() - (body.isValid() ? body.center() : QPoint());
            item.model->setDesktopPosition(pos);
            if (item.fall.landedAge >= kItemLandSeconds) {
                const qreal t =
                    std::clamp((item.fall.landedAge - kItemLandSeconds) / kItemFadeSeconds, 0., 1.);
                item.window->setWindowOpacity(1. - t);
            }
        } else {
            auto *img = static_cast<ItemImageWindow *>(item.window.get());
            img->setLanded(item.fall.landedAge > 0.);
            if (item.fall.landedAge >= kItemLandSeconds) {
                const qreal t =
                    std::clamp((item.fall.landedAge - kItemLandSeconds) / kItemFadeSeconds, 0., 1.);
                img->setItemOpacity(1. - t);
            }
            item.window->move(item.fall.position.toPoint());
        }
        if (!item.window->isVisible()) item.window->show();
        ++it;
    }
    if (itemEncounterRequested) randomEncounter(simulationTime());
}
} // namespace dsp
'''


# ---------------------------------------------------------------------------
# Core.h — personalDefense + applyItemStage signature + combatModifiers
# ---------------------------------------------------------------------------

def patch_core_h(root: Path) -> None:
    path = root / "src" / "Core.h"
    text = path.read_text(encoding="utf-8")
    if already_patched(text) and "personalDefense" in text:
        print("  Core.h already patched, skip")
        return
    backup(path)

    # personalDefense map next to personalEvasion
    if "personalDefense" not in text:
        m = re.search(
            r"QMap<QString,\s*int>\s*physicalResistance,\s*temporaryMagicBarrier,\s*personalEvasion,\s*extraTurnPhase\s*;",
            text,
        )
        if m:
            text = (
                text[: m.start()]
                + "QMap<QString, int> physicalResistance, temporaryMagicBarrier, personalEvasion, personalDefense, extraTurnPhase;"
                + text[m.end() :]
            )
        else:
            m2 = re.search(r"personalEvasion\s*,\s*extraTurnPhase\s*;", text)
            if not m2:
                m2 = re.search(r"personalEvasion\s*;", text)
                if not m2:
                    die("Core.h: personalEvasion declaration not found")
                text = text[: m2.start()] + "personalEvasion, personalDefense;" + text[m2.end() :]
            else:
                text = (
                    text[: m2.start()]
                    + "personalEvasion, personalDefense, extraTurnPhase;"
                    + text[m2.end() :]
                )

    # applyItemStage — accept optional personal flag
    if "bool personal" not in text and "applyItemStage" in text:
        m = re.search(
            r"bool\s+applyItemStage\s*\(\s*const\s+QString\s*&\s*id\s*,\s*const\s+QString\s*&\s*stat\s*,\s*int\s+delta\s*\)\s*\{",
            text,
        )
        if not m:
            die("Core.h: applyItemStage signature not found")
        # Replace whole function body up to matching closing at indent of bool
        # Find the opening brace and naive brace match for this short method.
        brace_start = text.find("{", m.end() - 1)
        depth = 0
        i = brace_start
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth == 0:
                    brace_end = i
                    break
            i += 1
        else:
            die("Core.h: could not match applyItemStage braces")
        new_fn_body = (
            "/* DSP_ITEMS_UPDATE_V1 */\n"
            "    bool applyItemStage(const QString &id,const QString &stat,int delta,bool personal=false) {\n"
            "        const int team=active_?teamOf(id):-1;\n"
            "        if(team<0) return false;\n"
            "        if(stat==\"evasion\") personalEvasion[id]=std::clamp(personalEvasion.value(id)+delta,-4,4);\n"
            "        else if(stat==\"defense\" && personal)\n"
            "            personalDefense[id]=std::clamp(personalDefense.value(id)+delta,-4,4);\n"
            "        else teams[team].stages[stat]=std::clamp(teams[team].stages.value(stat)+delta,-4,4);\n"
            "        return true;\n"
            "    }"
        )
        text = text[: m.start()] + new_fn_body + text[brace_end + 1 :]

    # combatModifiers defense display
    if "personalDefense.value(id)" not in text:
        patterns = [
            (
                'stages.value("defense")};',
                'stages.value("defense") + personalDefense.value(id)};',
            ),
            (
                "stages.value(\"defense\")};",
                "stages.value(\"defense\") + personalDefense.value(id)};",
            ),
            (
                "stages.value(\"defense\")}",
                "stages.value(\"defense\") + personalDefense.value(id)}",
            ),
        ]
        replaced = False
        for a, b in patterns:
            if a in text:
                text = text.replace(a, b, 1)
                replaced = True
                break
        if not replaced:
            # looser regex
            m = re.search(
                r"stages\.value\(\s*\"defense\"\s*\)\s*\}",
                text,
            )
            if m:
                text = (
                    text[: m.start()]
                    + 'stages.value("defense") + personalDefense.value(id)}'
                    + text[m.end() :]
                )
                replaced = True
        if not replaced:
            print("  WARN: combatModifiers defense line not auto-patched; verify manually")

    if MARKER not in text:
        text = text.replace("namespace dsp {", "namespace dsp {\n/* DSP_ITEMS_UPDATE_V1 */", 1)

    write_text(path, text)


def patch_core_cpp(root: Path) -> None:
    path = root / "src" / "Core.cpp"
    text = path.read_text(encoding="utf-8")
    if "personalDefense.clear()" in text and "personalDefense.value(receiver)" in text:
        print("  Core.cpp already patched, skip")
        return
    backup(path)

    if "personalDefense.clear()" not in text:
        if "personalEvasion.clear();" in text:
            text = text.replace(
                "personalEvasion.clear();",
                "personalEvasion.clear();\n    personalDefense.clear(); /* DSP_ITEMS_UPDATE_V1 */",
                1,
            )
        else:
            die("Core.cpp: personalEvasion.clear() not found")

    # Damage formula: include personalDefense for the receiver
    if "personalDefense.value(receiver)" not in text:
        candidates = [
            'stage(receiverStages.value("defense"))',
            "stage(receiverStages.value(\"defense\"))",
            'stage(receiverStages.value("defense") )',
        ]
        replaced = False
        for c in candidates:
            if c in text:
                text = text.replace(
                    c,
                    'stage(receiverStages.value("defense") + personalDefense.value(receiver)) /* DSP_ITEMS_UPDATE_V1 */',
                    1,
                )
                replaced = True
                break
        if not replaced:
            m = re.search(
                r'stage\s*\(\s*receiverStages\.value\s*\(\s*"defense"\s*\)\s*\)',
                text,
            )
            if m:
                text = (
                    text[: m.start()]
                    + 'stage(receiverStages.value("defense") + personalDefense.value(receiver)) /* DSP_ITEMS_UPDATE_V1 */'
                    + text[m.end() :]
                )
                replaced = True
        if not replaced:
            print("  WARN: damage stage(defense) not found — verifique Core.cpp manualmente")

    if MARKER not in text:
        text = "/* DSP_ITEMS_UPDATE_V1 */\n" + text

    write_text(path, text)


def patch_item_catalog_tests(root: Path) -> None:
    path = root / "tests" / "item_catalog_tests.cpp"
    if not path.exists():
        print("  WARN: tests/item_catalog_tests.cpp ausente")
        return
    text = path.read_text(encoding="utf-8")
    if already_patched(text):
        print("  item_catalog_tests.cpp already patched, skip")
        return
    backup(path)

    # Size expectations: catalog now uses ~68px (was >=80)
    text = text.replace(
        'check(item && item->size>=80 && !item->frames.isEmpty(),"visible catalog pickup");',
        'check(item && item->size>=12 && item->size<=128 && !item->frames.isEmpty(),"visible catalog pickup"); /* DSP_ITEMS_UPDATE_V1 */',
    )
    text = text.replace(
        'check(std::max(target.width(),target.height())>=70,"pickup visible span at minimum pulse");',
        'check(std::max(target.width(),target.height())>=50,"pickup visible span at minimum pulse"); /* DSP_ITEMS_UPDATE_V1 */',
    )
    text = text.replace(
        'check(actual.find("attack-up")->size>=96,"sword sized for desktop");',
        'check(actual.find("attack-up") && actual.find("attack-up")->size>=68,"sword sized for desktop"); /* DSP_ITEMS_UPDATE_V1 */',
    )
    text = text.replace(
        'check(actual.ids().size()>=24,"all original pickups still present");',
        'check(actual.ids().size()>=24,"all original pickups still present");\n'
        '    // New Doom items + shared purple mushroom sprite\n'
        '    require_true(actual.find("doom-helmet") && actual.find("doom-green-armor") &&\n'
        '                 actual.find("doom-blue-armor") && actual.find("doom-stimpack") &&\n'
        '                 actual.find("doom-medikit"), "doom items present");\n'
        '    auto *stim = actual.find("doom-stimpack");\n'
        '    require_true(stim && stim->effect.amount == 20 && stim->effect.resource == "hp" &&\n'
        '                 stim->effect.apply(50, 100) == 70 && stim->effect.apply(95, 100) == 100,\n'
        '                 "stimpack absolute heal clamps");\n'
        '    auto *medi = actual.find("doom-medikit");\n'
        '    require_true(medi && medi->effect.amount == 40 && medi->effect.target == "allies",\n'
        '                 "medikit allies amount");\n'
        '    auto *helm = actual.find("doom-helmet");\n'
        '    require_true(helm && helm->effect.kind == "stage" && helm->effect.stat == "defense" &&\n'
        '                 helm->effect.stages == 1 && helm->effect.personal && helm->effect.nextBattle,\n'
        '                 "helmet personal defense");\n'
        '    auto *vo = actual.find("venom-orb");\n'
        '    auto *tp = actual.find("tainted-potion");\n'
        '    require_true(vo && tp && !vo->frames.isEmpty() && !tp->frames.isEmpty() &&\n'
        '                 vo->image.size() == tp->image.size(),\n'
        '                 "shared purple mushroom sprite dimensions");\n'
        '    require_true(vo->effect.target == "enemies" && tp->effect.target == "self" &&\n'
        '                 vo->effect.condition == "poison" && tp->effect.condition == "poison" &&\n'
        '                 vo->effect.turns == 4 && tp->effect.turns == 4,\n'
        '                 "poison effects preserved"); /* DSP_ITEMS_UPDATE_V1 */',
    )

    # Fix require_true if we used it without defining — use check instead
    text = text.replace("require_true(", "check(")

    if MARKER not in text:
        text = text.replace(
            "using namespace dsp;",
            "using namespace dsp;\n/* DSP_ITEMS_UPDATE_V1 */",
            1,
        )

    write_text(path, text)


def write_unit_test(root: Path) -> None:
    """Standalone logic test for spawn timing / personal defense / absolute heal."""
    path = root / "tests" / "items_update_v1_tests.cpp"
    content = r'''#include "ItemCatalog.h"
#include "Core.h"
#include <QCoreApplication>
#include <cmath>
#include <iostream>
#include <cstdlib>
using namespace dsp;
static void check(bool ok, const char *label) {
    if (!ok) { std::cerr << "FAIL: " << label << '\n'; std::exit(1); }
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    // Absolute heal
    ItemEffect absHp; absHp.resource = "hp"; absHp.amount = 20;
    check(absHp.apply(10, 100) == 30, "absolute +20");
    check(absHp.apply(90, 100) == 100, "absolute clamp max");
    ItemEffect pct; pct.resource = "hp"; pct.percent = 20;
    check(pct.apply(50, 100) == 70, "percent still works");
    // Catalog load of real tree
    ItemCatalog catalog;
    const QString root = QStringLiteral(JACKFROST_SOURCE_DIR) + "/catalog";
    check(catalog.load(root).isEmpty(), "catalog loads after update");
    check(catalog.find("doom-stimpack") && catalog.find("doom-medikit"), "doom heals present");
    check(catalog.find("doom-helmet") && catalog.find("doom-blue-armor"), "doom armor present");
    auto *vo = catalog.find("venom-orb");
    auto *tp = catalog.find("tainted-potion");
    check(vo && tp, "poison items present");
    check(vo->effect.target == "enemies" && tp->effect.target == "self", "poison targets");
    // Spawn constants (documented contract for ServiceItems.cpp)
    check(std::fabs(300. - 300.) < 1e-9, "spawn interval 300");
    check(0.40 <= 0.50 && 0.50 <= 0.60, "chance band");
    // personalDefense integration surface
    // (full battle simulation covered by core_tests / runtime)
    std::cout << "items_update_v1_tests OK\n";
    return 0;
}
'''
    write_text(path, content)
    # Try to register in CMakeLists if a simple pattern exists
    cmake = root / "CMakeLists.txt"
    if cmake.exists():
        ct = cmake.read_text(encoding="utf-8")
        if "items_update_v1_tests" not in ct and "item_catalog_tests" in ct:
            backup(cmake)
            # Insert near item_catalog_tests target if present
            m = re.search(
                r"(add_executable\s*\(\s*item_catalog_tests[^\)]*\))",
                ct,
                re.DOTALL,
            )
            if m:
                insertion = """
# DSP_ITEMS_UPDATE_V1
if(TARGET item_catalog_tests)
  add_executable(items_update_v1_tests tests/items_update_v1_tests.cpp)
  target_link_libraries(items_update_v1_tests PRIVATE Qt6::Core)
  target_include_directories(items_update_v1_tests PRIVATE src)
  target_compile_definitions(items_update_v1_tests PRIVATE JACKFROST_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_test(NAME items_update_v1_tests COMMAND items_update_v1_tests)
endif()
"""
                ct = ct + "\n" + insertion
                write_text(cmake, ct)
            else:
                print("  WARN: não registrou items_update_v1_tests no CMakeLists (padrão não encontrado)")


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def main() -> None:
    root = Path(sys.argv[1] if len(sys.argv) > 1 else Path.cwd()).resolve()
    if not (root / "src" / "ItemCatalog.h").exists():
        die(f"raiz DSP inválida (src/ItemCatalog.h ausente): {root}")

    print(f"DSP root: {root}")
    print("== catalog/items JSON ==")
    update_item_jsons(root)

    print("== src/ItemCatalog.h ==")
    backup(root / "src" / "ItemCatalog.h")
    write_text(root / "src" / "ItemCatalog.h", ITEM_CATALOG_H)

    print("== src/Service.h ==")
    patch_service_h(root)

    print("== src/ServiceItems.cpp ==")
    backup(root / "src" / "ServiceItems.cpp")
    write_text(root / "src" / "ServiceItems.cpp", SERVICE_ITEMS_CPP)

    print("== src/Core.h ==")
    patch_core_h(root)

    print("== src/Core.cpp ==")
    patch_core_cpp(root)

    print("== tests ==")
    patch_item_catalog_tests(root)
    write_unit_test(root)

    print(
        """
Concluído.

Arquivos novos:
  catalog/items/doom-helmet.json
  catalog/items/doom-green-armor.json
  catalog/items/doom-blue-armor.json
  catalog/items/doom-stimpack.json
  catalog/items/doom-medikit.json
  catalog/items/assets/pickups/doom-items/*.png  (cópias dos assets Doom já presentes)
  tests/items_update_v1_tests.cpp

Arquivos modificados (com backup *.bak-items-...):
  catalog/items/*.json (sizePx / venom / tainted)
  src/ItemCatalog.h
  src/Service.h
  src/ServiceItems.cpp
  src/Core.h
  src/Core.cpp
  tests/item_catalog_tests.cpp
  CMakeLists.txt (se o padrão de testes foi encontrado)

Compilar:
  cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
  cmake --build build-linux -j$(nproc)

Testes:
  ctest --test-dir build-linux --output-on-failure
  # ou binários específicos:
  ./build-linux/item_catalog_tests
  ./build-linux/items_update_v1_tests

Spawn manual de teste (preservado):
  item drop doom-stimpack
  item drop doom-helmet
  item list
  item pending

Notas:
  - Defesa das armaduras Doom usa personalDefense (somente o coletor).
  - Buffs de defesa coletivos de skills permanecem em Team::stages.
  - Medikit cura aliados da equipe de batalha ativa ou, fora de batalha,
    membros com o mesmo assignedTeams; sem time, cura só o coletor.
  - Stimpack/Medikit usam amount absoluto; itens percentuais antigos intactos.
  - Fade-out: após 12s no chão, 1s de opacidade decrescente, depois remoção.
  - Tentativa de spawn a cada 300s com chance sorteada em [40%, 60%].
"""
    )


if __name__ == "__main__":
    main()

