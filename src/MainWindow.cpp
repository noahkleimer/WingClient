#include "MainWindow.h"
#include "Launcher.h"
#include "Paths.h"
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QFrame>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QInputDialog>
#include <QMessageBox>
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
#include <QTimer>
#include <QDir>
#include <QtMath>
#include <QElapsedTimer>
#include <QStyle>
#include <QMouseEvent>
#include <functional>

// Farben des "Wing"-Designs
static const QColor kViolet("#8b5cf6"), kCyan("#22d3ee");

// ------------------------------------------------------------------ Hintergrund: weiche Leuchtkugeln
class Backdrop : public QWidget {
public:
    explicit Backdrop(QWidget *parent = nullptr) : QWidget(parent) {
        clock_.start();
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] { update(); });
        t->start(40);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#0b0a15"));
        const double t = clock_.elapsed() / 1000.0;
        auto orb = [&](double fx, double fy, double r, QColor c) {
            QPointF ctr(width() * fx, height() * fy);
            QRadialGradient g(ctr, r);
            c.setAlpha(70); g.setColorAt(0, c); c.setAlpha(0); g.setColorAt(1, c);
            p.setBrush(g); p.setPen(Qt::NoPen); p.drawEllipse(ctr, r, r);
        };
        orb(0.25 + 0.04 * qSin(t * 0.30), 0.35 + 0.05 * qCos(t * 0.25), 420, kViolet);
        orb(0.80 + 0.05 * qCos(t * 0.22), 0.20 + 0.04 * qSin(t * 0.35), 360, kCyan);
        orb(0.60 + 0.04 * qSin(t * 0.28), 0.95, 380, QColor("#ec4899"));
    }
private:
    QElapsedTimer clock_;
};

// ------------------------------------------------------------------ Flügel-Logo
class WingLogo : public QWidget {
public:
    WingLogo() { setFixedSize(34, 34); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient g(0, 0, width(), height()); g.setColorAt(0, kCyan); g.setColorAt(1, kViolet);
        p.setBrush(g); p.setPen(Qt::NoPen);
        for (int i = 0; i < 4; ++i) {   // vier Federn, nach oben gefächert
            p.save(); p.translate(6, 28); p.rotate(-12 - i * 21);
            QPainterPath f; f.moveTo(0, 0); f.quadTo(8, -6, 30 - i * 3, -2); f.quadTo(10, 4, 0, 0);
            p.setOpacity(1.0 - i * 0.12); p.drawPath(f); p.restore();
        }
    }
};

// ------------------------------------------------------------------ Held: Skin mit Leuchten
class Hero : public QWidget {
public:
    QPixmap pix;
    Hero() { setMinimumSize(280, 400); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        QPointF c(width() / 2.0, height() * 0.52);
        QRadialGradient g(c, qMin(width(), height()) * 0.62);
        g.setColorAt(0, QColor(139, 92, 246, 95)); g.setColorAt(0.6, QColor(34, 211, 238, 24)); g.setColorAt(1, QColor(0, 0, 0, 0));
        p.setPen(Qt::NoPen); p.setBrush(g); p.drawEllipse(c, width() * 0.6, height() * 0.6);
        // Bodenschatten
        QRadialGradient sh(QPointF(width() / 2.0, height() - 26), 90);
        sh.setColorAt(0, QColor(0, 0, 0, 140)); sh.setColorAt(1, QColor(0, 0, 0, 0));
        p.setBrush(sh); p.drawEllipse(QPointF(width() / 2.0, height() - 26), 90, 16);
        QRect box(0, 10, width(), height() - 50);
        if (pix.isNull()) {
            int u = qMin(box.width() / 8, box.height() / 16);
            int x = (width() - 8 * u) / 2, y = box.top() + (box.height() - 16 * u) / 2;
            auto r = [&](int a, int b, int w, int h, const char *col) { p.fillRect(x + a * u, y + b * u, w * u, h * u, QColor(col)); };
            r(2, 0, 4, 4, "#d9a98a"); r(2, 4, 4, 6, "#6d5cf0"); r(0, 4, 2, 6, "#d9a98a"); r(6, 4, 2, 6, "#d9a98a");
            r(2, 10, 2, 6, "#2b2f6b"); r(4, 10, 2, 6, "#2b2f6b");
            return;
        }
        QPixmap s = pix.scaled(box.size(), Qt::KeepAspectRatio, Qt::FastTransformation);
        p.drawPixmap(box.left() + (box.width() - s.width()) / 2, box.top() + (box.height() - s.height()) / 2, s);
    }
};

