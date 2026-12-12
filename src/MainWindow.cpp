#include "MainWindow.h"
#include "Launcher.h"
#include "Paths.h"
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QInputDialog>
#include <QMessageBox>
#include <QMenu>
#include <QDesktopServices>
#include <QClipboard>
#include <QGuiApplication>
#include <QUrl>
#include <QThread>
#include <QSettings>
#include <QRegularExpression>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QTimer>
#include <QRandomGenerator>
#include <QDir>
#include <QFrame>
#include <QAction>
#include <QCursor>
#include <QtMath>
#include <QIcon>
#include <QPolygonF>
#include <QPixmap>

// ------------------------------------------------------------------ Hintergrund: Raster + Schneeflocken
class BgWidget : public QWidget {
public:
    explicit BgWidget(QWidget *parent = nullptr) : QWidget(parent) {
        for (int i = 0; i < 70; ++i) flakes_.append({QRandomGenerator::global()->bounded(1000) / 1000.0, QRandomGenerator::global()->bounded(1000) / 1000.0,
                                                     1.0 + QRandomGenerator::global()->bounded(30) / 10.0, 0.02 + QRandomGenerator::global()->bounded(60) / 1000.0});
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] {
            for (auto &f : flakes_) { f.y += f.v * 0.012; f.x += 0.0004 * qSin(f.y * 20); if (f.y > 1.02) { f.y = -0.02; f.x = QRandomGenerator::global()->bounded(1000) / 1000.0; } }
            update();
        });
        t->start(40);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0, QColor("#070d1f")); g.setColorAt(1, QColor("#0a1633"));
        p.fillRect(rect(), g);
        p.setPen(QColor(60, 100, 220, 38));
        for (int x = 0; x < width(); x += 48) p.drawLine(x, 0, x, height());
        for (int y = height() / 3; y < height(); y += 48) p.drawLine(0, y, width(), y);
        p.setPen(Qt::NoPen);
        for (const auto &f : flakes_) { p.setBrush(QColor(210, 225, 255, int(60 + f.s * 40))); p.drawRect(QRectF(f.x * width(), f.y * height(), f.s, f.s)); }
    }
private:
    struct Flake { double x, y, s, v; };
    QList<Flake> flakes_;
};

// ------------------------------------------------------------------ Skin-Anzeige
class SkinView : public QWidget {
public:
    using QWidget::QWidget;
    QPixmap pix;
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        if (pix.isNull()) {   // einfache Platzhalter-Figur
            int u = qMin(width() / 8, height() / 16);
            int x = (width() - 8 * u) / 2, y = (height() - 16 * u) / 2;
            p.fillRect(x + 2 * u, y, 4 * u, 4 * u, QColor("#c89a78"));
            p.fillRect(x + 2 * u, y + 4 * u, 4 * u, 6 * u, QColor("#3b6fd6"));
            p.fillRect(x, y + 4 * u, 2 * u, 6 * u, QColor("#c89a78")); p.fillRect(x + 6 * u, y + 4 * u, 2 * u, 6 * u, QColor("#c89a78"));
            p.fillRect(x + 2 * u, y + 10 * u, 2 * u, 6 * u, QColor("#2c3f7a")); p.fillRect(x + 4 * u, y + 10 * u, 2 * u, 6 * u, QColor("#2c3f7a"));
            return;
        }
        QPixmap s = pix.scaled(size(), Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap((width() - s.width()) / 2, (height() - s.height()) / 2, s);
    }
};

