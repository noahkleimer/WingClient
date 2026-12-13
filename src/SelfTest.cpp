#include "SelfTest.h"
#include "Launcher.h"
#include <QSslSocket>
#include <QTextStream>

int runSelfTest() {
    QTextStream out(stdout);
    int fails = 0;
    auto check = [&](const QString &name, bool ok, const QString &detail) {
        out << (ok ? "OK      " : "FEHLER  ") << name << (detail.isEmpty() ? QString() : "  -  " + detail) << "\n";
        out.flush();
        if (!ok) ++fails;
    };
    out << "WingClient " << WING_VERSION << ", Qt " << qVersion() << "\n";
    check("TLS-Backend", QSslSocket::supportsSsl(), QSslSocket::sslLibraryVersionString());

    QStringList releases; QString err;
    const bool ok = Launcher::fetchVersions(releases, err);
    check("Mojang-Versionsliste", ok, ok ? QString("%1 Releases, neueste %2").arg(releases.size()).arg(releases.value(0)) : err);

    out << (fails ? "Selbsttest FEHLGESCHLAGEN\n" : "Selbsttest bestanden\n");
    return fails ? 1 : 0;
}
