#include "Encounter.h"
#include "NocturneInteractions.h"
#include "OverlayWidget.h"
#include "StatusVfx.h"
#include <QtWidgets>
#include <cmath>
#include <memory>

using namespace dsp;
namespace {
enum class Type {
    Intro,
    Exit,
    Clip,
    Status,
    Sprite,
    Particle,
    Teleport,
    Song,
    Explosion,
    Charge,
    Projectile
};
struct Entry {
    QString section, title, key;
    Type type;
    int ms = 2400;
    int kind = 0;
    QString actor;
};

QJsonObject definitions() {
    QFile f("catalog/demons.json");
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}
const auto &indexData() {
    static const auto data = nocturne::readIndex("index.json");
    return data;
}
QList<Entry> catalog() {
    QList<Entry> all;
    const QString basic = "Entrada e saída", original = "Interações originais";
    all.append({basic, "Exorcismo · fade-out", "exorcise", Type::Exit, 2100});
    all.append({basic, "Invocação", "summon", Type::Intro, 2200});
    all.append({original, "Enderman · teleporte", "Enderman", Type::Teleport, 1850, 0, "Enderman"});
    all.append({original, "Alice · canto e ursinhos", "Alice", Type::Song, 6800, 0, "Alice"});
    all.append({original, "Creeper · explosão", "Creeper", Type::Explosion, 4950, 0, "Creeper"});
    all.append({original, "Creeper · carregado", "Creeper", Type::Charge, 2700, 0, "Creeper"});
    const QMap<QString, QString> effects{
        {"charm", "Encanto"},      {"sleep", "Sono"},          {"freeze", "Congelamento"},
        {"stone", "Petrificação"}, {"shock", "Paralisia"},     {"stun", "Atordoamento"},
        {"burn", "Queimadura"},    {"poison", "Veneno"},       {"infection", "Infecção"},
        {"panic", "Pânico"},       {"fear", "Medo"},           {"berserk", "Fúria"},
        {"blind", "Cegueira"},     {"bind", "Imobilização"},   {"mute", "Silêncio"},
        {"slow", "Lentidão"},      {"curse", "Maldição"},      {"absence", "Ausência"},
        {"heal", "Cura"},          {"cleanse", "Purificação"}, {"revive", "Ressurreição"},
        {"hama", "Hama"}};
    for (auto it = effects.begin(); it != effects.end(); ++it)
        all.append({"Estados e cura", it.value(), it.key(), Type::Status,
                    status::duration(it.key()) > 700 ? status::duration(it.key()) + 400 : 2800});
    auto add = [&](QString section, QString title, QString key, QString effect = {}) {
        const auto burst = status::burst(effect, key);
        if (burst == "hama" || burst == "heal" || burst == "revive" || burst == "cleanse") {
            all.append({section, title, burst, Type::Status, status::duration(burst) + 450});
            return;
        }
        int len = indexData()[key].toObject()["frames"].toInt() * 1000 / 30;
        all.append(
            {section, title, key, Type::Clip, nocturne::desktopBolt(key) ? 1200 : len + 380});
    };
    QMap<QString, QString> skills;
    for (auto d : definitions()["demons"].toArray()) {
        const auto obj = d.toObject()["skillDetails"].toObject();
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            auto effect = it.value().toObject()["effect"].toString();
            if (effect != "passive")
                skills[it.key()] = effect;
        }
    }
    for (auto it = skills.begin(); it != skills.end(); ++it)
        add(indexData().contains(it.key()) ? "Habilidades diretas" : "Habilidades adaptadas",
            it.key(), nocturne::resolve(it.value(), it.key()), it.value());
    for (const auto &key : indexData().keys())
        all.append({"Acervo Nocturne", indexData()[key].toObject()["name"].toString(key), key,
                    Type::Clip, indexData()[key].toObject()["frames"].toInt() * 1000 / 30 + 400});
    for (auto key : nocturne::routes()["effects"].toObject().keys())
        add("Efeitos gerais", key, nocturne::resolve(key), key);
    for (auto id : nocturne::routes()["sprites"].toObject().keys())
        all.append({"Sprites de interação", id, id, Type::Sprite, 1900});
    const QStringList kinds{
        "Pixel",  "Fumaça",         "Fragmento", "Faísca", "Raio de luz", "Aura",
        "Rastro", "Onda de choque", "Gelo",      "Chama",  "Teia",        "Bolha",
        "Caixa",  "Alerta",         "Divisão",   "Neve",   "Relâmpago",   "Poça"};
    for (int i = 0; i < kinds.size(); ++i)
        all.append({"Partículas", kinds[i], nocturne::particleKey(nocturne::Kind(i)),
                    Type::Particle, i == 16 ? 700 : 1500, i});
    for (int i = 0; i < 3; ++i)
        all.append({"Projéteis", QStringList{"Neutro", "Fogo", "Água"}[i],
                    QStringList{"divine shot", "agi", "wet wind"}[i], Type::Projectile, 1400, i});
    return all;
}

