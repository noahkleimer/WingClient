#pragma once
#include <QDesktopServices>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QStringList>
#include <QUrl>

// System-Helfer, die auch innerhalb eines AppImage sauber funktionieren.
namespace Sys {

// Umgebung fuer Kindprozesse (Java, xdg-open): ohne die vom AppImage gesetzten Pfade,
// sonst laden fremde Programme die mitgelieferten Qt-/Systembibliotheken und stuerzen ab.
inline QProcessEnvironment cleanEnv() {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString appdir = env.value("APPDIR");
    if (appdir.isEmpty()) return env;
    for (const char *key : {"LD_LIBRARY_PATH", "LD_PRELOAD", "PATH", "XDG_DATA_DIRS", "QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH",
                            "GST_PLUGIN_SYSTEM_PATH", "PYTHONPATH", "PERLLIB", "GSETTINGS_SCHEMA_DIR"}) {
        QStringList keep;
        for (const QString &e : env.value(key).split(':', Qt::SkipEmptyParts))
            if (!e.startsWith(appdir)) keep << e;
        if (keep.isEmpty()) env.remove(key); else env.insert(key, keep.join(':'));
    }
    env.remove("APPDIR");
    env.remove("APPIMAGE");
    return env;
}

// Oeffnet Ordner/Links ueber xdg-open mit sauberer Umgebung.
inline bool open(const QUrl &url) {
#ifdef Q_OS_LINUX
    const QString xdg = QStandardPaths::findExecutable("xdg-open");
    if (!xdg.isEmpty()) {
        QProcess p;
        p.setProgram(xdg);
        p.setArguments({url.toString(QUrl::FullyEncoded)});
        p.setProcessEnvironment(cleanEnv());
        if (p.startDetached()) return true;
    }
#endif
    return QDesktopServices::openUrl(url);
}

} // namespace Sys