// ------------------------------------------------------------------ Verlaufs-Knopf (Spielen)
class GButton : public QPushButton {
public:
    QString sub;
    GButton() { setCursor(Qt::PointingHandCursor); setFixedHeight(74); setMinimumWidth(280); setAttribute(Qt::WA_Hover); }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        QLinearGradient g(r.topLeft(), r.topRight());
        if (isEnabled()) {
            QColor a = kViolet, b = kCyan;
            if (underMouse()) { a = a.lighter(115); b = b.lighter(115); }
            g.setColorAt(0, a); g.setColorAt(1, b);
        } else { g.setColorAt(0, QColor("#2a2940")); g.setColorAt(1, QColor("#2a2940")); }
        p.setPen(Qt::NoPen); p.setBrush(g); p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
        p.setPen(isEnabled() ? Qt::white : QColor("#777a99"));
        QFont f = font(); f.setPixelSize(19); f.setBold(true); f.setLetterSpacing(QFont::AbsoluteSpacing, 3); p.setFont(f);
        QRectF top = r.adjusted(0, sub.isEmpty() ? 0 : 6, 0, sub.isEmpty() ? 0 : -28);
        p.drawText(top, Qt::AlignCenter, text());
        if (!sub.isEmpty()) {
            QFont s = font(); s.setPixelSize(11); p.setFont(s); p.setPen(QColor(255, 255, 255, isEnabled() ? 200 : 110));
            p.drawText(r.adjusted(0, 47, 0, 0), Qt::AlignHCenter | Qt::AlignTop, sub);
        }
    }
};

// ------------------------------------------------------------------ Instanz-Karte
class Card : public QFrame {
public:
    std::function<void()> onClick;
    Card() { setObjectName("icard"); setCursor(Qt::PointingHandCursor); }
    void setSelected(bool s) { setProperty("sel", s); style()->unpolish(this); style()->polish(this); }
protected:
    void mousePressEvent(QMouseEvent *) override { if (onClick) onClick(); }
};

static QIcon serverIcon() {
    QPixmap pm(28, 28); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing); p.setPen(Qt::NoPen);
    p.setBrush(QColor(139, 92, 246, 90)); p.drawRoundedRect(QRectF(3, 4, 22, 9), 3, 3); p.drawRoundedRect(QRectF(3, 15, 22, 9), 3, 3);
    p.setBrush(kCyan); p.drawEllipse(QPointF(8, 8.5), 1.8, 1.8); p.drawEllipse(QPointF(8, 19.5), 1.8, 1.8);
    return QIcon(pm);
}