QImage trim(const QImage &frame) {
    int left = frame.width(), right = -1, top = frame.height(), bottom = -1;
    for (int y = 0; y < frame.height(); ++y) {
        auto row = reinterpret_cast<const QRgb *>(frame.constScanLine(y));
        for (int x = 0; x < frame.width(); ++x)
            if (qAlpha(row[x]) > 6) {
                left = std::min(left, x);
                right = std::max(right, x);
                top = std::min(top, y);
                bottom = y;
            }
    }
    if (right < left)
        return {};
    return frame.copy(left, top, right - left + 1, bottom - top + 1);
}

class Stage final : public QWidget {
    QMap<QString, QJsonObject> actors;
    std::unique_ptr<OverlayWidget> overlay;
    QString loaded;
    QImage portrait;
    bool rendered3D = false;
    void load(const QString &name) {
        if (loaded == name)
            return;
        loaded = name;
        overlay.reset();
        auto actor = actors.value(name);
        QString path = actor["model"].toString();
        portrait = trim(QImage(actor["portrait"].toString(path))
                            .convertToFormat(QImage::Format_ARGB32_Premultiplied));
        if (!native || path.endsWith(".png") || path.isEmpty())
            return;
        overlay = std::make_unique<OverlayWidget>();
        overlay->setAttribute(Qt::WA_DontShowOnScreen);
        overlay->setAttribute(Qt::WA_QuitOnClose, false);
        overlay->setProperty("previewTimeMs", 2500);
        overlay->setModelPath(
            path, actor["static"].toBool(), actor["pitch"].toDouble(), actor["yaw"].toDouble(), {},
            actor["renderSize"].toDouble(), actor["viewportScale"].toDouble(1.),
            actor["animationClips"].toObject(), 1, actor["targetHeightPx"].toInt());
        overlay->setEffects(false);
        overlay->show();
    }
    QImage actorImage(const QString &name, const Entry &item, double t) {
        load(name);
        rendered3D = false;
        bool explode = item.type == Type::Explosion;
        bool flash = explode && t < 3.65 && int(t / .125) % 2;
        if (overlay) {
            overlay->setProperty("previewTimeMs", 2000 + int(t * 1000));
            overlay->setAnimation("idle", t);
            overlay->chargedCreeper = item.type == Type::Charge;
            overlay->creeperFlash = flash;
            const auto image = trim(
                overlay->grabFramebuffer().convertToFormat(QImage::Format_ARGB32_Premultiplied));
            if (!image.isNull()) {
                rendered3D = true;
                return image;
            }
        }
        QImage image = portrait;
        if (flash && !image.isNull()) {
            QPainter p(&image);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(image.rect(), Qt::white);
        }
        return image;
    }
    void original(QPainter &p, const Entry &item, double t, QPointF foot, QPointF center) {
        using K = InteractionParticle::Kind;
        auto emitPart = [&](K kind, QPointF pt, double age, double life, unsigned color, int size,
                            InteractionSprite sprite = {}) {
            if (age < 0 || age >= life)
                return;
            InteractionParticle particle{kind, pt, {}, life - age, color, size};
            particle.sprite = sprite;
            particle.age = age;
            particle.originalVisual = true;
            nocturne::paintParticle(p, particle, pt);
        };
        if (item.type == Type::Teleport) {
            double age = t - .55;
            for (int side : {-1, 1})
                for (int i = 0; i < 8; ++i) {
                    double a = i * .7854 + side * .32;
                    emitPart(K::Spark,
                             center + QPointF(side * 125, 0) +
                                 QPointF(std::cos(a), std::sin(a)) * age * 65,
                             age, .6, 0xffa94cfa, 0);
                }
        } else if (item.type == Type::Explosion) {
            const double a = t - 3.65;
            for (int i = 0; i < 46; ++i) {
                bool debris = i < 18;
                emitPart(debris ? K::Fragment : K::Smoke,
                         center +
                             QPointF(std::cos(i * 2.4), std::sin(i * 2.4)) * a * (35 + i * 29 % 71),
                         a, .95, debris ? 0xffb9a373 : 0xffc7c3b3, 0);
            }
        } else if (item.type == Type::Song) {
            for (int i = 1; i <= 10; ++i) {
                double onset = std::sqrt(2. * i), a = t - onset;
                emitPart(K::Aura, center, a, .5, 0x99ff91d8, int(24 + 86 * onset / 4.5));
                InteractionSprite note{"note", 0, 1, 2};
                note.tint = i % 2 ? 0xffff91d8 : 0xff211423;
                emitPart(K::Spark, center + QPointF((i * 13 % 31 - 15) * a, -40 * a), a, 1.5, 0, 0,
                         note);
            }
            const auto target = foot + QPointF(110, -60);
            static const QImage friendImage("catalog/portraits/JackFrost.png");
            p.drawImage(QRectF(target - QPointF(37, 60), QSizeF(74, 120)), friendImage);
            double age = t - 4.5;
            InteractionSprite soul{"soul", 0, 1, 2};
            soul.tint = 0xffe79aff;
            emitPart(K::Spark, target + QPointF(7, -58) * age, age, 1.2, 0, 0, soul);
            for (int i = 0; i < 3; ++i) {
                const auto prefix = "bear-" + QStringList{"lavanda", "rosa", "escuro"}[i];
                InteractionSprite bear{prefix + "-float", 0, 6, 2};
                bear.loop = true;
                bear.opacity = .7;
                bear.ending = prefix + "-fade";
                emitPart(K::Spark, target + QPointF((i - 1) * 24, -42) * age, age, 2., 0, 0, bear);
            }
        }
    }

