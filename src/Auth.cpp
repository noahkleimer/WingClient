#include "Auth.h"
#include "Http.h"
#include "Paths.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QThread>
#include <QElapsedTimer>
#include <QSettings>

namespace Auth {
static const char *kTenant = "https://login.microsoftonline.com/consumers/oauth2/v2.0/";
static const char *kScope = "XboxLive.signin offline_access";
// Standard-Client-ID der WingClient-Azure-App (überschreibbar per $WING_CLIENT_ID oder Einstellungen)
static const char *kDefaultClientId = "62aabadd-1be7-4630-8938-612bf183d488";

QString clientId() {
    QString e = qEnvironmentVariable("WING_CLIENT_ID");
    if (!e.isEmpty()) return e;
    const QString s = QSettings("WingClient", "WingClient").value("clientId").toString();
    return s.isEmpty() ? QString(kDefaultClientId) : s;
}
void setClientId(const QString &id) { QSettings("WingClient", "WingClient").setValue("clientId", id.trimmed()); }

static QJsonObject obj(const Http::Reply &r) { return QJsonDocument::fromJson(r.body).object(); }

// Access-Token (Microsoft) -> Xbox Live -> XSTS -> Minecraft -> Profil
static bool minecraftFrom(const QString &msAccess, Account &acc, QString &err) {
    auto xbl = Http::postJson(QUrl("https://user.auth.xboxlive.com/user/authenticate"),
        {{"Properties", QJsonObject{{"AuthMethod", "RPS"}, {"SiteName", "user.auth.xboxlive.com"}, {"RpsTicket", "d=" + msAccess}}},
         {"RelyingParty", "http://auth.xboxlive.com"}, {"TokenType", "JWT"}});
    if (!xbl.ok()) { err = "Xbox-Live-Anmeldung fehlgeschlagen (" + QString::number(xbl.status) + ") " + xbl.error; return false; }
    QString xblToken = obj(xbl)["Token"].toString();
    QString uhs = obj(xbl)["DisplayClaims"].toObject()["xui"].toArray().at(0).toObject()["uhs"].toString();

    auto xsts = Http::postJson(QUrl("https://xsts.auth.xboxlive.com/xsts/authorize"),
        {{"Properties", QJsonObject{{"SandboxId", "RETAIL"}, {"UserTokens", QJsonArray{xblToken}}}},
         {"RelyingParty", "rp://api.minecraftservices.com/"}, {"TokenType", "JWT"}});
    if (!xsts.ok()) {
        quint64 xerr = static_cast<quint64>(obj(xsts)["XErr"].toDouble());
        if (xerr == 2148916233) err = "Dieses Microsoft-Konto hat kein Xbox-Profil.";
        else if (xerr == 2148916238) err = "Konto gehört zu einem Kind: Familienfreigabe nötig.";
        else err = "XSTS-Fehler (" + QString::number(xsts.status) + ")";
        return false;
    }
    QString xstsToken = obj(xsts)["Token"].toString();

    auto mc = Http::postJson(QUrl("https://api.minecraftservices.com/authentication/login_with_xbox"),
        {{"identityToken", "XBL3.0 x=" + uhs + ";" + xstsToken}});
    if (!mc.ok()) { err = "Minecraft-Login fehlgeschlagen (" + QString::number(mc.status) + ")"; return false; }
    acc.mcToken = obj(mc)["access_token"].toString();

    auto prof = Http::get(QUrl("https://api.minecraftservices.com/minecraft/profile"), acc.mcToken.toUtf8());
    if (prof.status == 404) { err = "Auf diesem Konto ist kein Minecraft Java Edition vorhanden."; acc.mcToken.clear(); return false; }
    if (!prof.ok()) { err = "Profilabruf fehlgeschlagen (" + QString::number(prof.status) + ")"; acc.mcToken.clear(); return false; }
    acc.name = obj(prof)["name"].toString();
    acc.uuid = obj(prof)["id"].toString();
    return true;
}

bool login(Account &acc, QString &err, const std::function<void(QString, QString)> &onCode) {
    if (clientId().isEmpty()) { err = "Keine Azure-Client-ID gesetzt (Einstellungen → Client-ID)."; return false; }
    auto dc = Http::postForm(QUrl(QString(kTenant) + "devicecode"), {{"client_id", clientId()}, {"scope", kScope}});
    QJsonObject d = obj(dc);
    if (!dc.ok() || d["device_code"].toString().isEmpty()) { err = "Device-Code-Anfrage fehlgeschlagen: " + d["error_description"].toString(dc.error); return false; }
    onCode(d["user_code"].toString(), d["verification_uri"].toString());
    int interval = qMax(2, d["interval"].toInt(5));
    QElapsedTimer life; life.start();
    const qint64 maxMs = qint64(d["expires_in"].toInt(900)) * 1000;
    while (life.elapsed() < maxMs) {
        QThread::sleep(interval);
        auto tr = Http::postForm(QUrl(QString(kTenant) + "token"),
            {{"grant_type", "urn:ietf:params:oauth:grant-type:device_code"}, {"client_id", clientId()}, {"device_code", d["device_code"].toString()}});
        QJsonObject t = obj(tr);
        QString e = t["error"].toString();
        if (e == "authorization_pending") continue;
        if (e == "slow_down") { interval += 5; continue; }
        if (!e.isEmpty()) { err = "Login abgebrochen: " + t["error_description"].toString(e); return false; }
        acc.refreshToken = t["refresh_token"].toString();
        if (!minecraftFrom(t["access_token"].toString(), acc, err)) return false;
        save(acc);
        return true;
    }
    err = "Der Code ist abgelaufen.";
    return false;
}

bool refresh(Account &acc, QString &err) {
    if (acc.refreshToken.isEmpty()) { err = "Nicht angemeldet."; return false; }
    auto tr = Http::postForm(QUrl(QString(kTenant) + "token"),
        {{"grant_type", "refresh_token"}, {"client_id", clientId()}, {"refresh_token", acc.refreshToken}, {"scope", kScope}});
    QJsonObject t = obj(tr);
    if (!tr.ok()) { err = "Sitzung abgelaufen, bitte neu anmelden."; return false; }
    if (!t["refresh_token"].toString().isEmpty()) acc.refreshToken = t["refresh_token"].toString();
    if (!minecraftFrom(t["access_token"].toString(), acc, err)) return false;
    save(acc);
    return true;
}

bool loadSaved(Account &acc) {
    QFile f(wingDir() + "/account.json");
    if (!f.open(QIODevice::ReadOnly)) return false;
    QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    acc.name = o["name"].toString(); acc.uuid = o["uuid"].toString(); acc.refreshToken = o["refresh"].toString();
    return !acc.refreshToken.isEmpty();
}

void save(const Account &acc) {
    QFile f(wingDir() + "/account.json");
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner);   // 0600: enthaelt Refresh-Token
    f.write(QJsonDocument(QJsonObject{{"name", acc.name}, {"uuid", acc.uuid}, {"refresh", acc.refreshToken}}).toJson());
}

void forget() { QFile::remove(wingDir() + "/account.json"); }
}