static const char *kStyle = R"(
* { color:#e9e9f5; font-family:'Inter','Noto Sans','DejaVu Sans',sans-serif; font-size:13px; }
QMainWindow, QWidget#root { background:#0b0a15; }
QFrame#glass { background:rgba(255,255,255,0.045); border:1px solid rgba(255,255,255,0.09); border-radius:16px; }
QFrame#icard { background:rgba(255,255,255,0.04); border:1px solid rgba(255,255,255,0.08); border-radius:14px; }
QFrame#icard:hover { background:rgba(255,255,255,0.075); }
QFrame#icard[sel="true"] { background:rgba(139,92,246,0.20); border:1px solid #8b5cf6; }
QLabel { background:transparent; }
QLabel#brand { font-size:16px; font-weight:700; letter-spacing:4px; }
QLabel#h1 { font-size:26px; font-weight:700; }
QLabel#h2 { font-size:11px; font-weight:700; letter-spacing:3px; color:#8e92b5; }
QLabel#muted { color:#8e92b5; }
QLabel#pill { background:rgba(34,211,238,0.12); color:#7ae8f7; border-radius:10px; padding:3px 12px; font-size:11px; font-weight:600; }
QPushButton#nav { background:transparent; border:none; border-radius:16px; padding:8px 18px; color:#9aa0c3; font-weight:600; }
QPushButton#nav:hover { color:#ffffff; }
QPushButton#nav:checked { background:rgba(139,92,246,0.22); color:#ffffff; }
QPushButton#chip { background:rgba(255,255,255,0.07); border:1px solid rgba(255,255,255,0.10); border-radius:18px; padding:7px 16px 7px 10px; font-weight:600; }
QPushButton#chip:hover { background:rgba(255,255,255,0.13); }
QPushButton { background:rgba(255,255,255,0.07); border:1px solid rgba(255,255,255,0.10); border-radius:10px; padding:8px 16px; font-weight:600; }
QPushButton:hover { background:rgba(255,255,255,0.13); }
QPushButton:disabled { color:#6b6e8e; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit { background:rgba(0,0,0,0.30); border:1px solid rgba(255,255,255,0.10); border-radius:10px; padding:8px; selection-background-color:#8b5cf6; }
QComboBox::drop-down { border:none; width:22px; }
QListWidget { background:transparent; border:none; outline:0; }
QListWidget::item { padding:9px 8px; border-radius:10px; }
QListWidget::item:hover { background:rgba(255,255,255,0.07); }
QListWidget::item:selected { background:rgba(139,92,246,0.25); }
QProgressBar { background:rgba(255,255,255,0.08); border:none; border-radius:3px; max-height:6px; min-height:6px; }
QProgressBar::chunk { background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #8b5cf6,stop:1 #22d3ee); border-radius:3px; }
QMenu { background:#15142a; border:1px solid rgba(255,255,255,0.12); border-radius:10px; padding:6px; } QMenu::item { padding:8px 22px; border-radius:6px; } QMenu::item:selected { background:rgba(139,92,246,0.35); }
QScrollBar:vertical { background:transparent; width:8px; } QScrollBar::handle:vertical { background:rgba(255,255,255,0.15); border-radius:4px; }
QScrollBar::add-line, QScrollBar::sub-line { height:0; }
)";

// ------------------------------------------------------------------ Aufbau
MainWindow::MainWindow() {
    setWindowTitle(QString("WingClient %1").arg(WING_VERSION));
    resize(1240, 780);
    setStyleSheet(kStyle);
    nam_ = new QNetworkAccessManager(this);

    auto *back = new Backdrop; back->setObjectName("root");
    auto *root = new QVBoxLayout(back); root->setContentsMargins(28, 18, 28, 22); root->setSpacing(18);

    // Kopfleiste: Logo | Navigation | Konto
    auto *bar = new QHBoxLayout; bar->setSpacing(10);
    auto *brandBox = new QHBoxLayout; brandBox->setSpacing(10);
    auto *brand = new QLabel("WINGCLIENT"); brand->setObjectName("brand");
    brandBox->addWidget(new WingLogo); brandBox->addWidget(brand);
    auto *brandW = new QWidget; brandW->setLayout(brandBox); brandW->setFixedWidth(220);
    bar->addWidget(brandW);
    bar->addStretch(1);
    const char *names[] = {"Spielen", "Profile", "Mods", "Skins", "Log", "Einstellungen"};
    for (int i = 0; i < 6; ++i) {
        auto *b = new QPushButton(names[i]); b->setObjectName("nav"); b->setCheckable(true); b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, this, [this, i] { showPage(i); });
        nav_ << b; bar->addWidget(b);
    }
    bar->addStretch(1);
    acct_ = new QPushButton; acct_->setObjectName("chip"); acct_->setCursor(Qt::PointingHandCursor); acct_->setIconSize(QSize(22, 22));
    acct_->setFixedWidth(220);
    connect(acct_, &QPushButton::clicked, this, &MainWindow::accountMenu);
    bar->addWidget(acct_);
    root->addLayout(bar);

    stack_ = new QStackedWidget;
    stack_->addWidget(buildPlayPage());
    stack_->addWidget(buildProfilesPage());
    stack_->addWidget(buildModsPage());
    stack_->addWidget(buildSkinsPage());
    stack_->addWidget(buildLogPage());
    stack_->addWidget(buildSettingsPage());
    root->addWidget(stack_, 1);
    setCentralWidget(back);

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

static QFrame *glass() { auto *f = new QFrame; f->setObjectName("glass"); return f; }

QWidget *MainWindow::buildPlayPage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(28);

    // Links: Held + Spielen
    auto *left = new QVBoxLayout; left->setSpacing(8);
    nameLbl_ = new QLabel; nameLbl_->setObjectName("h1"); nameLbl_->setAlignment(Qt::AlignCenter);
    statusLbl_ = new QLabel; statusLbl_->setObjectName("pill");
    hero_ = new Hero;
    play_ = new GButton; play_->setText("SPIELEN");
    connect(play_, &QPushButton::clicked, this, [this] { play(); });
    bar_ = new QProgressBar; bar_->setVisible(false); bar_->setTextVisible(false); bar_->setMaximumWidth(280);
    left->addWidget(nameLbl_); left->addWidget(statusLbl_, 0, Qt::AlignHCenter);
    left->addWidget(hero_, 1); left->addWidget(play_, 0, Qt::AlignHCenter); left->addWidget(bar_, 0, Qt::AlignHCenter);
    h->addLayout(left, 5);

    // Rechts: Instanzen + Quick Join
    auto *right = new QVBoxLayout; right->setSpacing(14);
    auto *ih = new QLabel("INSTANZEN"); ih->setObjectName("h2");
    auto *iw = new QWidget; cards_ = new QVBoxLayout(iw); cards_->setContentsMargins(0, 0, 0, 0); cards_->setSpacing(10);
    auto *newBtn = new QPushButton("＋  Neue Instanz"); connect(newBtn, &QPushButton::clicked, this, &MainWindow::newInstance);
    auto *gl = glass(); auto *gv = new QVBoxLayout(gl); gv->setContentsMargins(16, 14, 16, 14); gv->setSpacing(8);
    auto *qh = new QLabel("QUICK JOIN"); qh->setObjectName("h2");
    servers_ = new QListWidget; servers_->setContextMenuPolicy(Qt::ActionsContextMenu); servers_->setIconSize(QSize(22, 22));
    auto *del = new QAction("Server entfernen", servers_);
    connect(del, &QAction::triggered, this, [this] {
        if (!servers_->currentItem()) return;
        QSettings s("WingClient", "WingClient"); QStringList l = s.value("servers").toStringList();
        l.removeAll(servers_->currentItem()->data(Qt::UserRole).toString()); s.setValue("servers", l); reloadServers();
    });
    servers_->addAction(del);
    connect(servers_, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) { play(it->data(Qt::UserRole).toString()); });
    auto *add = new QPushButton("＋  Server hinzufügen"); connect(add, &QPushButton::clicked, this, &MainWindow::addServer);
    gv->addWidget(qh); gv->addWidget(servers_, 1); gv->addWidget(add);
    right->addWidget(ih); right->addWidget(iw); right->addWidget(newBtn, 0, Qt::AlignLeft); right->addSpacing(6); right->addWidget(gl, 1);
    auto *rw = new QWidget; rw->setFixedWidth(400); rw->setLayout(right);
    h->addWidget(rw);
    return w;
}

QWidget *MainWindow::buildProfilesPage() {
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(20);
    auto *lg = glass(); lg->setFixedWidth(280); auto *lv = new QVBoxLayout(lg); lv->setContentsMargins(14, 14, 14, 14);
    auto *hd = new QLabel("PROFILE"); hd->setObjectName("h2");
    list_ = new QListWidget;
    auto *nb = new QPushButton("＋  Neue Instanz"); connect(nb, &QPushButton::clicked, this, &MainWindow::newInstance);
    lv->addWidget(hd); lv->addWidget(list_, 1); lv->addWidget(nb);
    h->addWidget(lg);
    auto *rg = glass(); auto *r = new QVBoxLayout(rg); r->setContentsMargins(24, 22, 24, 22); r->setSpacing(14);
    profTitle_ = new QLabel("Keine Instanz gewählt"); profTitle_->setObjectName("h1");
    version_ = new QComboBox; version_->setEditable(true);
    ram_ = new QSpinBox; ram_->setRange(512, 65536); ram_->setSingleStep(512); ram_->setSuffix(" MB");
    java_ = new QLineEdit; java_->setPlaceholderText("automatisch suchen  (z. B. /usr/lib/jvm/java-21-openjdk/bin/java)");
    jvm_ = new QLineEdit; jvm_->setPlaceholderText("zusätzliche JVM-Argumente");
    auto *form = new QFormLayout; form->setVerticalSpacing(12); form->setLabelAlignment(Qt::AlignLeft);
    form->addRow("Minecraft-Version", version_); form->addRow("Arbeitsspeicher", ram_); form->addRow("Java", java_); form->addRow("JVM-Argumente", jvm_);
    save_ = new QPushButton("Speichern"); del_ = new QPushButton("Löschen");
    auto *bl = new QHBoxLayout; bl->addWidget(save_); bl->addWidget(del_); bl->addStretch();
    r->addWidget(profTitle_); r->addLayout(form); r->addLayout(bl); r->addStretch();
    h->addWidget(rg, 1);
    connect(list_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0 && list_->item(row)) setActive(list_->item(row)->text());
    });
    connect(save_, &QPushButton::clicked, this, &MainWindow::saveInstance);
    connect(del_, &QPushButton::clicked, this, &MainWindow::deleteInstance);
    return w;
}