  public:
    Entry entry;
    int elapsed = 0;
    QString actor = "JackFrost";
    bool native = false, showBody = true, light = false;
    Stage() {
        setMinimumSize(360, 300);
        for (auto a : definitions()["demons"].toArray())
            actors.insert(a.toObject()["id"].toString(), a.toObject());
    }
    void setNative(bool on) {
        native = on;
        loaded.clear();
        update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        const auto &e = entry;
        const double t = elapsed / 1000.;
        const double zoom = std::min(width() / 530., height() / 440.);
        const QPointF foot(width() * .5, height() * .73);
        QRadialGradient bg(foot, height());
        bg.setColorAt(0, light ? QColor("#c9c2d6") : QColor("#303047"));
        bg.setColorAt(1, light ? QColor("#f4effa") : QColor("#10121d"));
        p.fillRect(rect(), bg);
        p.translate(foot);
        p.scale(zoom, zoom);
        const double ytop = -foot.y() / zoom;
        p.setPen(QColor(142, 144, 176, 45));
        p.drawLine(QPointF(-200, 0), QPointF(200, 0));
        const QString who = e.actor.isEmpty() ? actor : e.actor;
        auto image = actorImage(who, e, t);
        const double h =
            (who == "Enderman" ? 185 : 144) *
            (e.type == Type::Explosion ? 1 + .5 * std::clamp((t - 3.) / .65, 0., 1.) : 1.);
        const double w = image.isNull() ? 95. : std::min(195., h * image.width() / image.height());
        const double x = e.type == Type::Teleport ? (t < .55 ? -125 : 125)
                         : e.type == Type::Song   ? -100
                                                  : 0;
        QRectF body(x - w / 2, -h, w, h);
        if (e.type == Type::Intro) {
            Encounter::paint(p, QRectF(-90, -28, 180, 56), t, ytop);
            Encounter::tintSprite(image, t);
        }
        p.save();
        if (e.type == Type::Exit)
            p.setOpacity(Encounter::fadeOut(t));
        if (e.type == Type::Intro)
            p.setOpacity(Encounter::opacity(t));
        if (showBody && !(e.type == Type::Explosion && t >= 3.65))
            p.drawImage(body, image);
        p.restore();
        auto center = body.center();
        if (e.type == Type::Clip) {
            if (nocturne::desktopBolt(e.key) && e.section != "Acervo Nocturne") {
                p.save();
                p.translate(0, ytop);
                drawBattleBolt(p, center - QPointF(0, ytop), elapsed,
                               e.key.endsWith("dyne")   ? 3
                               : e.key.endsWith("onga") ? 2
                                                        : 1);
                p.restore();
            } else {
                const double side = std::max(w, h) * 1.14;
                nocturne::draw(p, nocturne::clip(e.key), center, {side, side}, elapsed);
            }
        } else if (e.type == Type::Status) {
            bool transient = status::duration(e.key) > 700;
            if (!transient || elapsed < status::duration(e.key))
                status::paint(p, body, e.key, t, transient);
        } else if (e.type == Type::Particle || e.type == Type::Sprite) {
            InteractionParticle part;
            part.age = t;
            part.remaining = (e.ms - elapsed) / 1000.;
            part.kind = nocturne::Kind(e.kind);
            part.size = part.kind == nocturne::Kind::Lightning ? int(center.y() - ytop) : 52;
            if (e.type == Type::Sprite) {
                part.sprite.id = e.key;
                part.originalVisual =
                    e.key == "note" || e.key == "soul" || e.key.startsWith("bear-");
                part.sprite.scale = 3;
                part.sprite.count = 6;
                part.sprite.loop = true;
                if (e.key == "note")
                    part.sprite.tint = 0xffff91d8;
            }
            nocturne::paintParticle(p, part, center);
        } else if (e.type == Type::Projectile) {
            InteractionProjectile shot;
            shot.age = t;
            shot.element = InteractionProjectile::Element(e.kind);
            nocturne::paintProjectile(p, shot, center + QPointF(-230 + std::min(t, 1.) * 230, 0));
        } else {
            original(p, e, t, {}, e.type == Type::Teleport ? QPointF(0, -h / 2) : center);
        }
        p.resetTransform();
        if (e.type == Type::Charge && !rendered3D) {
            p.setPen(light ? Qt::black : Qt::white);
            p.drawText(rect().adjusted(8, 0, -8, -14), Qt::AlignBottom | Qt::AlignHCenter,
                       "Ative o modelo 3D para ver a aura elétrica");
        }
    }
};

