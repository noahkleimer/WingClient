#pragma once
#include <QStandardPaths>
#include <QDir>
// ~/.local/share/wingclient  (bzw. $XDG_DATA_HOME/wingclient)
inline QString wingDir() {
    QString base = qEnvironmentVariable("XDG_DATA_HOME");
    if (base.isEmpty()) base = QDir::homePath() + "/.local/share";
    QString d = base + "/wingclient";
    QDir().mkpath(d);
    return d;
}