QWidget *MainWindow::buildModsPage() {
    auto *g = glass(); auto *v = new QVBoxLayout(g); v->setContentsMargins(24, 22, 24, 22); v->setSpacing(12);
    auto *hd = new QLabel("MODS DER AKTIVEN INSTANZ"); hd->setObjectName("h2");
    mods_ = new QListWidget;
    auto *open = new QPushButton("Mods-Ordner öffnen");
    connect(open, &QPushButton::clicked, this, [this] {
        Instance i = activeInstance(); if (i.name.isEmpty()) return;
        QString d = i.dir() + "/minecraft/mods"; QDir().mkpath(d); QDesktopServices::openUrl(QUrl::fromLocalFile(d));
    });
    auto *hint = new QLabel("Lege Fabric-Mods (.jar) in den Ordner. Fabric-Installation und Mod-Download folgen."); hint->setObjectName("muted");
    v->addWidget(hd); v->addWidget(mods_, 1); v->addWidget(hint); v->addWidget(open, 0, Qt::AlignLeft);
    return g;
}

QWidget *MainWindow::buildSkinsPage() {
    auto *g = glass(); auto *v = new QVBoxLayout(g); v->setContentsMargins(24, 22, 24, 22);
    auto *h = new QLabel("Skins & Capes"); h->setObjectName("h1");
    auto *t = new QLabel("Die Verwaltung folgt in einer späteren Version.\nDein aktueller Skin wird auf der Startseite angezeigt, Cosmetics wählst du im Spiel mit der Taste K."); t->setObjectName("muted");
    v->addWidget(h); v->addWidget(t); v->addStretch();
    return g;
}

