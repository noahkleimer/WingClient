#include "MainWindow.h"
#include "Launcher.h"
#include "Paths.h"
#include "Sys.h"
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QFrame>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QStackedWidget>
#include <QInputDialog>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMenu>
#include <QAction>
#include <QCursor>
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
#include <QPainterPath>
#include <QStyle>
#include <QMouseEvent>
#include <QDir>
#include <functional>

// ------------------------------------------------------------------ Icons (einfarbige Linien-Icons)
// kind: 0 Start, 1 Instanzen, 2 Mods, 3 Log, 4 Einstellungen, 5 Konto
static QIcon lineIcon(int kind) {
    auto make = [kind](const QColor &c) {
        QPixmap pm(48, 48); pm.setDevicePixelRatio(2); pm.fill(Qt::transparent);   // 24x24 logische Pixel
        QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
        switch (kind) {
        case 0: {
            QPainterPath h;
            h.moveTo(3.5, 11); h.lineTo(12, 3.5); h.lineTo(20.5, 11);
            h.moveTo(5.5, 9.5); h.lineTo(5.5, 20.5); h.lineTo(18.5, 20.5); h.lineTo(18.5, 9.5);
            h.moveTo(10, 20.5); h.lineTo(10, 14.5); h.lineTo(14, 14.5); h.lineTo(14, 20.5);
            p.drawPath(h); break; }
        case 1:
            for (int i = 0; i < 4; ++i) p.drawRoundedRect(QRectF(3.5 + (i % 2) * 9.5, 3.5 + (i / 2) * 9.5, 7.5, 7.5), 1.5, 1.5);
            break;
        case 2: {
            QPainterPath b;
            b.moveTo(12, 3); b.lineTo(20.5, 7.5); b.lineTo(20.5, 16.5); b.lineTo(12, 21); b.lineTo(3.5, 16.5); b.lineTo(3.5, 7.5); b.closeSubpath();
            b.moveTo(3.5, 7.5); b.lineTo(12, 12); b.lineTo(20.5, 7.5); b.moveTo(12, 12); b.lineTo(12, 21);
            p.drawPath(b); break; }
        case 3:
            p.drawRoundedRect(QRectF(4.5, 3.5, 15, 17), 2, 2);
            p.drawLine(QPointF(8, 8.5), QPointF(16, 8.5)); p.drawLine(QPointF(8, 12), QPointF(16, 12)); p.drawLine(QPointF(8, 15.5), QPointF(13, 15.5));
            break;
        case 4:
            p.drawEllipse(QPointF(12, 12), 3, 3); p.drawEllipse(QPointF(12, 12), 7.2, 7.2);
            for (int i = 0; i < 8; ++i) { p.save(); p.translate(12, 12); p.rotate(i * 45); p.drawLine(QPointF(0, -7.2), QPointF(0, -10)); p.restore(); }
            break;
        default: {
            p.drawEllipse(QPointF(12, 8), 4, 4);
            QPainterPath s; s.moveTo(4.5, 21); s.cubicTo(4.5, 15.5, 8, 14, 12, 14); s.cubicTo(16, 14, 19.5, 15.5, 19.5, 21);
            p.drawPath(s); break; }
        }
        p.end();
        return pm;
    };
    QIcon ic;
    ic.addPixmap(make(QColor("#8b929c")), QIcon::Normal, QIcon::Off);
    ic.addPixmap(make(QColor("#e6e8eb")), QIcon::Active, QIcon::Off);
    ic.addPixmap(make(QColor("#ffffff")), QIcon::Normal, QIcon::On);
    ic.addPixmap(make(QColor("#ffffff")), QIcon::Active, QIcon::On);
    return ic;
}

// Kleines Logo oben in der Seitenleiste: "W" auf gruenem Quadrat
class LogoMark : public QWidget {
public:
    LogoMark() { setFixedSize(36, 36); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen); p.setBrush(QColor("#30b45c")); p.drawRoundedRect(rect(), 8, 8);
        p.setPen(QPen(QColor("#07140c"), 3.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); p.setBrush(Qt::NoBrush);
        QPainterPath w; w.moveTo(8.5, 11); w.lineTo(13.5, 25.5); w.lineTo(18, 15); w.lineTo(22.5, 25.5); w.lineTo(27.5, 11);
        p.drawPath(w);
    }
};

