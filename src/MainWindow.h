#pragma once
#include <QMainWindow>
#include <QPixmap>
#include <QList>
#include "Instance.h"
#include "Auth.h"

class QListWidget; class QComboBox; class QSpinBox; class QLineEdit; class QPushButton; class QToolButton;
class QPlainTextEdit; class QProgressBar; class QLabel; class QStackedWidget; class QGridLayout;
class QNetworkAccessManager; class SkinView; class QScrollArea;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
public slots:
    void showPage(int i);
private slots:
    void newInstance();
    void saveInstance();
    void deleteInstance();
    void play(const QString &quickJoin = {});
    void accountMenu();
    void doLogin();
    void doLogout();
    void setClientId();
    void appendLog(const QString &s);
    void addServer();
private:
    QWidget *buildHomePage();
    QWidget *buildInstancesPage();
    QWidget *buildModsPage();
    QWidget *buildLogPage();
    QWidget *buildSettingsPage();
    QWidget *buildBottomBar();
    void reloadInstances(const QString &select = {});
    void setActive(const QString &name);
    void rebuildCards();
    void fillEditor();
    void reloadServers();
    void refreshTop();
    void refreshMods();
    void loadSkin();
    void setBusy(bool b);
    Instance current() const;
    Instance activeInstance() const;

    QStackedWidget *stack_ = nullptr;
    QList<QToolButton *> nav_;
    QToolButton *avatar_ = nullptr;
    // Startseite
    QLabel *welcome_ = nullptr, *welcomeSub_ = nullptr, *nameLbl_ = nullptr, *statusLbl_ = nullptr, *serversHint_ = nullptr;
    SkinView *skin_ = nullptr;
    QPushButton *loginBtn_ = nullptr;
    QGridLayout *grid_ = nullptr;
    QScrollArea *cardScroll_ = nullptr;
    QListWidget *servers_ = nullptr;
    // untere Leiste
    QLabel *bIcon_ = nullptr, *bName_ = nullptr, *bMeta_ = nullptr, *bStatus_ = nullptr;
    QPushButton *bSwitch_ = nullptr, *play_ = nullptr;
    QProgressBar *bar_ = nullptr;
    // Instanzen-Seite
    QListWidget *list_ = nullptr, *mods_ = nullptr;
    QLabel *profTitle_ = nullptr;
    QComboBox *version_ = nullptr; QSpinBox *ram_ = nullptr; QLineEdit *java_ = nullptr, *jvm_ = nullptr;
    QPushButton *save_ = nullptr, *del_ = nullptr, *folder_ = nullptr;
    QPlainTextEdit *log_ = nullptr;
    QNetworkAccessManager *nam_ = nullptr;
    Account acc_;
    QString active_;
    QString playBusy_ = "Bitte warten …";
    bool busy_ = false;
};