QWidget *MainWindow::buildLogPage() {
    auto *g = glass(); auto *v = new QVBoxLayout(g); v->setContentsMargins(24, 22, 24, 22);
    auto *h = new QLabel("LOG"); h->setObjectName("h2");
    log_ = new QPlainTextEdit; log_->setReadOnly(true); log_->setMaximumBlockCount(4000);
    v->addWidget(h); v->addWidget(log_, 1);
    return g;
}

QWidget *MainWindow::buildSettingsPage() {
    auto *g = glass(); auto *v = new QVBoxLayout(g); v->setContentsMargins(24, 22, 24, 22); v->setSpacing(14);
    auto *h = new QLabel("Einstellungen"); h->setObjectName("h1");
    auto *id = new QLineEdit(Auth::clientId()); id->setPlaceholderText("Azure Application-(client)-ID");
    connect(id, &QLineEdit::editingFinished, this, [id] { Auth::setClientId(id->text()); });
    auto *form = new QFormLayout; form->addRow("Azure-Client-ID", id);
    auto *info = new QLabel("App-Registrierung: „Nur persönliche Microsoft-Konten“, „Öffentliche Clientflows zulassen“ = Ja.\nDaten liegen in ~/.local/share/wingclient"); info->setObjectName("muted");
    v->addWidget(h); v->addLayout(form); v->addWidget(info); v->addStretch();
    return g;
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
    list_->blockSignals(true);
    list_->setCurrentRow(-1);
    for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == name) list_->setCurrentRow(r);
    list_->blockSignals(false);
    fillEditor();
    rebuildCards();
    refreshTop();
}

