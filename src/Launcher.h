#pragma once
#include <QObject>
#include <QStringList>
#include "Instance.h"
#include "Auth.h"

// Laedt Version/Libraries/Assets und startet Minecraft. run() blockiert -> im Worker-Thread aufrufen.
class Launcher : public QObject {
    Q_OBJECT
public:
    static bool fetchVersions(QStringList &releases, QString &err);   // blockierend
    bool run(const Instance &inst, const Account &acc, QString &err, const QString &quickJoin = {});
signals:
    void log(const QString &line);
    void progress(int done, int total);
private:
    QString findJava(int major, const QString &configured) const;
};
