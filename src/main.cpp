#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QTimer>
#include <QCoreApplication>
#include <QIcon>
#include <cstdio>
#include <cstring>
#include "Brand.h"
#include "MainWindow.h"
#include "SelfTest.h"

// Einheitliche dunkle Grundfarben, unabhängig vom Desktop-Theme (Dialoge, Scrollbars, Pfeile)
static void applyDarkPalette(QApplication &app) {
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    const QColor bg("#16181c"), base("#101215"), btn("#262a31"), txt("#e6e8eb"), dim("#6b727c"), acc("#30b45c");
    p.setColor(QPalette::Window, bg);          p.setColor(QPalette::WindowText, txt);
    p.setColor(QPalette::Base, base);          p.setColor(QPalette::AlternateBase, QColor("#1c1f25"));
    p.setColor(QPalette::Text, txt);           p.setColor(QPalette::Button, btn);
    p.setColor(QPalette::ButtonText, txt);     p.setColor(QPalette::ToolTipBase, btn);
    p.setColor(QPalette::ToolTipText, txt);    p.setColor(QPalette::Highlight, acc);
    p.setColor(QPalette::HighlightedText, QColor("#07140c"));
    p.setColor(QPalette::PlaceholderText, dim);
    p.setColor(QPalette::Disabled, QPalette::Text, dim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, dim);
    app.setPalette(p);
}

static bool hasArg(int argc, char **argv, const char *a) {
    for (int i = 1; i < argc; ++i) if (!std::strcmp(argv[i], a)) return true;
    return false;
}

int main(int argc, char **argv) {
    if (hasArg(argc, argv, "--version")) { std::printf("WingClient %s\n", WING_VERSION); return 0; }
    if (hasArg(argc, argv, "--selftest")) {   // ohne Fenster/Display
        QCoreApplication core(argc, argv);
        core.setApplicationName("WingClient");
        return runSelfTest();
    }
    QApplication app(argc, argv);
    app.setApplicationName("WingClient");
    app.setOrganizationName("WingClient");
    app.setDesktopFileName("wingclient");
    app.setWindowIcon(QIcon(logoPixmap(256)));
    if (hasArg(argc, argv, "--write-icon") && argc > 2) { return logoPixmap(256).save(QString::fromLocal8Bit(argv[argc - 1])) ? 0 : 1; }
    applyDarkPalette(app);
    MainWindow w;
    w.show();

    // Entwicklungs-Hilfe: WING_SCREENSHOT=datei.png [WING_SCREENSHOT_PAGE=n] speichert ein Bild des Fensters und beendet.
    const QString shot = qEnvironmentVariable("WING_SCREENSHOT");
    if (!shot.isEmpty()) {
        const int page = qEnvironmentVariable("WING_SCREENSHOT_PAGE", "0").toInt();
        QTimer::singleShot(500, &w, [&w, page] { w.showPage(page); });
        QTimer::singleShot(1500, &app, [&w, &app, shot] { w.grab().save(shot); app.quit(); });
    }
    return app.exec();
}
