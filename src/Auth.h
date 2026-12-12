#pragma once
#include <QString>
#include <functional>

struct Account {
    QString name, uuid, mcToken;   // mcToken nur zur Laufzeit
    QString refreshToken;          // wird gespeichert
    bool valid() const { return !mcToken.isEmpty(); }
};

// Microsoft/Xbox/Minecraft-Login (Device-Code-Flow). Blockierend -> nur im Worker-Thread.
namespace Auth {
QString clientId();                      // aus Einstellungen / $WING_CLIENT_ID
void setClientId(const QString &id);
// onCode(userCode, verificationUri) wird aufgerufen, sobald der Code angezeigt werden soll.
bool login(Account &acc, QString &err, const std::function<void(QString, QString)> &onCode);
// Mit gespeichertem Refresh-Token anmelden.
bool refresh(Account &acc, QString &err);
bool loadSaved(Account &acc);            // liest nur Name/UUID/Refresh-Token
void save(const Account &acc);
void forget();
}
