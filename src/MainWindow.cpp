#include "MainWindow.h"
#include "Launcher.h"
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QLabel>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QMessageBox>
#include <QDesktopServices>
#include <QClipboard>
#include <QGuiApplication>
#include <QUrl>
#include <QThread>
#include <QRegularExpression>

static const char *kStyle = R"(
QWidget { background:#14141c; color:#e8e8f2; font-size:13px; }
QListWidget { background:#0f0f16; border:1px solid #2a2a3c; border-radius:6px; padding:4px; }
QListWidget::item { padding:8px; border-radius:4px; }
QListWidget::item:selected { background:#3a4a8a; }
QLineEdit, QComboBox, QSpinBox, QPlainTextEdit { background:#1c1c28; border:1px solid #2f2f45; border-radius:5px; padding:5px; }
QPushButton { background:#232336; border:1px solid #34344e; border-radius:6px; padding:7px 14px; }
QPushButton:hover { background:#2d2d46; }
QPushButton:disabled { color:#666; }
QPushButton#play { background:#2f8f4f; border:1px solid #4fc277; font-weight:bold; font-size:15px; padding:10px 28px; }
QPushButton#play:hover { background:#38a85c; }
QProgressBar { border:1px solid #2f2f45; border-radius:5px; text-align:center; background:#0f0f16; height:16px; }
QProgressBar::chunk { background:#6f8cff; border-radius:4px; }
QLabel#title { font-size:20px; font-weight:bold; }
)";

MainWindow::MainWindow() {
    setWindowTitle(QString("WingClient %1").arg(WING_VERSION));
    resize(980, 640);
    setStyleSheet(kStyle);

    list_ = new QListWidget;
    list_->setFixedWidth(230);
    auto *newBtn = new QPushButton("＋ Neue Instanz");
    auto *left = new QVBoxLayout;
    auto *logo = new QLabel("WING CLIENT"); logo->setObjectName("title");
    left->addWidget(logo); left->addWidget(list_, 1); left->addWidget(newBtn);

    title_ = new QLabel("Keine Instanz gewählt"); title_->setObjectName("title");
    version_ = new QComboBox; version_->setEditable(true);
    ram_ = new QSpinBox; ram_->setRange(512, 65536); ram_->setSingleStep(512); ram_->setSuffix(" MB");
    java_ = new QLineEdit; java_->setPlaceholderText("automatisch suchen (z. B. /usr/lib/jvm/java-21-openjdk/bin/java)");
    jvm_ = new QLineEdit; jvm_->setPlaceholderText("zusätzliche JVM-Argumente");
    auto *form = new QFormLayout;
    form->addRow("Minecraft-Version", version_);
    form->addRow("Arbeitsspeicher", ram_);
    form->addRow("Java", java_);
    form->addRow("JVM-Argumente", jvm_);

    save_ = new QPushButton("Speichern");
    del_ = new QPushButton("Löschen");
    auto *btns = new QHBoxLayout; btns->addWidget(save_); btns->addWidget(del_); btns->addStretch();

    log_ = new QPlainTextEdit; log_->setReadOnly(true); log_->setMaximumBlockCount(3000);
    bar_ = new QProgressBar; bar_->setVisible(false);

    who_ = new QLabel;
    account_ = new QPushButton("Mit Microsoft anmelden");
    auto *idBtn = new QPushButton("⚙ Client-ID");
    play_ = new QPushButton("▶ SPIELEN"); play_->setObjectName("play");
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(who_); bottom->addWidget(account_); bottom->addWidget(idBtn); bottom->addStretch(); bottom->addWidget(play_);

    auto *right = new QVBoxLayout;
    right->addWidget(title_); right->addLayout(form); right->addLayout(btns);
    right->addWidget(log_, 1); right->addWidget(bar_); right->addLayout(bottom);

    auto *root = new QHBoxLayout;
    root->addLayout(left); root->addLayout(right, 1);
    auto *c = new QWidget; c->setLayout(root); setCentralWidget(c);

    connect(list_, &QListWidget::currentRowChanged, this, &MainWindow::onSelect);
    connect(newBtn, &QPushButton::clicked, this, &MainWindow::newInstance);
    connect(save_, &QPushButton::clicked, this, &MainWindow::saveInstance);
    connect(del_, &QPushButton::clicked, this, &MainWindow::deleteInstance);
    connect(play_, &QPushButton::clicked, this, &MainWindow::play);
    connect(account_, &QPushButton::clicked, this, &MainWindow::accountClicked);
    connect(idBtn, &QPushButton::clicked, this, &MainWindow::setClientId);

    Auth::loadSaved(acc_);
    updateAccountUi();
    reloadInstances();

    // Versionsliste im Hintergrund laden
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

void MainWindow::appendLog(const QString &s) { log_->appendPlainText(s); }

void MainWindow::updateAccountUi() {
    bool in = !acc_.refreshToken.isEmpty();
    who_->setText(in ? "Angemeldet: " + acc_.name : "Offline-Modus");
    account_->setText(in ? "Abmelden" : "Mit Microsoft anmelden");
}

void MainWindow::reloadInstances(const QString &select) {
    list_->blockSignals(true);
    list_->clear();
    for (const Instance &i : Instance::loadAll()) list_->addItem(i.name);
    list_->blockSignals(false);
    int row = 0;
    for (int r = 0; r < list_->count(); ++r) if (list_->item(r)->text() == select) row = r;
    if (list_->count()) list_->setCurrentRow(row);
    else onSelect();
}

Instance MainWindow::current() const {
    Instance i;
    if (!list_->currentItem()) return i;
    i.name = list_->currentItem()->text();
    i.mcVersion = version_->currentText().trimmed();
    i.ramMb = ram_->value();
    i.javaPath = java_->text().trimmed();
    i.jvmArgs = jvm_->text().trimmed();
    return i;
}

void MainWindow::onSelect() {
    bool has = list_->currentItem();
    for (QWidget *w : {(QWidget *)version_, (QWidget *)ram_, (QWidget *)java_, (QWidget *)jvm_, (QWidget *)save_, (QWidget *)del_, (QWidget *)play_})
        w->setEnabled(has && !busy_);
    if (!has) { title_->setText("Keine Instanz gewählt"); return; }
    for (const Instance &i : Instance::loadAll()) {
        if (i.name != list_->currentItem()->text()) continue;
        title_->setText(i.name);
        version_->setCurrentText(i.mcVersion);
        ram_->setValue(i.ramMb); java_->setText(i.javaPath); jvm_->setText(i.jvmArgs);
    }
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
    i.save();
    appendLog("Gespeichert: " + i.name);
}

void MainWindow::deleteInstance() {
    Instance i = current();
    if (i.name.isEmpty()) return;
    if (QMessageBox::question(this, "Löschen", "Instanz „" + i.name + "“ inkl. Welten wirklich löschen?") != QMessageBox::Yes) return;
    i.remove();
    reloadInstances();
}

void MainWindow::setBusy(bool b) {
    busy_ = b;
    bar_->setVisible(b);
    account_->setEnabled(!b);
    onSelect();
}

void MainWindow::setClientId() {
    bool ok = false;
    QString id = QInputDialog::getText(this, "Azure-Client-ID",
        "Application-(client)-ID deiner Azure-App\n(öffentlicher Client, „Allow public client flows“ aktiv):",
        QLineEdit::Normal, Auth::clientId(), &ok);
    if (ok) Auth::setClientId(id);
}

void MainWindow::accountClicked() {
    if (!acc_.refreshToken.isEmpty()) {
        Auth::forget(); acc_ = Account(); updateAccountUi(); return;
    }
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
            });
        });
        QMetaObject::invokeMethod(this, [this, a, ok, err] {
            if (ok) { acc_ = a; appendLog("Angemeldet als " + a.name); }
            else appendLog("Login fehlgeschlagen: " + err);
            updateAccountUi(); setBusy(false);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}

void MainWindow::play() {
    Instance inst = current();
    if (inst.name.isEmpty()) return;
    inst.save();
    setBusy(true);
    bar_->setRange(0, 0);
    auto *launcher = new Launcher;
    connect(launcher, &Launcher::log, this, &MainWindow::appendLog);
    connect(launcher, &Launcher::progress, this, [this](int d, int t) { bar_->setRange(0, t); bar_->setValue(d); });
    Account acc = acc_;
    QThread *t = QThread::create([this, launcher, inst, acc]() mutable {
        QString err;
        bool ok = true;
        if (!acc.refreshToken.isEmpty() && !Auth::refresh(acc, err)) {
            QMetaObject::invokeMethod(this, [this, err] { appendLog("Anmeldung: " + err + " – starte offline."); });
            acc.mcToken.clear();
        }
        ok = launcher->run(inst, acc, err);
        QMetaObject::invokeMethod(this, [this, ok, err, launcher] {
            appendLog(ok ? "Spiel beendet." : "Fehler: " + err);
            launcher->deleteLater();
            setBusy(false);
        });
    });
    connect(t, &QThread::finished, t, &QObject::deleteLater);
    t->start();
}
