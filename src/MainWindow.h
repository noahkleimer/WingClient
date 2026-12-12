#pragma once
#include <QMainWindow>
#include <QPixmap>
#include <QList>
#include "Instance.h"
#include "Auth.h"

class QListWidget; class QComboBox; class QSpinBox; class QLineEdit; class QPushButton;
class QPlainTextEdit; class QProgressBar; class QLabel; class QStackedWidget; class QVBoxLayout;
class QNetworkAccessManager; class Hero; class GButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
private slots:
    void showPage(int i);
    void newInstance();
    void saveInstance();
    void deleteInstance();
    void play(const QString &quickJoin = {});
    void accountMenu();
    void setClientId();
    void appendLog(const QString &s);
    void addServer();
private:
    QWidget *buildPlayPage();
    QWidget *buildProfilesPage();
    QWidget *buildModsPage();
    QWidget *buildSkinsPage();
    QWidget *buildSettingsPage();
    QWidget *buildLogPage();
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
    QList<QPushButton *> nav_;
    Hero *hero_ = nullptr;
    GButton *play_ = nullptr;
    QPushButton *acct_ = nullptr;
    QLabel *nameLbl_ = nullptr, *statusLbl_ = nullptr;
    QProgressBar *bar_ = nullptr;
    QVBoxLayout *cards_ = nullptr;
    QListWidget *servers_ = nullptr, *list_ = nullptr, *mods_ = nullptr;
    QLabel *profTitle_ = nullptr;
    QComboBox *version_ = nullptr; QSpinBox *ram_ = nullptr; QLineEdit *java_ = nullptr, *jvm_ = nullptr;
    QPushButton *save_ = nullptr, *del_ = nullptr;
    QPlainTextEdit *log_ = nullptr;
    QNetworkAccessManager *nam_ = nullptr;
    Account acc_;
    QString active_;
    bool busy_ = false;
};
