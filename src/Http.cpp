#include "Http.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QEventLoop>
#include <QTimer>
#include <QJsonDocument>
#include <QUrlQuery>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QCryptographicHash>

namespace Http {
static Reply run(QNetworkRequest req, const QByteArray &method, const QByteArray &data) {
    QNetworkAccessManager nam;
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setHeader(QNetworkRequest::UserAgentHeader, "WingClient/" WING_VERSION);
    QNetworkReply *r = method == "GET" ? nam.get(req) : nam.post(req, data);
    QEventLoop loop;
    QTimer t; t.setSingleShot(true);
    QObject::connect(&t, &QTimer::timeout, &loop, &QEventLoop::quit);
    QObject::connect(r, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    t.start(60000);
    loop.exec();
    Reply out;
    if (!r->isFinished()) { r->abort(); out.error = "Zeitüberschreitung"; }
    out.status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    out.body = r->readAll();
    if (out.status == 0 && out.error.isEmpty()) out.error = r->errorString();
    r->deleteLater();
    return out;
}
Reply get(const QUrl &url, const QByteArray &bearer) {
    QNetworkRequest req(url);
    if (!bearer.isEmpty()) req.setRawHeader("Authorization", "Bearer " + bearer);
    return run(req, "GET", {});
}
Reply postJson(const QUrl &url, const QJsonObject &obj) {
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("Accept", "application/json");
    return run(req, "POST", QJsonDocument(obj).toJson(QJsonDocument::Compact));
}
Reply postForm(const QUrl &url, const QList<QPair<QString, QString>> &fields) {
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    QByteArray body;
    for (auto &f : fields) {
        if (!body.isEmpty()) body += '&';
        body += QUrl::toPercentEncoding(f.first) + '=' + QUrl::toPercentEncoding(f.second);
    }
    return run(req, "POST", body);
}
static QString sha1Of(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(&f);
    return QString::fromLatin1(h.result().toHex());
}
bool download(const QUrl &url, const QString &path, const QString &sha1, QString *err) {
    if (QFileInfo::exists(path) && (sha1.isEmpty() || sha1Of(path) == sha1)) return true;
    for (int attempt = 0; attempt < 3; ++attempt) {
        Reply r = get(url);
        if (!r.ok()) { if (err) *err = QString("HTTP %1 %2 (%3)").arg(r.status).arg(r.error, url.toString()); continue; }
        if (!sha1.isEmpty() && QString::fromLatin1(QCryptographicHash::hash(r.body, QCryptographicHash::Sha1).toHex()) != sha1) {
            if (err) *err = "Prüfsumme falsch: " + url.toString();
            continue;
        }
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path + ".part");
        if (!f.open(QIODevice::WriteOnly) || f.write(r.body) != r.body.size()) { if (err) *err = "Schreibfehler: " + path; return false; }
        f.close();
        QFile::remove(path);
        return f.rename(path);
    }
    return false;
}
}
