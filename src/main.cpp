#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QTimer>
#include "MainWindow.h"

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

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("WingClient");
    app.setOrganizationName("WingClient");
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
