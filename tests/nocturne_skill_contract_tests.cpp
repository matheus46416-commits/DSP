#include "Core.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QDir>
#include <cstdlib>
#include <cstdio>

static void check(bool ok, const char *message) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}
static void writeCatalog(const QString &path, const QJsonObject &definition) {
    QFile file(path);
    check(file.open(QIODevice::WriteOnly | QIODevice::Truncate), "open temporary catalog");
    check(file.write(QJsonDocument(QJsonObject{
        {"maxLevel", 99}, {"demons", QJsonArray{definition}}
    }).toJson()) > 0, "write temporary catalog");
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QFile source(QStringLiteral(DSP_SOURCE_DIR) + "/catalog/characters/Blob.json");
    check(source.open(QIODevice::ReadOnly), "open source definition");
    const auto parsed = QJsonDocument::fromJson(source.readAll());
    check(parsed.isObject(), "parse source definition");
    QTemporaryDir temp;
    check(temp.isValid(), "create temporary directory");
    check(QDir().mkpath(temp.filePath("catalog")), "create temporary catalog directory");
    const auto path = temp.filePath("catalog/catalog.json");
    check(QDir().mkpath(temp.filePath("models/Nocturne")), "create temporary model directory");
    check(QFile::copy(QStringLiteral(DSP_SOURCE_DIR) + "/models/Nocturne/Blob.glb",
                      temp.filePath("models/Nocturne/Blob.glb")), "copy GLB required by loader audit");
    auto definition = parsed.object();
    auto details = definition["skillDetails"].toObject();

    details["last resort"] = QJsonObject{
        {"effect", "passive"}, {"nocturneUnsupported", true}, {"cost", 0}
    };
    definition["skillDetails"] = details;
    writeCatalog(path, definition);
    dsp::DemonCatalog catalog;
    QString error;
    check(catalog.load(path, &error), "unsupported passive remains a valid catalog exception");

    details["marin karin"] = QJsonObject{
        {"effect", "status"}, {"status", "charm"}, {"target", "enemy"},
        {"chance", 60}, {"cost", 5}, {"nocturneUnsupported", true}
    };
    definition["skillDetails"] = details;
    writeCatalog(path, definition);
    check(!catalog.load(path, &error) && error.contains("nocturneUnsupported"),
          "unsupported active skill is rejected with a diagnostic");
    check(catalog.find("Blob") != nullptr,
          "rejected definition does not discard the previously loaded catalog");
    return 0;
}