void MainWindow::fillEditor() {
    bool has = !active_.isEmpty();
    for (QWidget *x : {(QWidget *)version_, (QWidget *)ram_, (QWidget *)java_, (QWidget *)jvm_, (QWidget *)save_, (QWidget *)del_}) x->setEnabled(has && !busy_);
    if (!has) { profTitle_->setText("Keine Instanz gewählt"); return; }
    Instance i = activeInstance();
    profTitle_->setText(i.name);
    version_->setCurrentText(i.mcVersion); ram_->setValue(i.ramMb); java_->setText(i.javaPath); jvm_->setText(i.jvmArgs);
}

void MainWindow::rebuildCards() {
    while (QLayoutItem *it = cards_->takeAt(0)) { if (it->widget()) it->widget()->deleteLater(); delete it; }
    const QList<Instance> all = Instance::loadAll();
    if (all.isEmpty()) {
        auto *l = new QLabel("Noch keine Instanz.\nLege eine an, um loszulegen."); l->setObjectName("muted");
        cards_->addWidget(l);
        return;
    }
    for (const Instance &i : all) {
        auto *c = new Card;
        auto *row = new QHBoxLayout(c); row->setContentsMargins(16, 12, 16, 12);
        auto *col = new QVBoxLayout; col->setSpacing(2);
        auto *n = new QLabel(i.name); n->setStyleSheet("font-weight:700;font-size:14px;");
        auto *s = new QLabel(QString("Minecraft %1  ·  %2 GB").arg(i.mcVersion).arg(i.ramMb / 1024.0, 0, 'f', 1)); s->setObjectName("muted");
        n->setAttribute(Qt::WA_TransparentForMouseEvents); s->setAttribute(Qt::WA_TransparentForMouseEvents);
        col->addWidget(n); col->addWidget(s); row->addLayout(col, 1);
        c->setSelected(i.name == active_);
        c->onClick = [this, nm = i.name] { if (!busy_) setActive(nm); };
        cards_->addWidget(c);
    }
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

void MainWindow::refreshTop() {
    Instance i = activeInstance();
    bool in = !acc_.refreshToken.isEmpty();
    nameLbl_->setText(in ? acc_.name : qEnvironmentVariable("USER", "Player"));
    statusLbl_->setText(in ? "● Microsoft-Konto verbunden" : "● Offline-Modus");
    acct_->setText(in ? acc_.name : "Anmelden");
    play_->sub = i.name.isEmpty() ? "Keine Instanz" : i.name + "  ·  " + i.mcVersion;
    play_->setEnabled(!i.name.isEmpty() && !busy_);
    play_->update();
}

void MainWindow::refreshMods() {
    mods_->clear();
    Instance i = activeInstance();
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
    fetch("https://mc-heads.net/body/" + who + "/500", [this](const QPixmap &pm) { hero_->pix = pm; hero_->update(); });
    fetch("https://mc-heads.net/avatar/" + who + "/64", [this](const QPixmap &pm) { acct_->setIcon(QIcon(pm)); });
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
                        QDesktopServices::openUrl(QUrl(uri));
                        QMessageBox::information(this, "Microsoft-Login", "Gib auf der geöffneten Seite diesen Code ein:\n\n" + code + "\n\n(Code ist in der Zwischenablage)");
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
    i.save(); appendLog("Gespeichert: " + i.name); rebuildCards(); refreshTop();
}

void MainWindow::deleteInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    if (QMessageBox::question(this, "Löschen", "Instanz „" + i.name + "“ inkl. Welten wirklich löschen?") != QMessageBox::Yes) return;
    i.remove(); active_.clear(); reloadInstances();
}

void MainWindow::setBusy(bool b) { busy_ = b; bar_->setVisible(b); fillEditor(); refreshTop(); }

void MainWindow::play(const QString &quickJoin) {
    Instance inst = activeInstance();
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
            if (!ok) showPage(4);
            launcher->deleteLater();
            setBusy(false);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}
