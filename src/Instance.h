#pragma once
#include <QString>
#include <QList>

struct Instance {
    QString name;          // Anzeigename (auch Ordnername)
    QString mcVersion = "1.21.11";
    int ramMb = 4096;
    QString javaPath;      // leer = automatisch suchen
    QString jvmArgs;       // zusaetzliche JVM-Argumente
    QString dir() const;   // <wingDir>/instances/<name>
    static QList<Instance> loadAll();
    bool save() const;
    bool remove() const;
};