QString normalized(QString text) {
    static const QRegularExpression marks(QStringLiteral("\\p{Mn}"));
    return text.normalized(QString::NormalizationForm_D).remove(marks).toLower();
}
class Viewer final : public QWidget {
  public:
    QList<Entry> entries = catalog();
    Stage *stage = new Stage;
    QComboBox *category = new QComboBox, *speed = new QComboBox, *actor = new QComboBox;
    QLineEdit *find = new QLineEdit;
    QListWidget *list = new QListWidget;
    QLabel *counter = new QLabel, *heading = new QLabel, *source = new QLabel, *time = new QLabel;
    QPushButton *play = new QPushButton;
    QSlider *timeline = new QSlider(Qt::Horizontal);
    QCheckBox *loop = new QCheckBox("Repetir"), *models = new QCheckBox("Modelo 3D");
    QTimer timer;
    QElapsedTimer clock;
    double position = 0;
    bool playing = true;
    void setTime(double ms) {
        position = std::clamp(ms, 0., double(stage->entry.ms));
        stage->elapsed = int(position);
        QSignalBlocker guard(timeline);
        timeline->setValue(stage->elapsed);
        time->setText(QString("%1 / %2 s")
                          .arg(position / 1000., 0, 'f', 2)
                          .arg(stage->entry.ms / 1000., 0, 'f', 2));
        stage->update();
    }
    void pause(bool paused) {
        playing = !paused;
        play->setText(playing ? "Pausar" : "Reproduzir");
        if (playing && position >= stage->entry.ms)
            setTime(0);
        clock.restart();
    }
    void change(int dir) {
        if (!list->count())
            return;
        list->setCurrentRow((list->currentRow() + dir + list->count()) % list->count());
    }
    void choose() {
        auto item = list->currentItem();
        if (!item)
            return;
        auto e = entries.at(item->data(Qt::UserRole).toInt());
        stage->entry = e;
        heading->setText(e.title);
        QString detail = e.section;
        if (e.type == Type::Clip) {
            auto obj = indexData()[e.key].toObject();
            detail += "   /   " + obj["name"].toString(e.key) + "   ·   " +
                      obj["code"].toString().toUpper();
        } else if (e.type == Type::Status || e.type == Type::Particle || e.type == Type::Sprite)
            detail += "   /   " + e.key;
        source->setText(detail);
        actor->setEnabled(e.actor.isEmpty());
        if (e.type == Type::Charge && models->isEnabled())
            models->setChecked(true);
        timeline->setRange(0, e.ms);
        setTime(playing ? 0 : std::min(e.ms / 3, 350));
        clock.restart();
    }
    void filter() {
        QSignalBlocker lock(list);
        list->clear();
        const auto term = normalized(find->text().trimmed());
        for (int i = 0; i < entries.size(); ++i) {
            const auto &e = entries[i];
            if (category->currentIndex() > 0 && e.section != category->currentText())
                continue;
            auto value = indexData()[e.key].toObject();
            if (!normalized(e.title + " " + e.key + " " + e.section + " " +
                            value["code"].toString() + " " + value["name"].toString())
                     .contains(term))
                continue;
            auto *item = new QListWidgetItem(e.title, list);
            item->setToolTip(e.section + "  ·  " + e.key);
            item->setData(Qt::UserRole, i);
        }
        counter->setText(list->count() == 1 ? "1 efeito"
                                            : QString("%1 efeitos").arg(list->count()));
        if (list->count()) {
            list->setCurrentRow(0);
            choose();
        } else {
            heading->setText("Nenhum resultado");
            source->setText("Tente outro termo ou categoria.");
        }
        stage->setVisible(list->count() > 0);
    }
    Viewer() {
        setWindowTitle("DSP  ·  Testador de efeitos");
        resize(1060, 710);
        auto *main = new QHBoxLayout(this);
        main->setContentsMargins(20, 20, 20, 20);
        main->setSpacing(22);
        auto *left = new QVBoxLayout;
        left->setSpacing(10);
        auto *brand = new QLabel("DSP   /   EFEITOS");
        brand->setObjectName("brand");
        left->addWidget(brand);
        category->addItem("Todos os efeitos");
        for (auto &e : entries)
            if (category->findText(e.section) < 0)
                category->addItem(e.section);
        left->addWidget(category);
        find->setPlaceholderText("Buscar nome ou código…");
        find->setClearButtonEnabled(true);
        left->addWidget(find);
        left->addWidget(counter);
        list->setMinimumWidth(245);
        list->setMaximumWidth(305);
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        left->addWidget(list, 1);
        main->addLayout(left);
        auto *right = new QVBoxLayout;
        right->setSpacing(10);
        main->addLayout(right, 1);
        heading->setObjectName("heading");
        source->setObjectName("secondary");
        counter->setObjectName("secondary");
        right->addWidget(heading);
        right->addWidget(source);
        auto *opts = new QHBoxLayout;
        actor->addItems({"JackFrost", "Alice", "Enderman", "Creeper"});
        auto *body = new QCheckBox("Personagem"), *light = new QCheckBox("Fundo claro");
        body->setChecked(true);
        models->setEnabled(
            !QStringList{"offscreen", "minimal"}.contains(QGuiApplication::platformName()));
        opts->addWidget(actor);
        opts->addWidget(body);
        opts->addWidget(models);
        opts->addStretch();
        opts->addWidget(light);
        right->addLayout(opts);
        right->addWidget(stage, 1);
        auto *scrub = new QHBoxLayout;
        scrub->addWidget(timeline, 1);
        scrub->addWidget(time);
        right->addLayout(scrub);
        auto *controls = new QHBoxLayout;
        auto *prev = new QPushButton("Anterior"), *next = new QPushButton("Próximo"),
             *restart = new QPushButton("Reiniciar");
        play->setObjectName("play");
        play->setMinimumWidth(106);
        for (auto *b : {prev, play, next, restart})
            controls->addWidget(b);
        controls->addStretch();
        loop->setChecked(true);
        controls->addWidget(loop);
        speed->addItems({"0,25×", "0,5×", "1×", "1,5×", "2×"});
        speed->setCurrentIndex(2);
        controls->addWidget(speed);
        right->addLayout(controls);
        auto *hint = new QLabel("Espaço   pausar   ·   ←  →   quadro a quadro   ·   Ctrl+F   "
                                "buscar   ·   F11   tela cheia");
        hint->setObjectName("secondary");
        right->addWidget(hint);
        setStyleSheet(R"(
            QWidget {color:#e8e8f2;background:#121421;font:14px 'DejaVu Sans';}
            QLabel#brand {color:#b59aff; font-size:18px;font-weight:700;padding:8px 0;}
            QLabel#heading {font-size:24px;font-weight:700;}
            QLabel#secondary {color:#aaaec6;font-size:12px;}
            QComboBox,QLineEdit,QPushButton {background:#222538;border:1px solid #383d55;padding:8px;border-radius:6px;}
            QCheckBox::indicator {width:14px;height:14px;border-radius:4px;border:1px solid #727796;}
            QCheckBox::indicator:checked {background:#b29aff;border:3px solid #504272;width:10px;height:10px;}
            QComboBox QAbstractItemView {selection-background-color:#4a3980;background:#222538;}
            QLineEdit:focus,QPushButton:hover {border-color:#a489ff;}
            QPushButton#play {background:#b29aff;color:#131024;font-weight:600;}
            QListWidget {background:#191c2c;border:1px solid #2b3045;outline:0;border-radius:6px;}
            QListWidget::item {padding:9px;border-bottom:1px solid #282c40;}
            QListWidget::item:selected {color:white;background:#4a3980;}
            QSlider::groove:horizontal {height:5px;background:#343750;}
            QSlider::sub-page:horizontal {background:#a482ff;}
            QSlider::handle:horizontal {width:14px;margin:-5px 0;border-radius:7px;background:#cbbaff;}
            QCheckBox:disabled {color:#737892;}
        )");
        connect(category, &QComboBox::currentIndexChanged, this, [this] { filter(); });
        connect(find, &QLineEdit::textChanged, this, [this] { filter(); });
        connect(list, &QListWidget::currentRowChanged, this, [this] { choose(); });
        connect(actor, &QComboBox::currentTextChanged, this, [this](QString a) {
            stage->actor = a;
            stage->update();
        });
        connect(body, &QCheckBox::toggled, this, [this](bool on) {
            stage->showBody = on;
            stage->update();
        });
        connect(models, &QCheckBox::toggled, this, [this](bool on) { stage->setNative(on); });
        connect(light, &QCheckBox::toggled, this, [this](bool on) {
            stage->light = on;
            stage->update();
        });
        connect(prev, &QPushButton::clicked, this, [this] { change(-1); });
        connect(next, &QPushButton::clicked, this, [this] { change(1); });
        connect(restart, &QPushButton::clicked, this, [this] {
            setTime(0);
            pause(false);
        });
        connect(play, &QPushButton::clicked, this, [this] { pause(playing); });
        connect(timeline, &QSlider::valueChanged, this, [this](int v) {
            pause(true);
            setTime(v);
        });
        connect(timeline, &QSlider::sliderPressed, this, [this] { pause(true); });
        new QShortcut(QKeySequence::Find, this, [this] {
            find->setFocus();
            find->selectAll();
        });
        new QShortcut(Qt::Key_F11, this, [this] {
            if (isFullScreen())
                showNormal();
            else
                showFullScreen();
        });
        connect(find, &QLineEdit::returnPressed, list, [this] { list->setFocus(); });
        new QShortcut(Qt::Key_Space, this, [this] {
            if (find->hasFocus())
                find->insert(" ");
            else
                pause(playing);
        });
        for (int dir : {-1, 1})
            new QShortcut(dir < 0 ? Qt::Key_Left : Qt::Key_Right, this, [this, dir] {
                if (find->hasFocus()) {
                    find->setCursorPosition(
                        qBound(0, find->cursorPosition() + dir, int(find->text().size())));
                    return;
                }
                pause(true);
                setTime(position + dir * 1000. / 30.);
            });
        filter();
        pause(false);
        connect(&timer, &QTimer::timeout, this, [this] {
            const double dt = clock.restart();
            if (!playing || timeline->isSliderDown() || !list->count())
                return;
            static const double rates[] = {.25, .5, 1., 1.5, 2.};
            double ms = position + dt * rates[speed->currentIndex()];
            if (ms >= stage->entry.ms) {
                if (loop->isChecked())
                    ms = std::fmod(ms, stage->entry.ms);
                else
                    pause(true);
            }
            setTime(ms);
        });
        timer.setTimerType(Qt::PreciseTimer);
        timer.start(16);
    }
    int check(QString save) {
        pause(true);
        if (entries.size() < 500 || Encounter::fadeOut(0) != 1 || Encounter::fadeOut(.8) != .5 ||
            Encounter::fadeOut(1.6) != 0)
            return 1;
        if (!save.isEmpty())
            QDir().mkpath(save);
        for (int i = 0; i < entries.size(); ++i) {
            list->setCurrentRow(i);
            setTime(300);
            if (stage->entry.type == Type::Clip && !nocturne::clip(stage->entry.key).frames)
                return 2;
            if (stage->grab().isNull())
                return 3;
        }
        find->setText("invocacao");
        if (!list->count() || stage->entry.type != Type::Intro)
            return 4;
        setTime(350);
        if (!save.isEmpty())
            grab().save(save + "/invocacao.png");
        find->clear();
        list->setCurrentRow(0);
        QList<QImage> fade;
        for (int ms : {0, 800, 1600}) {
            setTime(ms);
            fade.append(stage->grab().toImage().convertToFormat(QImage::Format_RGB32));
            if (!save.isEmpty())
                grab().save(save + QString("/saida-%1.png").arg(ms));
        }
        stage->showBody = false;
        const auto empty = stage->grab().toImage().convertToFormat(QImage::Format_RGB32);
        if (fade[2] != empty || fade[0] == empty || fade[1] == empty)
            return 5;
        for (int y = 0; y < empty.height(); ++y)
            for (int x = 0; x < empty.width(); ++x) {
                auto a = fade[0].pixel(x, y), b = fade[1].pixel(x, y), c = empty.pixel(x, y);
                if (std::abs(2 * qRed(b) - qRed(a) - qRed(c)) > 6 ||
                    std::abs(2 * qGreen(b) - qGreen(a) - qGreen(c)) > 6 ||
                    std::abs(2 * qBlue(b) - qBlue(a) - qBlue(c)) > 6)
                    return 6;
            }
        qInfo() << "Efeitos conferidos" << entries.size();
        return 0;
    }
};
} // namespace
int main(int argc, char **argv) {
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setVersion(3, 3);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    for (const auto &dir : {QCoreApplication::applicationDirPath(), QDir::currentPath(),
                            QStringLiteral(JACKFROST_SOURCE_DIR)}) {
        if (QFileInfo::exists(dir + "/catalog/demons.json") &&
            QFileInfo::exists(dir + "/vfx/attacks/routes.json")) {
            QDir::setCurrent(dir);
            break;
        }
    }
    if (indexData().isEmpty() || definitions().isEmpty() || nocturne::routes().isEmpty()) {
        QMessageBox::critical(nullptr, "DSP",
                              "Abra o testador na pasta do DSP com os diretórios catalog e vfx.");
        return 1;
    }
    Viewer viewer;
    viewer.show();
    if (app.arguments().contains("--self-test")) {
        app.processEvents();
        return viewer.check(app.arguments().value(2));
    }
    return app.exec();
}
