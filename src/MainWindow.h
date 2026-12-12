#pragma once
#include <QMainWindow>
#include <QPixmap>
#include "Instance.h"
#include "Auth.h"

class QListWidget; class QComboBox; class QSpinBox; class QLineEdit; class QPushButton; class QToolButton;
class QPlainTextEdit; class QProgressBar; class QLabel; class QStackedWidget; class QNetworkAccessManager;
class Launcher; class SkinView; class QFrame;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
private slots:
    void showPage(int i);
    void onSelect();
    void newInstance();
    void saveInstance();
    void deleteInstance();
    void play(const QString &quickJoin = {});
    void accountMenu();
    void instanceMenu();
    void setClientId();
    void appendLog(const QString &s);
    void addServer();
private:
    QWidget *buildPlayPage();
    QWidget *buildProfilesPage();
    QWidget *buildModsPage();
    QWidget *buildPlaceholder(const QString &title, const QString &text);
    QWidget *buildSettingsPage();
    QWidget *buildLogPage();
    void reloadInstances(const QString &select = {});
    void reloadServers();
    void refreshTop();
    void refreshMods();
    void loadSkin();
    void setBusy(bool b);
    Instance current() const;
    Instance selectedForPlay() const;

    QStackedWidget *stack_; QList<QToolButton *> nav_;
    QLabel *titleLbl_, *subLbl_, *nameLbl_, *instLbl_, *launchSub_, *avatar_;
    QPushButton *launch_, *arrow_, *instBtn_, *acctBtn_;
    SkinView *skin_;
    QListWidget *servers_, *list_, *mods_;
    QLabel *profTitle_;
    QComboBox *version_; QSpinBox *ram_; QLineEdit *java_, *jvm_;
    QPushButton *save_, *del_;
    QPlainTextEdit *log_; QProgressBar *bar_;
    QNetworkAccessManager *nam_;
    Account acc_;
    QString active_;     // aktive Instanz fuer den Start
    bool busy_ = false;
};
