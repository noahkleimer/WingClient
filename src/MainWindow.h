#pragma once
#include <QMainWindow>
#include "Instance.h"
#include "Auth.h"

class QListWidget; class QComboBox; class QSpinBox; class QLineEdit; class QPushButton;
class QPlainTextEdit; class QProgressBar; class QLabel; class Launcher;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
private slots:
    void onSelect();
    void newInstance();
    void saveInstance();
    void deleteInstance();
    void play();
    void accountClicked();
    void setClientId();
    void appendLog(const QString &s);
private:
    void reloadInstances(const QString &select = {});
    void updateAccountUi();
    void setBusy(bool b);
    Instance current() const;

    QListWidget *list_; QLabel *title_; QComboBox *version_; QSpinBox *ram_; QLineEdit *java_, *jvm_;
    QPushButton *play_, *account_, *save_, *del_; QPlainTextEdit *log_; QProgressBar *bar_; QLabel *who_;
    Account acc_;
    bool busy_ = false;
};