static const char *kStyle = R"(
* { color:#e6ecff; font-family:'DejaVu Sans Mono','Monospace'; font-size:12px; }
QMainWindow, QWidget#root { background:#070d1f; }
QFrame#sidebar { background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #1c4496,stop:1 #173a82); border-right:1px solid #2c58b8; }
QToolButton { background:transparent; border:2px solid transparent; padding:8px 2px 6px 2px; font-weight:bold; font-size:9px; letter-spacing:1px; color:#a9bff5; }
QToolButton:hover { background:rgba(255,255,255,18); }
QToolButton:checked { background:rgba(255,255,255,26); border:2px solid #8fb2ff; color:#ffffff; }
QFrame#top { background:rgba(5,10,26,0.88); border-bottom:1px solid #1b3068; }
QLabel#brand { font-size:19px; font-weight:bold; letter-spacing:3px; color:#ffffff; }
QLabel#sub { color:#4fd47e; font-size:10px; }
QLabel#name { font-size:30px; font-weight:bold; color:#ffffff; }
QLabel#h { color:#8fa8e8; font-size:10px; letter-spacing:3px; font-weight:bold; }
QLabel#muted { color:#6f86c8; font-size:10px; letter-spacing:2px; }
QLabel#card { background:#0b1636; border:1px solid #1f3a80; padding:10px; color:#b9c8f2; }
QFrame#panel { background:rgba(5,10,26,0.82); border:1px solid #1f3a80; }
QPushButton { background:#0a1432; border:1px solid #2b52b8; border-radius:0; padding:8px 14px; font-weight:bold; letter-spacing:1px; }
QPushButton:hover { background:#122450; }
QPushButton:disabled { color:#52608a; border-color:#1b2a58; }
QPushButton#launch { background:#122a68; border:1px solid #3d6ae0; border-bottom:3px solid #6f9bff; min-width:300px; min-height:60px; max-height:60px; }
QPushButton#launch:hover { background:#1a3b8c; }
QPushButton#launch:disabled { background:#0c1738; border:1px solid #1f3a80; border-bottom:3px solid #2b4a98; }
QPushButton#arrow { background:#122a68; border:1px solid #3d6ae0; border-bottom:3px solid #6f9bff; min-width:36px; max-width:36px; min-height:60px; max-height:60px; padding:0; }
QListWidget { background:transparent; border:none; outline:0; }
QListWidget::item { padding:7px 6px; border:none; }
QListWidget::item:selected, QListWidget::item:hover { background:rgba(80,130,255,40); }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit { background:#0a1432; border:1px solid #2b52b8; padding:6px; selection-background-color:#3d6ae0; }
QProgressBar { border:1px solid #2b52b8; background:#0a1432; text-align:center; height:10px; }
QProgressBar::chunk { background:#4f86ff; }
QMenu { background:#0b1636; border:1px solid #2b52b8; } QMenu::item { padding:7px 24px; } QMenu::item:selected { background:#1b378c; }
)";


// ------------------------------------------------------------------ Vektor-Icons
static QIcon navIcon(int kind) {
    auto make = [kind](const QColor &fg) {
        QPixmap pm(64, 64); pm.fill(Qt::transparent);
        QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
        const QColor bg("#1a3f8c");
        p.setPen(Qt::NoPen); p.setBrush(fg);
        switch (kind) {
        case 0: p.drawRoundedRect(QRectF(6, 8, 52, 48), 8, 8); p.setBrush(bg);
                p.drawPolygon(QPolygonF({QPointF(25, 20), QPointF(25, 44), QPointF(45, 32)})); break;
        case 1: p.drawRoundedRect(QRectF(4, 10, 56, 44), 6, 6); p.setBrush(bg);
                p.drawEllipse(QPointF(22, 29), 7, 7); p.drawRect(QRectF(11, 38, 22, 8));
                p.drawRect(QRectF(38, 24, 16, 4)); p.drawRect(QRectF(38, 33, 16, 4)); p.drawRect(QRectF(38, 42, 10, 4)); break;
        case 2: for (int i = 0; i < 4; ++i) p.drawRoundedRect(QRectF(6 + (i % 2) * 28, 6 + (i / 2) * 28, 24, 24), 5, 5); break;
        case 3: p.drawEllipse(QPointF(32, 32), 27, 27); p.setBrush(bg);
                p.drawEllipse(QPointF(23, 26), 4, 4); p.drawEllipse(QPointF(41, 26), 4, 4);
                p.setPen(QPen(bg, 4, Qt::SolidLine, Qt::RoundCap)); p.setBrush(Qt::NoBrush); p.drawArc(QRectF(20, 24, 24, 22), 200 * 16, 140 * 16); break;
        case 4: p.drawRect(QRectF(8, 28, 48, 28)); p.drawPolygon(QPolygonF({QPointF(6, 28), QPointF(14, 8), QPointF(50, 8), QPointF(58, 28)}));
                p.setBrush(bg); p.drawRect(QRectF(26, 38, 12, 18)); break;
        default: p.drawEllipse(QPointF(32, 32), 18, 18);
                for (int i = 0; i < 8; ++i) { p.save(); p.translate(32, 32); p.rotate(i * 45); p.drawRoundedRect(QRectF(-5, -28, 10, 12), 2, 2); p.restore(); }
                p.setBrush(bg); p.drawEllipse(QPointF(32, 32), 8, 8); break;
        }
        return pm;
    };
    QIcon ic;
    ic.addPixmap(make(QColor("#a9bff5")), QIcon::Normal, QIcon::Off);
    ic.addPixmap(make(QColor("#ffffff")), QIcon::Normal, QIcon::On);
    return ic;
}

static QIcon serverIcon() {
    QPixmap pm(28, 28); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setPen(Qt::NoPen); p.setBrush(QColor("#2a3e78"));
    p.drawRect(2, 3, 24, 10); p.drawRect(2, 15, 24, 10); p.setBrush(QColor("#7f9bf0"));
    p.drawRect(5, 6, 4, 4); p.drawRect(5, 18, 4, 4);
    return QIcon(pm);
}

// ------------------------------------------------------------------ Aufbau
MainWindow::MainWindow() {
    setWindowTitle(QString("WingClient %1").arg(WING_VERSION));
    resize(1280, 790);
    setStyleSheet(kStyle);
    nam_ = new QNetworkAccessManager(this);

    auto *rootW = new QWidget; rootW->setObjectName("root");
    auto *root = new QHBoxLayout(rootW); root->setContentsMargins(0, 0, 0, 0); root->setSpacing(0);

    // Seitenleiste
    auto *side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(104);
    auto *sl = new QVBoxLayout(side); sl->setContentsMargins(10, 14, 10, 14); sl->setSpacing(8);
    auto *logo = new QLabel("⚡"); logo->setAlignment(Qt::AlignCenter); logo->setStyleSheet("font-size:34px;color:#fff;");
    sl->addWidget(logo); sl->addSpacing(18);
    const char *names[] = {"PLAY", "PROFILES", "MODS", "SKINS", "CAPES"};
    auto styleBtn = [](QToolButton *b, int kind, const char *label) {
        b->setText(label); b->setIcon(navIcon(kind)); b->setIconSize(QSize(34, 34)); b->setCheckable(true);
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon); b->setMinimumHeight(74); b->setCursor(Qt::PointingHandCursor);
    };
    for (int i = 0; i < 5; ++i) {
        auto *b = new QToolButton; styleBtn(b, i, names[i]);
        connect(b, &QToolButton::clicked, this, [this, i] { showPage(i); });
        nav_ << b; sl->addWidget(b);
    }
    sl->addStretch();
    auto *setBtn = new QToolButton; styleBtn(setBtn, 5, "SETTINGS");
    connect(setBtn, &QToolButton::clicked, this, [this] { showPage(5); });
    nav_ << setBtn; sl->addWidget(setBtn);
    root->addWidget(side);

    // Inhalt: Hintergrund + oben Leiste + Seiten
    auto *bg = new BgWidget;
    auto *cl = new QVBoxLayout(bg); cl->setContentsMargins(0, 0, 0, 0); cl->setSpacing(0);
    auto *top = new QFrame; top->setObjectName("top"); top->setFixedHeight(78);
    auto *tl = new QHBoxLayout(top); tl->setContentsMargins(34, 8, 20, 8);
    auto *tv = new QVBoxLayout; tv->setSpacing(0);
    titleLbl_ = new QLabel("WINGCLIENT"); titleLbl_->setObjectName("brand");
    subLbl_ = new QLabel; subLbl_->setObjectName("sub");
    tv->addStretch(); tv->addWidget(titleLbl_); tv->addWidget(subLbl_); tv->addStretch();
    tl->addLayout(tv); tl->addStretch();
    auto *logBtn = new QPushButton("▤ LOG"); connect(logBtn, &QPushButton::clicked, this, [this] { showPage(6); });
    instBtn_ = new QPushButton("NO INSTANCES"); instBtn_->setMinimumWidth(180); connect(instBtn_, &QPushButton::clicked, this, &MainWindow::instanceMenu);
    avatar_ = new QLabel; avatar_->setFixedSize(26, 26);
    acctBtn_ = new QPushButton; acctBtn_->setMinimumWidth(190); connect(acctBtn_, &QPushButton::clicked, this, &MainWindow::accountMenu);
    auto *al = new QHBoxLayout(acctBtn_); al->setContentsMargins(8, 0, 8, 0); al->addWidget(avatar_); al->addStretch();
    tl->addWidget(logBtn); tl->addSpacing(8); tl->addWidget(instBtn_); tl->addSpacing(8); tl->addWidget(acctBtn_);
    cl->addWidget(top);

    stack_ = new QStackedWidget; stack_->setStyleSheet("QStackedWidget{background:transparent;}");
    stack_->addWidget(buildPlayPage());
    stack_->addWidget(buildProfilesPage());
    stack_->addWidget(buildModsPage());
    stack_->addWidget(buildPlaceholder("SKINS", "Skin-Verwaltung folgt in einer späteren Version.\nDein aktueller Skin wird auf der Play-Seite angezeigt."));
    stack_->addWidget(buildPlaceholder("CAPES", "Cape-Auswahl folgt.\nLevora-Cosmetics-Capes wählst du im Spiel mit der Taste K."));
    stack_->addWidget(buildSettingsPage());
    stack_->addWidget(buildLogPage());
    cl->addWidget(stack_, 1);
    root->addWidget(bg, 1);
    setCentralWidget(rootW);

    Auth::loadSaved(acc_);
    reloadInstances();
    reloadServers();
    refreshTop();
    loadSkin();
    showPage(0);

    QThread *t = QThread::create([this] {
        QStringList v; QString e;
        Launcher::fetchVersions(v, e);
        QMetaObject::invokeMethod(this, [this, v] {
            QString cur = version_->currentText();
            version_->clear(); version_->addItems(v);
            if (!cur.isEmpty()) version_->setCurrentText(cur);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}

QWidget *MainWindow::buildPlayPage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(28, 24, 28, 24);

    auto *center = new QVBoxLayout; center->setSpacing(6);
    nameLbl_ = new QLabel; nameLbl_->setObjectName("name"); nameLbl_->setAlignment(Qt::AlignCenter);
    skin_ = new SkinView; skin_->setMinimumSize(260, 380);
    instLbl_ = new QLabel; instLbl_->setObjectName("muted"); instLbl_->setAlignment(Qt::AlignCenter);
    launch_ = new QPushButton; launch_->setObjectName("launch");
    auto *ll = new QVBoxLayout(launch_); ll->setContentsMargins(0, 4, 0, 4); ll->setSpacing(0);
    auto *l1 = new QLabel("LAUNCH"); l1->setAlignment(Qt::AlignCenter); l1->setStyleSheet("font-size:20px;font-weight:bold;letter-spacing:4px;background:transparent;");
    l1->setAttribute(Qt::WA_TransparentForMouseEvents);
    launchSub_ = new QLabel; launchSub_->setAlignment(Qt::AlignCenter); launchSub_->setStyleSheet("color:#9db4f2;font-size:10px;letter-spacing:1px;background:transparent;");
    launchSub_->setAttribute(Qt::WA_TransparentForMouseEvents);
    ll->addWidget(l1); ll->addWidget(launchSub_);
    arrow_ = new QPushButton("▾"); arrow_->setObjectName("arrow");
    connect(launch_, &QPushButton::clicked, this, [this] { play(); });
    connect(arrow_, &QPushButton::clicked, this, &MainWindow::instanceMenu);
    auto *lr = new QHBoxLayout; lr->setSpacing(0); lr->addStretch(); lr->addWidget(launch_); lr->addWidget(arrow_); lr->addStretch();
    bar_ = new QProgressBar; bar_->setVisible(false); bar_->setMaximumWidth(336); bar_->setTextVisible(false);
    center->addStretch(1); center->addWidget(nameLbl_, 0, Qt::AlignHCenter); center->addWidget(skin_, 8);
    center->addWidget(instLbl_); center->addLayout(lr); center->addWidget(bar_, 0, Qt::AlignHCenter); center->addStretch(1);
    h->addLayout(center, 1);

    // rechte Leiste: ein ruhiges Panel
    auto *panel = new QFrame; panel->setObjectName("panel"); panel->setFixedWidth(320);
    auto *right = new QVBoxLayout(panel); right->setContentsMargins(14, 14, 14, 14); right->setSpacing(8);
    auto *newsH = new QLabel("NEUIGKEITEN"); newsH->setObjectName("h");
    auto *news = new QLabel("<b>WingClient 0.2</b><br><span style='color:#8fa3dd'>Neue Oberfläche, Instanzen und Microsoft-Login. Fabric folgt.</span>");
    news->setObjectName("card"); news->setWordWrap(true);
    auto *qjH = new QLabel("QUICK JOIN"); qjH->setObjectName("h");
    servers_ = new QListWidget; servers_->setContextMenuPolicy(Qt::ActionsContextMenu); servers_->setIconSize(QSize(24, 24));
    auto *del = new QAction("Server entfernen", servers_);
    connect(del, &QAction::triggered, this, [this] {
        if (!servers_->currentItem()) return;
        QSettings s("WingClient", "WingClient"); QStringList l = s.value("servers").toStringList();
        l.removeAll(servers_->currentItem()->data(Qt::UserRole).toString()); s.setValue("servers", l); reloadServers();
    });
    servers_->addAction(del);
    connect(servers_, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) { play(it->data(Qt::UserRole).toString()); });
    auto *add = new QPushButton("＋  SERVER HINZUFÜGEN"); connect(add, &QPushButton::clicked, this, &MainWindow::addServer);
    right->addWidget(newsH); right->addWidget(news); right->addSpacing(10); right->addWidget(qjH); right->addWidget(servers_, 1); right->addWidget(add);
    h->addWidget(panel);
    return w;
}

QWidget *MainWindow::buildProfilesPage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(30, 24, 30, 24); h->setSpacing(20);
    auto *l = new QVBoxLayout;
    auto *hd = new QLabel("PROFILES"); hd->setObjectName("h");
    list_ = new QListWidget; list_->setFixedWidth(260);
    auto *nb = new QPushButton("＋ Neue Instanz"); connect(nb, &QPushButton::clicked, this, &MainWindow::newInstance);
    l->addWidget(hd); l->addWidget(list_, 1); l->addWidget(nb);
    h->addLayout(l);
    auto *r = new QVBoxLayout;
    profTitle_ = new QLabel("Keine Instanz gewählt"); profTitle_->setObjectName("brand");
    version_ = new QComboBox; version_->setEditable(true);
    ram_ = new QSpinBox; ram_->setRange(512, 65536); ram_->setSingleStep(512); ram_->setSuffix(" MB");
    java_ = new QLineEdit; java_->setPlaceholderText("automatisch suchen (z. B. /usr/lib/jvm/java-21-openjdk/bin/java)");
    jvm_ = new QLineEdit; jvm_->setPlaceholderText("zusätzliche JVM-Argumente");
    auto *form = new QFormLayout; form->setLabelAlignment(Qt::AlignLeft);
    form->addRow("Minecraft-Version", version_); form->addRow("Arbeitsspeicher", ram_); form->addRow("Java", java_); form->addRow("JVM-Argumente", jvm_);
    save_ = new QPushButton("Speichern"); del_ = new QPushButton("Löschen");
    auto *bl = new QHBoxLayout; bl->addWidget(save_); bl->addWidget(del_); bl->addStretch();
    r->addWidget(profTitle_); r->addSpacing(10); r->addLayout(form); r->addLayout(bl); r->addStretch();
    h->addLayout(r, 1);
    connect(list_, &QListWidget::currentRowChanged, this, &MainWindow::onSelect);
    connect(save_, &QPushButton::clicked, this, &MainWindow::saveInstance);
    connect(del_, &QPushButton::clicked, this, &MainWindow::deleteInstance);
    return w;
}

QWidget *MainWindow::buildModsPage() {
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w); v->setContentsMargins(30, 24, 30, 24);
    auto *hd = new QLabel("MODS DER AKTIVEN INSTANZ"); hd->setObjectName("h");
    mods_ = new QListWidget;
    auto *open = new QPushButton("Mods-Ordner öffnen");
    connect(open, &QPushButton::clicked, this, [this] {
        Instance i = selectedForPlay(); if (i.name.isEmpty()) return;
        QString d = i.dir() + "/minecraft/mods"; QDir().mkpath(d); QDesktopServices::openUrl(QUrl::fromLocalFile(d));
    });
    auto *hint = new QLabel("Lege Fabric-Mods (.jar) in den Ordner. Fabric-Installation und Mod-Download folgen.");
    hint->setStyleSheet("color:#7f94cf;");
    v->addWidget(hd); v->addWidget(mods_, 1); v->addWidget(hint); v->addWidget(open, 0, Qt::AlignLeft);
    return w;
}

QWidget *MainWindow::buildPlaceholder(const QString &title, const QString &text) {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(30, 24, 30, 24);
    auto *h = new QLabel(title); h->setObjectName("brand");
    auto *t = new QLabel(text); t->setObjectName("card"); t->setWordWrap(true);
    v->addWidget(h); v->addWidget(t); v->addStretch();
    return w;
}

QWidget *MainWindow::buildSettingsPage() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(30, 24, 30, 24);
    auto *h = new QLabel("SETTINGS"); h->setObjectName("brand");
    auto *id = new QLineEdit(Auth::clientId()); id->setPlaceholderText("Azure Application-(client)-ID");
    connect(id, &QLineEdit::editingFinished, this, [id] { Auth::setClientId(id->text()); });
    auto *form = new QFormLayout; form->addRow("Azure-Client-ID", id);
    auto *info = new QLabel("App-Registrierung: „Nur persönliche Microsoft-Konten“, „Öffentliche Clientflows zulassen“ = Ja.\nDaten liegen in ~/.local/share/wingclient");
    info->setStyleSheet("color:#7f94cf;");
    v->addWidget(h); v->addSpacing(10); v->addLayout(form); v->addWidget(info); v->addStretch();
    return w;
}

QWidget *MainWindow::buildLogPage() {
    auto *w = new QWidget; auto *v = new QVBoxLayout(w); v->setContentsMargins(30, 24, 30, 24);
    auto *h = new QLabel("LOG"); h->setObjectName("brand");
    log_ = new QPlainTextEdit; log_->setReadOnly(true); log_->setMaximumBlockCount(4000);
    v->addWidget(h); v->addWidget(log_, 1);
    return w;
}

// ------------------------------------------------------------------ Logik
void MainWindow::showPage(int i) {
    stack_->setCurrentIndex(i);
    for (int k = 0; k < nav_.size(); ++k) nav_[k]->setChecked(k == i);
    if (i == 2) refreshMods();
}

void MainWindow::appendLog(const QString &s) { log_->appendPlainText(s); }

void MainWindow::reloadInstances(const QString &select) {
    list_->blockSignals(true);
    list_->clear();
    const QList<Instance> all = Instance::loadAll();
    for (const Instance &i : all) list_->addItem(i.name);
    list_->blockSignals(false);
    QString want = select.isEmpty() ? active_ : select;
    int row = 0;
    for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == want) row = r;
    if (list_->count()) list_->setCurrentRow(row);
    active_ = list_->count() ? list_->item(row)->text() : QString();
    onSelect();
    refreshTop();
}

void MainWindow::reloadServers() {
    servers_->clear();
    for (const QString &s : QSettings("WingClient", "WingClient").value("servers").toStringList()) {
        auto *it = new QListWidgetItem(serverIcon(), s); it->setData(Qt::UserRole, s); servers_->addItem(it);
    }
}

void MainWindow::addServer() {
    bool ok = false;
    QString s = QInputDialog::getText(this, "Server hinzufügen", "Adresse (z. B. play.example.net oder host:25565):", QLineEdit::Normal, {}, &ok).trimmed();
    if (!ok || s.isEmpty()) return;
    QSettings st("WingClient", "WingClient"); QStringList l = st.value("servers").toStringList();
    if (!l.contains(s)) l << s;
    st.setValue("servers", l); reloadServers();
}

Instance MainWindow::current() const {
    Instance i;
    if (!list_->currentItem()) return i;
    i.name = list_->currentItem()->text();
    i.mcVersion = version_->currentText().trimmed();
    i.ramMb = ram_->value(); i.javaPath = java_->text().trimmed(); i.jvmArgs = jvm_->text().trimmed();
    return i;
}

Instance MainWindow::selectedForPlay() const {
    for (const Instance &i : Instance::loadAll()) if (i.name == active_) return i;
    return Instance();
}

void MainWindow::onSelect() {
    bool has = list_->currentItem();
    for (QWidget *x : {(QWidget *)version_, (QWidget *)ram_, (QWidget *)java_, (QWidget *)jvm_, (QWidget *)save_, (QWidget *)del_}) x->setEnabled(has && !busy_);
    if (!has) { profTitle_->setText("Keine Instanz gewählt"); return; }
    active_ = list_->currentItem()->text();
    for (const Instance &i : Instance::loadAll()) {
        if (i.name != active_) continue;
        profTitle_->setText(i.name.toUpper());
        version_->setCurrentText(i.mcVersion); ram_->setValue(i.ramMb); java_->setText(i.javaPath); jvm_->setText(i.jvmArgs);
    }
    refreshTop();
}

void MainWindow::refreshTop() {
    Instance i = selectedForPlay();
    bool in = !acc_.refreshToken.isEmpty();
    QString nm = in ? acc_.name : qEnvironmentVariable("USER", "Player");
    nameLbl_->setText("⚡ " + nm);
    acctBtn_->setText(in ? "      " + acc_.name.toUpper() + "  ▾" : "      OFFLINE  ▾");
    instBtn_->setText(i.name.isEmpty() ? "NO INSTANCES" : i.name.toUpper() + "  ▾");
    instLbl_->setText(i.name.isEmpty() ? "LEGE UNTER PROFILES EINE INSTANZ AN" : i.name.toUpper());
    launchSub_->setText(i.name.isEmpty() ? "KEINE INSTANZ" : "MC " + i.mcVersion + (in ? "" : "  ·  OFFLINE"));
    int n = Instance::loadAll().size();
    subLbl_->setText(QString("■ %1 INSTANZ%2").arg(n).arg(n == 1 ? "" : "EN"));
    launch_->setEnabled(!i.name.isEmpty() && !busy_);
    arrow_->setEnabled(!busy_);
}

void MainWindow::refreshMods() {
    mods_->clear();
    Instance i = selectedForPlay();
    if (i.name.isEmpty()) return;
    for (const QString &f : QDir(i.dir() + "/minecraft/mods").entryList({"*.jar"}, QDir::Files)) mods_->addItem(f);
    if (!mods_->count()) mods_->addItem("(keine Mods installiert)");
}

void MainWindow::loadSkin() {
    QString who = acc_.uuid.isEmpty() ? "MHF_Steve" : acc_.uuid;
    auto fetch = [this](const QString &url, std::function<void(const QPixmap &)> done) {
        QNetworkReply *r = nam_->get(QNetworkRequest(QUrl(url)));
        connect(r, &QNetworkReply::finished, this, [r, done] {
            QPixmap pm; if (r->error() == QNetworkReply::NoError) pm.loadFromData(r->readAll());
            r->deleteLater(); if (!pm.isNull()) done(pm);
        });
    };
    fetch("https://mc-heads.net/body/" + who + "/400", [this](const QPixmap &pm) { skin_->pix = pm; skin_->update(); });
    fetch("https://mc-heads.net/avatar/" + who + "/64", [this](const QPixmap &pm) { avatar_->setPixmap(pm.scaled(26, 26, Qt::KeepAspectRatio, Qt::FastTransformation)); });
}

void MainWindow::instanceMenu() {
    QMenu m(this);
    for (const Instance &i : Instance::loadAll()) {
        QAction *a = m.addAction(i.name + "   (" + i.mcVersion + ")");
        connect(a, &QAction::triggered, this, [this, n = i.name] {
            for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == n) list_->setCurrentRow(r);
        });
    }
    if (m.isEmpty()) m.addAction("Keine Instanzen")->setEnabled(false);
    m.addSeparator();
    connect(m.addAction("＋ Neue Instanz …"), &QAction::triggered, this, &MainWindow::newInstance);
    m.exec(QCursor::pos());
}

void MainWindow::accountMenu() {
    QMenu m(this);
    if (!acc_.refreshToken.isEmpty()) {
        connect(m.addAction("Abmelden"), &QAction::triggered, this, [this] { Auth::forget(); acc_ = Account(); refreshTop(); loadSkin(); });
    } else {
        connect(m.addAction("Mit Microsoft anmelden"), &QAction::triggered, this, [this] {
            if (Auth::clientId().isEmpty()) { setClientId(); if (Auth::clientId().isEmpty()) return; }
            setBusy(true);
            appendLog("Starte Microsoft-Anmeldung …");
            QThread *t = QThread::create([this] {
                Account a; QString err;
                bool ok = Auth::login(a, err, [this](QString code, QString uri) {
                    QMetaObject::invokeMethod(this, [this, code, uri] {
                        QGuiApplication::clipboard()->setText(code);
                        appendLog("Gehe auf " + uri + " und gib den Code ein: " + code + "  (in der Zwischenablage)");
                        QMessageBox::information(this, "Microsoft-Login", "Gib auf der geöffneten Seite diesen Code ein:\n\n" + code + "\n\n(Code ist in der Zwischenablage)");
                        QDesktopServices::openUrl(QUrl(uri));
                    });
                });
                QMetaObject::invokeMethod(this, [this, a, ok, err] {
                    if (ok) { acc_ = a; appendLog("Angemeldet als " + a.name); } else appendLog("Login fehlgeschlagen: " + err);
                    setBusy(false); refreshTop(); loadSkin();
                    if (!ok) QMessageBox::warning(this, "Login", err);
                });
            });
            connect(t, &QThread::finished, t, &QObject::deleteLater);
            t->start();
        });
    }
    connect(m.addAction("Client-ID …"), &QAction::triggered, this, &MainWindow::setClientId);
    m.exec(QCursor::pos());
}

void MainWindow::setClientId() {
    bool ok = false;
    QString id = QInputDialog::getText(this, "Azure-Client-ID", "Application-(client)-ID deiner Azure-App:", QLineEdit::Normal, Auth::clientId(), &ok);
    if (ok) Auth::setClientId(id);
}

void MainWindow::newInstance() {
    bool ok = false;
    QString n = QInputDialog::getText(this, "Neue Instanz", "Name:", QLineEdit::Normal, "Meine Instanz", &ok).trimmed();
    if (!ok || n.isEmpty()) return;
    n.replace(QRegularExpression("[/\\\\:*?\"<>|]"), "_");
    Instance i; i.name = n;
    if (!version_->currentText().isEmpty()) i.mcVersion = version_->currentText();
    i.save();
    reloadInstances(n);
}

void MainWindow::saveInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    i.save(); appendLog("Gespeichert: " + i.name); refreshTop();
}

void MainWindow::deleteInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    if (QMessageBox::question(this, "Löschen", "Instanz „" + i.name + "“ inkl. Welten wirklich löschen?") != QMessageBox::Yes) return;
    i.remove(); active_.clear(); reloadInstances();
}

void MainWindow::setBusy(bool b) { busy_ = b; bar_->setVisible(b); onSelect(); refreshTop(); }

void MainWindow::play(const QString &quickJoin) {
    Instance inst = selectedForPlay();
    if (inst.name.isEmpty() || busy_) return;
    setBusy(true);
    bar_->setRange(0, 0);
    auto *launcher = new Launcher;
    connect(launcher, &Launcher::log, this, &MainWindow::appendLog);
    connect(launcher, &Launcher::progress, this, [this](int d, int t) { bar_->setRange(0, t); bar_->setValue(d); });
    Account acc = acc_;
    QThread *t = QThread::create([this, launcher, inst, acc, quickJoin]() mutable {
        QString err;
        if (!acc.refreshToken.isEmpty() && !Auth::refresh(acc, err)) {
            QMetaObject::invokeMethod(this, [this, err] { appendLog("Anmeldung: " + err + " – starte offline."); });
            acc.mcToken.clear();
        }
        bool ok = launcher->run(inst, acc, err, quickJoin);
        QMetaObject::invokeMethod(this, [this, ok, err, launcher] {
            appendLog(ok ? "Spiel beendet." : "Fehler: " + err);
            if (!ok) showPage(6);
            launcher->deleteLater();
            setBusy(false);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}
