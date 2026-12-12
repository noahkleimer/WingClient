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
QFrame#sidebar { background:#16358a; border-right:1px solid #2a4fb8; }
QToolButton { background:transparent; border:2px solid transparent; border-radius:3px; padding:10px 4px; font-weight:bold; font-size:10px; color:#9db4f2; }
QToolButton:hover { background:#1f449f; }
QToolButton:checked { background:#2850b8; border:2px solid #7aa2ff; color:#ffffff; }
QFrame#top { background:rgba(8,14,34,0.85); border-bottom:1px solid #1d3270; }
QLabel#brand { font-size:17px; font-weight:bold; letter-spacing:2px; }
QLabel#sub { color:#5fe08a; font-size:10px; }
QLabel#name { font-size:26px; font-weight:bold; background:rgba(0,0,0,110); padding:4px 12px; }
QLabel#h { color:#8fa8e8; font-size:10px; letter-spacing:2px; }
QLabel#card { background:#0d1a3d; border:1px solid #223c8a; padding:12px; }
QPushButton { background:#101f48; border:1px solid #2b4aa8; border-radius:2px; padding:8px 14px; }
QPushButton:hover { background:#18306e; }
QPushButton:disabled { color:#5d6a90; border-color:#1d2a55; }
QPushButton#launch { background:#17327a; border:1px solid #3d68e0; border-bottom:3px solid #6f9bff; font-size:18px; font-weight:bold; letter-spacing:2px; padding:12px 80px; }
QPushButton#launch:hover { background:#1e3f99; }
QPushButton#arrow { background:#17327a; border:1px solid #3d68e0; border-bottom:3px solid #6f9bff; padding:12px 16px; }
QListWidget { background:rgba(8,14,34,0.8); border:1px solid #223c8a; outline:0; }
QListWidget::item { padding:8px; }
QListWidget::item:selected, QListWidget::item:hover { background:#1b378c; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit { background:#0b1636; border:1px solid #2b4aa8; padding:5px; selection-background-color:#3d68e0; }
QProgressBar { border:1px solid #2b4aa8; background:#0b1636; text-align:center; height:14px; }
QProgressBar::chunk { background:#4f86ff; }
QMenu { background:#0d1a3d; border:1px solid #2b4aa8; } QMenu::item { padding:6px 22px; } QMenu::item:selected { background:#1b378c; }
)";

// ------------------------------------------------------------------ Aufbau
MainWindow::MainWindow() {
    setWindowTitle(QString("WingClient %1").arg(WING_VERSION));
    resize(1280, 790);
    setStyleSheet(kStyle);
    nam_ = new QNetworkAccessManager(this);

    auto *rootW = new QWidget; rootW->setObjectName("root");
    auto *root = new QHBoxLayout(rootW); root->setContentsMargins(0, 0, 0, 0); root->setSpacing(0);

    // Seitenleiste
    auto *side = new QFrame; side->setObjectName("sidebar"); side->setFixedWidth(100);
    auto *sl = new QVBoxLayout(side); sl->setContentsMargins(8, 12, 8, 12); sl->setSpacing(6);
    auto *logo = new QLabel("⚡"); logo->setAlignment(Qt::AlignCenter); logo->setStyleSheet("font-size:30px;color:#fff;");
    sl->addWidget(logo); sl->addSpacing(14);
    const char *items[][2] = {{"▶", "PLAY"}, {"▤", "PROFILES"}, {"▦", "MODS"}, {"☺", "SKINS"}, {"♜", "CAPES"}};
    for (int i = 0; i < 5; ++i) {
        auto *b = new QToolButton; b->setText(QString("%1\n%2").arg(items[i][0], items[i][1]));
        b->setCheckable(true); b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        b->setStyleSheet("font-size:11px;"); b->setMinimumHeight(66);
        connect(b, &QToolButton::clicked, this, [this, i] { showPage(i); });
        nav_ << b; sl->addWidget(b);
    }
    sl->addStretch();
    auto *setBtn = new QToolButton; setBtn->setText("⚙\nSETTINGS"); setBtn->setCheckable(true); setBtn->setMinimumHeight(60);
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
    auto *h = new QHBoxLayout(w); h->setContentsMargins(24, 24, 24, 24);

    auto *center = new QVBoxLayout;
    nameLbl_ = new QLabel; nameLbl_->setObjectName("name"); nameLbl_->setAlignment(Qt::AlignCenter);
    skin_ = new SkinView; skin_->setMinimumSize(260, 380);
    instLbl_ = new QLabel; instLbl_->setAlignment(Qt::AlignCenter); instLbl_->setStyleSheet("color:#7f94cf;font-size:11px;");
    launch_ = new QPushButton("LAUNCH"); launch_->setObjectName("launch");
    arrow_ = new QPushButton("▾"); arrow_->setObjectName("arrow");
    connect(launch_, &QPushButton::clicked, this, [this] { play(); });
    connect(arrow_, &QPushButton::clicked, this, &MainWindow::instanceMenu);
    launchSub_ = new QLabel; launchSub_->setAlignment(Qt::AlignCenter); launchSub_->setStyleSheet("color:#9db4f2;font-size:10px;");
    auto *lr = new QHBoxLayout; lr->addStretch(); lr->addWidget(launch_); lr->addWidget(arrow_); lr->addStretch();
    bar_ = new QProgressBar; bar_->setVisible(false); bar_->setMaximumWidth(420);
    center->addStretch(1); center->addWidget(nameLbl_, 0, Qt::AlignHCenter); center->addWidget(skin_, 6);
    center->addWidget(instLbl_); center->addLayout(lr); center->addWidget(launchSub_);
    center->addWidget(bar_, 0, Qt::AlignHCenter); center->addStretch(1);
    h->addLayout(center, 1);

    auto *right = new QVBoxLayout; right->setSpacing(10);
    auto *rw = new QWidget; rw->setFixedWidth(330); rw->setLayout(right);
    auto *newsH = new QLabel("NEWS"); newsH->setObjectName("h");
    auto *news = new QLabel("<b>WingClient 0.1</b><br>Instanzen, Microsoft-Login und Vanilla-Start.<br><span style='color:#7f94cf'>Fabric + Levora Cosmetics folgen.</span>");
    news->setObjectName("card"); news->setWordWrap(true);
    auto *qjH = new QLabel("⛁ QUICK JOIN"); qjH->setObjectName("h");
    servers_ = new QListWidget; servers_->setContextMenuPolicy(Qt::ActionsContextMenu);
    auto *del = new QAction("Server entfernen", servers_);
    connect(del, &QAction::triggered, this, [this] {
        if (!servers_->currentItem()) return;
        QSettings s("WingClient", "WingClient"); QStringList l = s.value("servers").toStringList();
        l.removeAll(servers_->currentItem()->text()); s.setValue("servers", l); reloadServers();
    });
    servers_->addAction(del);
    connect(servers_, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) { play(it->text()); });
    auto *add = new QPushButton("＋ Server hinzufügen"); connect(add, &QPushButton::clicked, this, &MainWindow::addServer);
    right->addWidget(newsH); right->addWidget(news); right->addSpacing(8); right->addWidget(qjH); right->addWidget(servers_, 1); right->addWidget(add);
    h->addWidget(rw);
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
    for (const QString &s : QSettings("WingClient", "WingClient").value("servers").toStringList()) servers_->addItem(s);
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
    instLbl_->setText(i.name.isEmpty() ? "Lege im Reiter PROFILES eine Instanz an" : i.name);
    launchSub_->setText(i.name.isEmpty() ? "" : "MC " + i.mcVersion + (in ? "" : "  ·  OFFLINE"));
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
