#include "Instance.h"
#include "Paths.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>

QString Instance::dir() const { return wingDir() + "/instances/" + name; }

QList<Instance> Instance::loadAll() {
    QList<Instance> out;
    QDir root(wingDir() + "/instances");
    for (const QString &n : root.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile f(root.filePath(n) + "/instance.json");
        if (!f.open(QIODevice::ReadOnly)) continue;
        QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        Instance i;
        i.name = n;
        i.mcVersion = o.value("mcVersion").toString(i.mcVersion);
        i.ramMb = o.value("ramMb").toInt(i.ramMb);
        i.javaPath = o.value("javaPath").toString();
        i.jvmArgs = o.value("jvmArgs").toString();
        out << i;
    }
    return out;
}

bool Instance::save() const {
    QDir().mkpath(dir() + "/minecraft");
    QJsonObject o{{"mcVersion", mcVersion}, {"ramMb", ramMb}, {"javaPath", javaPath}, {"jvmArgs", jvmArgs}};
    QFile f(dir() + "/instance.json");
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(o).toJson());
    return true;
}

bool Instance::remove() const { return QDir(dir()).removeRecursively(); }
