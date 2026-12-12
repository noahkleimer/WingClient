#pragma once
#include <QByteArray>
#include <QString>
#include <QUrl>
#include <QJsonObject>

// Blockierende HTTP-Helfer (nur aus Worker-Threads aufrufen).
namespace Http {
struct Reply { int status = 0; QByteArray body; QString error; bool ok() const { return status >= 200 && status < 300; } };
Reply get(const QUrl &url, const QByteArray &bearer = {});
Reply postJson(const QUrl &url, const QJsonObject &obj);
Reply postForm(const QUrl &url, const QList<QPair<QString, QString>> &fields);
// Laedt nach path; ueberspringt wenn Datei existiert und sha1 passt (sha1 leer = nur Existenz).
bool download(const QUrl &url, const QString &path, const QString &sha1, QString *err = nullptr);
}