// ------------------------------------------------------------------ Skin-Anzeige (neutrale Silhouette bis der Skin geladen ist)
class SkinView : public QWidget {
public:
    QPixmap pix;
    SkinView() { setMinimumSize(200, 300); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (pix.isNull()) {   // neutrale Silhouette (Gliedmassen liegen dicht beieinander)
            p.setRenderHint(QPainter::Antialiasing);
            const int u = qMin(width() / 8, height() / 16);
            const int x = (width() - 8 * u) / 2, y = (height() - 16 * u) / 2;
            p.setPen(Qt::NoPen);
            auto part = [&](int px, int py, int pw, int ph, const char *c) {
                p.setBrush(QColor(c)); p.drawRoundedRect(QRect(x + px * u + 1, y + py * u + 1, pw * u - 2, ph * u - 2), 4, 4);
            };
            part(2, 0, 4, 4, "#2f343b");
            part(2, 4, 4, 6, "#262a31"); part(0, 4, 2, 6, "#2a2e35"); part(6, 4, 2, 6, "#2a2e35");
            part(2, 10, 2, 6, "#22252b"); part(4, 10, 2, 6, "#22252b");
            return;
        }
        QPixmap s = pix.scaled(size(), Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap((width() - s.width()) / 2, (height() - s.height()) / 2, s);
    }
};

// ------------------------------------------------------------------ Instanz-Karte
class Card : public QFrame {
public:
    std::function<void()> onClick, onDouble;
    Card() { setObjectName("icard"); setCursor(Qt::PointingHandCursor); }
    void setSelected(bool s) { setProperty("sel", s); style()->unpolish(this); style()->polish(this); }
protected:
    void mousePressEvent(QMouseEvent *) override { if (onClick) onClick(); }
    void mouseDoubleClickEvent(QMouseEvent *) override { if (onDouble) onDouble(); }
};

// Quadratisches Instanz-Icon: Farbe aus dem Namen, Anfangsbuchstabe
static QPixmap instanceIcon(const QString &name, int size) {
    static const char *pal[] = {"#3b7de0", "#1f9d8b", "#c07a2c", "#c2523f", "#6f8f2f", "#5f6b7a", "#2f9e57", "#b0538a"};
    QPixmap pm(size * 2, size * 2); pm.setDevicePixelRatio(2); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen); p.setBrush(QColor(pal[qHash(name) % 8]));
    p.drawRoundedRect(QRectF(0, 0, size, size), size * 0.18, size * 0.18);
    QFont f; f.setPixelSize(int(size * 0.46)); f.setBold(true); p.setFont(f); p.setPen(Qt::white);
    p.drawText(QRectF(0, 0, size, size), Qt::AlignCenter, name.left(1).toUpper());
    p.end();
    return pm;
}

static QIcon serverIcon() {
    QPixmap pm(56, 56); pm.setDevicePixelRatio(2); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing); p.setPen(Qt::NoPen);
    p.setBrush(QColor("#2f343b")); p.drawRoundedRect(QRectF(2, 3, 24, 10), 3, 3); p.drawRoundedRect(QRectF(2, 15, 24, 10), 3, 3);
    p.setBrush(QColor("#30b45c")); p.drawEllipse(QPointF(7, 8), 1.6, 1.6); p.drawEllipse(QPointF(7, 20), 1.6, 1.6);
    p.end();
    return QIcon(pm);
}

// ------------------------------------------------------------------ Stylesheet (flach, eine Akzentfarbe)
static const char *kStyle = R"(
* { color:#e6e8eb; font-size:13px; }
QMainWindow, QWidget#root { background:#16181c; }
QDialog, QMessageBox, QInputDialog { background:#1b1e24; }
QToolTip { background:#262a31; color:#e6e8eb; border:1px solid #3a3f47; padding:4px 6px; }
QFrame#sidebar { background:#101215; border:none; border-right:1px solid #24272d; }
QFrame#bottom { background:#101215; border:none; border-top:1px solid #24272d; }
QFrame#card { background:#1c1f25; border:1px solid #2a2e35; border-radius:8px; }
QFrame#icard { background:#1c1f25; border:1px solid #2a2e35; border-radius:8px; }
QFrame#icard:hover { background:#22262d; border:1px solid #3a3f47; }
QFrame#icard[sel="true"] { background:#1d2822; border:1px solid #30b45c; }
QLabel { background:transparent; border:none; }
QLabel#h1 { font-size:22px; font-weight:600; }
QLabel#h2 { font-size:15px; font-weight:600; }
QLabel#h3 { font-size:14px; font-weight:600; }
QLabel#muted { color:#8b929c; }
QToolButton#nav { background:transparent; border:none; border-radius:8px; }
QToolButton#nav:hover { background:#1c1f25; }
QToolButton#nav:checked { background:#262a31; }
QToolButton#avatar { background:#1c1f25; border:1px solid #2f343b; border-radius:8px; }
QToolButton#avatar:hover { border:1px solid #4a505a; }
QPushButton { background:#262a31; border:1px solid #343940; border-radius:6px; padding:7px 14px; }
QPushButton:hover { background:#2e333b; }
QPushButton:pressed { background:#22262d; }
QPushButton:disabled { color:#626972; background:#1e2127; border-color:#2a2e35; }
QPushButton#primary { background:#30b45c; border:1px solid #30b45c; color:#07140c; font-weight:600; font-size:14px; }
QPushButton#primary:hover { background:#3ac367; }
QPushButton#primary:pressed { background:#2a9f52; }
QPushButton#primary:disabled { background:#25382c; border-color:#25382c; color:#6e8776; }
QPushButton#ghost { background:transparent; border:1px solid transparent; color:#8b929c; padding:6px 10px; }
QPushButton#ghost:hover { background:#1c1f25; color:#e6e8eb; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit { background:#101215; border:1px solid #30353c; border-radius:6px; padding:6px 8px; selection-background-color:#30b45c; selection-color:#07140c; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QPlainTextEdit:focus { border:1px solid #30b45c; }
QListWidget { background:transparent; border:none; outline:0; }
QListWidget::item { padding:8px; border-radius:6px; }
QListWidget::item:hover { background:#22262d; }
QListWidget::item:selected { background:#262a31; color:#ffffff; }
QProgressBar { background:#262a31; border:none; border-radius:2px; max-height:4px; min-height:4px; }
QProgressBar::chunk { background:#30b45c; border-radius:2px; }
QMenu { background:#1c1f25; border:1px solid #343940; border-radius:6px; padding:4px; }
QMenu::item { padding:7px 22px; border-radius:4px; }
QMenu::item:selected { background:#2a2f37; }
QScrollArea { background:transparent; border:none; }
QScrollArea > QWidget > QWidget { background:transparent; }
QScrollBar:vertical { background:transparent; width:10px; margin:0; }
QScrollBar::handle:vertical { background:#2f343b; border-radius:5px; min-height:24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
)";

static QFrame *card() { auto *f = new QFrame; f->setObjectName("card"); return f; }
static QLabel *label(const QString &t, const char *obj = nullptr) { auto *l = new QLabel(t); if (obj) l->setObjectName(obj); return l; }

// ------------------------------------------------------------------ Aufbau
MainWindow::MainWindow() {
    setWindowTitle(QString("WingClient %1").arg(WING_VERSION));
    resize(1120, 720);
    setMinimumSize(940, 600);
    setStyleSheet(kStyle);
    nam_ = new QNetworkAccessManager(this);

    auto *rootW = new QWidget; rootW->setObjectName("root");
    auto *root = new QHBoxLayout(rootW); root->setContentsMargins(0, 0, 0, 0); root->setSpacing(0);

    // Seitenleiste
    auto *side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(68);
    auto *sl = new QVBoxLayout(side); sl->setContentsMargins(10, 14, 10, 12); sl->setSpacing(6);
    sl->addWidget(new LogoMark, 0, Qt::AlignHCenter); sl->addSpacing(12);
    const char *tips[] = {"Start", "Instanzen", "Mods", "Log", "Einstellungen"};
    for (int i = 0; i < 5; ++i) {
        auto *b = new QToolButton; b->setObjectName("nav"); b->setCheckable(true); b->setIcon(lineIcon(i)); b->setIconSize(QSize(24, 24));
        b->setFixedSize(48, 48); b->setToolTip(tips[i]); b->setCursor(Qt::PointingHandCursor);
        connect(b, &QToolButton::clicked, this, [this, i] { showPage(i); });
        if (i == 3) sl->addStretch();
        nav_ << b; sl->addWidget(b, 0, Qt::AlignHCenter);
    }
    sl->addSpacing(8);
    avatar_ = new QToolButton; avatar_->setObjectName("avatar"); avatar_->setFixedSize(44, 44); avatar_->setIconSize(QSize(32, 32));
    avatar_->setIcon(lineIcon(5)); avatar_->setToolTip("Konto"); avatar_->setCursor(Qt::PointingHandCursor);
    connect(avatar_, &QToolButton::clicked, this, &MainWindow::accountMenu);
    sl->addWidget(avatar_, 0, Qt::AlignHCenter);
    root->addWidget(side);

    // Inhalt + untere Leiste
    auto *col = new QVBoxLayout; col->setContentsMargins(0, 0, 0, 0); col->setSpacing(0);
    stack_ = new QStackedWidget;
    stack_->addWidget(buildHomePage());
    stack_->addWidget(buildInstancesPage());
    stack_->addWidget(buildModsPage());
    stack_->addWidget(buildLogPage());
    stack_->addWidget(buildSettingsPage());
    col->addWidget(stack_, 1);
    col->addWidget(buildBottomBar());
    root->addLayout(col, 1);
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

QWidget *MainWindow::buildHomePage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(28, 24, 28, 20); h->setSpacing(24);

    auto *left = new QVBoxLayout; left->setSpacing(10);
    welcome_ = label("", "h1"); welcomeSub_ = label("", "muted");
    left->addWidget(welcome_); left->addWidget(welcomeSub_); left->addSpacing(14);

    auto *ih = new QHBoxLayout;
    ih->addWidget(label("Instanzen", "h2")); ih->addStretch();
    auto *newBtn = new QPushButton("Neue Instanz"); connect(newBtn, &QPushButton::clicked, this, &MainWindow::newInstance);
    ih->addWidget(newBtn);
    left->addLayout(ih);

    cardScroll_ = new QScrollArea; cardScroll_->setWidgetResizable(true); cardScroll_->setFrameShape(QFrame::NoFrame);
    cardScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *host = new QWidget; grid_ = new QGridLayout(host); grid_->setContentsMargins(0, 0, 0, 0); grid_->setSpacing(10);
    cardScroll_->setWidget(host);
    left->addWidget(cardScroll_, 0);

    left->addSpacing(8);
    auto *qh = new QHBoxLayout;
    qh->addWidget(label("Quick Join", "h2")); qh->addStretch();
    auto *add = new QPushButton("Server hinzufügen"); connect(add, &QPushButton::clicked, this, &MainWindow::addServer);
    qh->addWidget(add);
    left->addLayout(qh);
    auto *sc = card(); auto *sv = new QVBoxLayout(sc); sv->setContentsMargins(8, 8, 8, 8); sv->setSpacing(4);
    servers_ = new QListWidget; servers_->setContextMenuPolicy(Qt::ActionsContextMenu); servers_->setIconSize(QSize(26, 26));
    auto *del = new QAction("Server entfernen", servers_);
    connect(del, &QAction::triggered, this, [this] {
        if (!servers_->currentItem()) return;
        QSettings s("WingClient", "WingClient"); QStringList l = s.value("servers").toStringList();
        l.removeAll(servers_->currentItem()->data(Qt::UserRole).toString()); s.setValue("servers", l); reloadServers();
    });
    servers_->addAction(del);
    connect(servers_, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) { play(it->data(Qt::UserRole).toString()); });
    serversHint_ = label("", "muted"); serversHint_->setContentsMargins(8, 0, 0, 4);
    sv->addWidget(servers_, 1); sv->addWidget(serversHint_);
    sc->setMinimumHeight(170);
    left->addWidget(sc, 1);
    h->addLayout(left, 1);

    // rechts: Konto-Karte mit Skin
    auto *panel = card(); panel->setFixedWidth(260);
    auto *pv = new QVBoxLayout(panel); pv->setContentsMargins(16, 16, 16, 16); pv->setSpacing(8);
    skin_ = new SkinView;
    nameLbl_ = label("", "h2"); nameLbl_->setAlignment(Qt::AlignCenter);
    statusLbl_ = label("", "muted"); statusLbl_->setAlignment(Qt::AlignCenter);
    loginBtn_ = new QPushButton;
    connect(loginBtn_, &QPushButton::clicked, this, [this] { if (!acc_.refreshToken.isEmpty()) doLogout(); else doLogin(); });
    pv->addWidget(skin_, 1); pv->addWidget(nameLbl_); pv->addWidget(statusLbl_); pv->addSpacing(4); pv->addWidget(loginBtn_);
    h->addWidget(panel);
    return w;
}

QWidget *MainWindow::buildInstancesPage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(28, 24, 28, 20); h->setSpacing(16);
    auto *lc = card(); lc->setFixedWidth(280);
    auto *lv = new QVBoxLayout(lc); lv->setContentsMargins(10, 12, 10, 12); lv->setSpacing(8);
    list_ = new QListWidget;
    auto *nb = new QPushButton("Neue Instanz"); connect(nb, &QPushButton::clicked, this, &MainWindow::newInstance);
    lv->addWidget(label("Instanzen", "h2")); lv->addWidget(list_, 1); lv->addWidget(nb);
    h->addWidget(lc);

    auto *rc = card();
    auto *r = new QVBoxLayout(rc); r->setContentsMargins(22, 20, 22, 20); r->setSpacing(14);
    profTitle_ = label("Keine Instanz gewählt", "h1");
    version_ = new QComboBox; version_->setEditable(true);
    ram_ = new QSpinBox; ram_->setRange(512, 65536); ram_->setSingleStep(512); ram_->setSuffix(" MB");
    java_ = new QLineEdit; java_->setPlaceholderText("automatisch suchen  (z. B. /usr/lib/jvm/java-21-openjdk/bin/java)");
    jvm_ = new QLineEdit; jvm_->setPlaceholderText("zusätzliche JVM-Argumente");
    auto *form = new QFormLayout; form->setVerticalSpacing(12); form->setLabelAlignment(Qt::AlignLeft);
    form->addRow("Minecraft-Version", version_); form->addRow("Arbeitsspeicher", ram_); form->addRow("Java", java_); form->addRow("JVM-Argumente", jvm_);
    save_ = new QPushButton("Speichern"); del_ = new QPushButton("Löschen"); folder_ = new QPushButton("Ordner öffnen");
    auto *bl = new QHBoxLayout; bl->addWidget(save_); bl->addWidget(folder_); bl->addStretch(); bl->addWidget(del_);
    r->addWidget(profTitle_); r->addLayout(form); r->addLayout(bl); r->addStretch();
    h->addWidget(rc, 1);

    connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0 && list_->item(row)) setActive(list_->item(row)->text());
    });
    connect(save_, &QPushButton::clicked, this, &MainWindow::saveInstance);
    connect(del_, &QPushButton::clicked, this, &MainWindow::deleteInstance);
    connect(folder_, &QPushButton::clicked, this, [this] {
        Instance i = activeInstance(); if (i.name.isEmpty()) return;
        Sys::open(QUrl::fromLocalFile(i.dir() + "/minecraft"));
    });
    return w;
}

QWidget *MainWindow::buildModsPage() {
    auto *w = new QWidget;
    auto *h = new QVBoxLayout(w); h->setContentsMargins(28, 24, 28, 20); h->setSpacing(12);
    h->addWidget(label("Mods", "h1"));
    auto *c = card(); auto *v = new QVBoxLayout(c); v->setContentsMargins(12, 12, 12, 12); v->setSpacing(10);
    mods_ = new QListWidget;
    auto *hint = label("Lege Fabric-Mods (.jar) in den Mods-Ordner der aktiven Instanz. Fabric-Installation und Mod-Download folgen.", "muted");
    hint->setWordWrap(true);
    auto *open = new QPushButton("Mods-Ordner öffnen");
    connect(open, &QPushButton::clicked, this, [this] {
        Instance i = activeInstance(); if (i.name.isEmpty()) return;
        QString d = i.dir() + "/minecraft/mods"; QDir().mkpath(d); Sys::open(QUrl::fromLocalFile(d));
    });
    v->addWidget(mods_, 1); v->addWidget(hint); v->addWidget(open, 0, Qt::AlignLeft);
    h->addWidget(c, 1);
    return w;
}

QWidget *MainWindow::buildLogPage() {
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w); v->setContentsMargins(28, 24, 28, 20); v->setSpacing(12);
    v->addWidget(label("Log", "h1"));
    log_ = new QPlainTextEdit; log_->setReadOnly(true); log_->setMaximumBlockCount(4000);
    QFont mono("monospace"); mono.setStyleHint(QFont::Monospace); mono.setPixelSize(12); log_->setFont(mono);
    v->addWidget(log_, 1);
    return w;
}

QWidget *MainWindow::buildSettingsPage() {
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w); v->setContentsMargins(28, 24, 28, 20); v->setSpacing(14);
    v->addWidget(label("Einstellungen", "h1"));

    auto *c1 = card(); auto *l1 = new QVBoxLayout(c1); l1->setContentsMargins(18, 16, 18, 16); l1->setSpacing(10);
    l1->addWidget(label("Microsoft-Anmeldung", "h2"));
    auto *id = new QLineEdit(Auth::clientId()); id->setPlaceholderText("Azure Application-(client)-ID");
    connect(id, &QLineEdit::editingFinished, this, [id] { Auth::setClientId(id->text()); });
    auto *form = new QFormLayout; form->addRow("Client-ID", id);
    auto *info = label("App-Registrierung in Entra: „Nur persönliche Microsoft-Konten“, „Öffentliche Clientflows zulassen“ = Ja.", "muted");
    info->setWordWrap(true);
    l1->addLayout(form); l1->addWidget(info);
    v->addWidget(c1);

    auto *c2 = card(); auto *l2 = new QVBoxLayout(c2); l2->setContentsMargins(18, 16, 18, 16); l2->setSpacing(10);
    l2->addWidget(label("Daten", "h2"));
    auto *path = label(wingDir(), "muted"); path->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *open = new QPushButton("Ordner öffnen");
    connect(open, &QPushButton::clicked, this, [] { Sys::open(QUrl::fromLocalFile(wingDir())); });
    l2->addWidget(path); l2->addWidget(open, 0, Qt::AlignLeft);
    v->addWidget(c2);
    v->addStretch();
    v->addWidget(label(QString("WingClient %1").arg(WING_VERSION), "muted"));
    return w;
}

QWidget *MainWindow::buildBottomBar() {
    auto *bar = new QFrame; bar->setObjectName("bottom"); bar->setFixedHeight(76);
    auto *h = new QHBoxLayout(bar); h->setContentsMargins(20, 0, 20, 0); h->setSpacing(14);
    bIcon_ = new QLabel; bIcon_->setFixedSize(44, 44);
    auto *tv = new QVBoxLayout; tv->setSpacing(1);
    bName_ = label("", "h3"); bMeta_ = label("", "muted");
    tv->addStretch(); tv->addWidget(bName_); tv->addWidget(bMeta_); tv->addStretch();
    bSwitch_ = new QPushButton("Wechseln"); bSwitch_->setObjectName("ghost"); bSwitch_->setCursor(Qt::PointingHandCursor);
    connect(bSwitch_, &QPushButton::clicked, this, [this] {
        QMenu m(this);
        for (const Instance &i : Instance::loadAll()) {
            QAction *a = m.addAction(i.name + "   " + i.mcVersion);
            a->setCheckable(true); a->setChecked(i.name == active_);
            connect(a, &QAction::triggered, this, [this, n = i.name] { setActive(n); });
        }
        if (m.isEmpty()) m.addAction("Keine Instanzen")->setEnabled(false);
        m.exec(bSwitch_->mapToGlobal(QPoint(0, -m.sizeHint().height() - 4)));
    });
    h->addWidget(bIcon_); h->addLayout(tv); h->addWidget(bSwitch_);
    h->addStretch(1);
    auto *sv = new QVBoxLayout; sv->setSpacing(6);
    bStatus_ = label("", "muted"); bStatus_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    bar_ = new QProgressBar; bar_->setFixedWidth(260); bar_->setTextVisible(false);
    sv->addStretch(); sv->addWidget(bStatus_); sv->addWidget(bar_); sv->addStretch();
    bStatus_->setVisible(false); bar_->setVisible(false);
    h->addLayout(sv);
    play_ = new QPushButton("Spielen"); play_->setObjectName("primary"); play_->setFixedSize(150, 44); play_->setCursor(Qt::PointingHandCursor);
    connect(play_, &QPushButton::clicked, this, [this] { play(); });
    h->addWidget(play_);
    return bar;
}

// ------------------------------------------------------------------ Logik
void MainWindow::showPage(int i) {
    stack_->setCurrentIndex(i);
    for (int k = 0; k < nav_.size(); ++k) nav_[k]->setChecked(k == i);
    if (i == 2) refreshMods();
}

void MainWindow::appendLog(const QString &s) { log_->appendPlainText(s); }

Instance MainWindow::activeInstance() const {
    for (const Instance &i : Instance::loadAll()) if (i.name == active_) return i;
    return Instance();
}

Instance MainWindow::current() const {
    Instance i;
    if (active_.isEmpty()) return i;
    i.name = active_;
    i.mcVersion = version_->currentText().trimmed();
    i.ramMb = ram_->value(); i.javaPath = java_->text().trimmed(); i.jvmArgs = jvm_->text().trimmed();
    return i;
}

void MainWindow::reloadInstances(const QString &select) {
    QString want = select.isEmpty() ? active_ : select;
    if (want.isEmpty()) want = QSettings("WingClient", "WingClient").value("lastInstance").toString();
    list_->blockSignals(true);
    list_->clear();
    for (const Instance &i : Instance::loadAll()) list_->addItem(i.name);
    list_->blockSignals(false);
    QString pick;
    for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == want) pick = want;
    if (pick.isEmpty() && list_->count()) pick = list_->item(0)->text();
    setActive(pick);
}

void MainWindow::setActive(const QString &name) {
    active_ = name;
    if (!name.isEmpty()) QSettings("WingClient", "WingClient").setValue("lastInstance", name);
    list_->blockSignals(true);
    list_->setCurrentRow(-1);
    for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == name) list_->setCurrentRow(r);
    list_->blockSignals(false);
    fillEditor();
    rebuildCards();
    refreshTop();
}

void MainWindow::fillEditor() {
    const bool has = !active_.isEmpty();
    for (QWidget *x : {(QWidget *)version_, (QWidget *)ram_, (QWidget *)java_, (QWidget *)jvm_, (QWidget *)save_, (QWidget *)del_, (QWidget *)folder_})
        x->setEnabled(has && !busy_);
    if (!has) { profTitle_->setText("Keine Instanz gewählt"); return; }
    Instance i = activeInstance();
    profTitle_->setText(i.name);
    version_->setCurrentText(i.mcVersion); ram_->setValue(i.ramMb); java_->setText(i.javaPath); jvm_->setText(i.jvmArgs);
}

void MainWindow::rebuildCards() {
    while (QLayoutItem *it = grid_->takeAt(0)) { if (it->widget()) it->widget()->deleteLater(); delete it; }
    for (int r = 0; r < 40; ++r) grid_->setRowStretch(r, 0);
    grid_->setColumnStretch(0, 1); grid_->setColumnStretch(1, 1);
    const QList<Instance> all = Instance::loadAll();
    if (all.isEmpty()) {
        auto *l = label("Noch keine Instanz. Lege mit „Neue Instanz“ eine an.", "muted");
        grid_->addWidget(l, 0, 0, 1, 2);
        grid_->setRowStretch(1, 1);
        cardScroll_->setFixedHeight(40);
        return;
    }
    int n = 0;
    for (const Instance &i : all) {
        auto *c = new Card;
        auto *row = new QHBoxLayout(c); row->setContentsMargins(12, 12, 14, 12); row->setSpacing(12);
        auto *ic = new QLabel; ic->setPixmap(instanceIcon(i.name, 52)); ic->setFixedSize(52, 52);
        auto *col = new QVBoxLayout; col->setSpacing(2);
        auto *nm = label(i.name, "h3");
        auto *meta = label(QString("Minecraft %1  ·  %2 GB").arg(i.mcVersion).arg(i.ramMb / 1024.0, 0, 'f', 1), "muted");
        for (QWidget *x : {(QWidget *)ic, (QWidget *)nm, (QWidget *)meta}) x->setAttribute(Qt::WA_TransparentForMouseEvents);
        col->addStretch(); col->addWidget(nm); col->addWidget(meta); col->addStretch();
        row->addWidget(ic); row->addLayout(col, 1);
        c->setSelected(i.name == active_);
        c->onClick = [this, nm = i.name] { if (!busy_) setActive(nm); };
        c->onDouble = [this, nm = i.name] { if (!busy_) { setActive(nm); play(); } };
        grid_->addWidget(c, n / 2, n % 2);
        ++n;
    }
    grid_->setRowStretch((n + 1) / 2, 1);
    // Hoehe aus der Zeilenzahl (QScrollArea berechnet sie bei nachtraeglich eingefuegten Karten nicht neu); ab 3 Zeilen scrollt es
    const int rows = qMin((n + 1) / 2, 3);
    cardScroll_->setFixedHeight(rows * 78 + (rows - 1) * 10 + 2);
}

void MainWindow::reloadServers() {
    servers_->clear();
    const QStringList l = QSettings("WingClient", "WingClient").value("servers").toStringList();
    for (const QString &s : l) {
        auto *it = new QListWidgetItem(serverIcon(), s); it->setData(Qt::UserRole, s); servers_->addItem(it);
    }
    serversHint_->setText(l.isEmpty() ? "Noch keine Server. Mit „Server hinzufügen“ legst du einen an." : "Klick auf einen Server tritt direkt bei. Rechtsklick entfernt ihn.");
}

void MainWindow::addServer() {
    bool ok = false;
    QString s = QInputDialog::getText(this, "Server hinzufügen", "Adresse (z. B. play.example.net oder host:25565):", QLineEdit::Normal, {}, &ok).trimmed();
    if (!ok || s.isEmpty()) return;
    QSettings st("WingClient", "WingClient"); QStringList l = st.value("servers").toStringList();
    if (!l.contains(s)) l << s;
    st.setValue("servers", l); reloadServers();
}

void MainWindow::refreshTop() {
    const Instance i = activeInstance();
    const bool in = !acc_.refreshToken.isEmpty();
    const bool has = !i.name.isEmpty();
    const QString nm = in ? acc_.name : qEnvironmentVariable(
#ifdef Q_OS_WIN
        "USERNAME"
#else
        "USER"
#endif
        , "Spieler");
    welcome_->setText("Willkommen, " + nm);
    welcomeSub_->setText(in ? "Angemeldet mit Microsoft." : "Offline-Modus. Melde dich an, um auf Online-Servern zu spielen.");
    nameLbl_->setText(nm);
    statusLbl_->setText(in ? "Microsoft-Konto" : "Offline");
    loginBtn_->setText(in ? "Abmelden" : "Mit Microsoft anmelden");
    loginBtn_->setEnabled(!busy_);
    bIcon_->setPixmap(has ? instanceIcon(i.name, 44) : QPixmap());
    bName_->setText(has ? i.name : "Keine Instanz");
    bMeta_->setText(has ? QString("Minecraft %1  ·  %2 GB").arg(i.mcVersion).arg(i.ramMb / 1024.0, 0, 'f', 1) : "Lege zuerst eine Instanz an");
    bSwitch_->setEnabled(!busy_);
    play_->setEnabled(has && !busy_);
    play_->setText(busy_ ? playBusy_ : "Spielen");
}

void MainWindow::refreshMods() {
    mods_->clear();
    Instance i = activeInstance();
    if (i.name.isEmpty()) return;
    for (const QString &f : QDir(i.dir() + "/minecraft/mods").entryList({"*.jar"}, QDir::Files)) mods_->addItem(f);
    if (!mods_->count()) { mods_->addItem("Keine Mods installiert"); mods_->item(0)->setFlags(Qt::NoItemFlags); }
}

void MainWindow::loadSkin() {
    const QString who = acc_.uuid.isEmpty() ? "MHF_Steve" : acc_.uuid;
    auto fetch = [this](const QString &url, std::function<void(const QPixmap &)> done) {
        QNetworkReply *r = nam_->get(QNetworkRequest(QUrl(url)));
        connect(r, &QNetworkReply::finished, this, [r, done] {
            QPixmap pm; if (r->error() == QNetworkReply::NoError) pm.loadFromData(r->readAll());
            r->deleteLater(); if (!pm.isNull()) done(pm);
        });
    };
    fetch("https://mc-heads.net/body/" + who + "/500", [this](const QPixmap &pm) { skin_->pix = pm; skin_->update(); });
    fetch("https://mc-heads.net/avatar/" + who + "/64", [this](const QPixmap &pm) { avatar_->setIcon(QIcon(pm)); });
}

void MainWindow::accountMenu() {
    QMenu m(this);
    if (!acc_.refreshToken.isEmpty()) connect(m.addAction("Abmelden"), &QAction::triggered, this, &MainWindow::doLogout);
    else connect(m.addAction("Mit Microsoft anmelden"), &QAction::triggered, this, &MainWindow::doLogin);
    connect(m.addAction("Client-ID …"), &QAction::triggered, this, &MainWindow::setClientId);
    m.exec(avatar_->mapToGlobal(QPoint(avatar_->width() + 6, avatar_->height() - 4)));
}

void MainWindow::doLogout() {
    Auth::forget(); acc_ = Account();
    avatar_->setIcon(lineIcon(5));
    refreshTop(); loadSkin();
}

void MainWindow::doLogin() {
    if (busy_) return;
    if (Auth::clientId().isEmpty()) { setClientId(); if (Auth::clientId().isEmpty()) return; }
    playBusy_ = "Anmeldung …";
    setBusy(true);
    bStatus_->setText("Warte auf die Anmeldung im Browser");
    bar_->setRange(0, 0);
    appendLog("Starte Microsoft-Anmeldung …");
    QThread *t = QThread::create([this] {
        Account a; QString err;
        bool ok = Auth::login(a, err, [this](QString code, QString uri) {
            QMetaObject::invokeMethod(this, [this, code, uri] {
                QGuiApplication::clipboard()->setText(code);
                appendLog("Gehe auf " + uri + " und gib den Code ein: " + code + "  (in der Zwischenablage)");
                Sys::open(QUrl(uri));
                QMessageBox::information(this, "Microsoft-Anmeldung", "Gib auf der geöffneten Seite diesen Code ein:\n\n" + code + "\n\n(Der Code ist in der Zwischenablage.)");
            });
        });
        QMetaObject::invokeMethod(this, [this, a, ok, err] {
            if (ok) { acc_ = a; appendLog("Angemeldet als " + a.name); } else appendLog("Anmeldung fehlgeschlagen: " + err);
            setBusy(false); loadSkin();
            if (!ok) QMessageBox::warning(this, "Anmeldung", err);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}

void MainWindow::setClientId() {
    bool ok = false;
    QString id = QInputDialog::getText(this, "Azure-Client-ID", "Application-(client)-ID deiner Azure-App:", QLineEdit::Normal, Auth::clientId(), &ok);
    if (ok) Auth::setClientId(id);
}

void MainWindow::newInstance() {
    QDialog d(this); d.setWindowTitle("Neue Instanz"); d.setMinimumWidth(400);
    auto *form = new QFormLayout(&d); form->setContentsMargins(18, 18, 18, 18); form->setVerticalSpacing(12);
    auto *name = new QLineEdit("Meine Instanz");
    auto *ver = new QComboBox; ver->setEditable(true);
    for (int k = 0; k < version_->count(); ++k) ver->addItem(version_->itemText(k));
    ver->setCurrentText(version_->count() ? version_->itemText(0) : QString("1.21.11"));
    form->addRow("Name", name); form->addRow("Minecraft-Version", ver);
    auto *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    bb->button(QDialogButtonBox::Ok)->setText("Erstellen"); bb->button(QDialogButtonBox::Cancel)->setText("Abbrechen");
    bb->button(QDialogButtonBox::Ok)->setObjectName("primary");
    connect(bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    form->addRow(bb);
    if (d.exec() != QDialog::Accepted) return;
    QString n = name->text().trimmed();
    if (n.isEmpty()) return;
    n.replace(QRegularExpression("[/\\\\:*?\"<>|]"), "_");
    Instance i; i.name = n; i.mcVersion = ver->currentText().trimmed();
    if (QDir(i.dir()).exists()) { QMessageBox::warning(this, "Neue Instanz", "Eine Instanz mit diesem Namen gibt es schon."); return; }
    i.save();
    reloadInstances(n);
}

void MainWindow::saveInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    i.save(); appendLog("Gespeichert: " + i.name); rebuildCards(); refreshTop();
}

void MainWindow::deleteInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    if (QMessageBox::question(this, "Löschen", "Instanz „" + i.name + "“ inklusive Welten wirklich löschen?") != QMessageBox::Yes) return;
    i.remove(); active_.clear(); reloadInstances();
}

void MainWindow::setBusy(bool b) {
    busy_ = b;
    bar_->setVisible(b); bStatus_->setVisible(b);
    if (!b) { bStatus_->clear(); playBusy_ = "Bitte warten …"; }
    fillEditor(); rebuildCards(); refreshTop();
}

void MainWindow::play(const QString &quickJoin) {
    Instance inst = activeInstance();
    if (inst.name.isEmpty() || busy_) return;
    playBusy_ = "Lädt …";
    setBusy(true);
    bStatus_->setText("Bereite vor …");
    bar_->setRange(0, 0);
    auto *launcher = new Launcher;
    connect(launcher, &Launcher::log, this, [this](const QString &s) {
        appendLog(s);
        if (s.startsWith("Starte mit")) { playBusy_ = "Läuft"; bStatus_->setText("Minecraft läuft"); bar_->setVisible(false); refreshTop(); }
    });
    connect(launcher, &Launcher::progress, this, [this](int d, int t) {
        bar_->setRange(0, t); bar_->setValue(d); bStatus_->setText(QString("Dateien %1 von %2").arg(d).arg(t));
    });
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
            if (!ok) showPage(3);
            launcher->deleteLater();
            setBusy(false);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}
