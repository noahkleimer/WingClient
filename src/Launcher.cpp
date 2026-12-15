#include "Launcher.h"
#include "Http.h"
#include "Paths.h"
#include "Sys.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QProcess>
#include <QFile>
#include <QDir>
#include <QDirIterator>
#include <QtConcurrent>
#include <QUuid>
#include <QCryptographicHash>
#include <atomic>
#include <QRegularExpression>
#include <QMutex>

#ifdef Q_OS_WIN
static const char *kOs = "windows";
static const QChar kCpSep = ';';
#else
static const char *kOs = "linux";
static const QChar kCpSep = ':';
#endif

namespace {
#ifdef Q_OS_WIN
const char *kUserVar = "USERNAME";
#else
const char *kUserVar = "USER";
#endif
const char *kManifest = "https://piston-meta.mojang.com/mc/game/version_manifest_v2.json";

QJsonObject jsonOf(const QByteArray &b) { return QJsonDocument::fromJson(b).object(); }

// Mojang-Regeln: erlaubt, wenn die letzte passende Regel "allow" ist. Features (demo, Aufloesung) = aus.
bool ruleAllows(const QJsonArray &rules) {
    if (rules.isEmpty()) return true;
    bool allowed = false;
    for (const QJsonValue &v : rules) {
        QJsonObject r = v.toObject();
        bool match = true;
        if (r.contains("os")) {
            QJsonObject os = r["os"].toObject();
            if (os.contains("name") && os["name"].toString() != kOs) match = false;
            if (os.contains("arch") && os["arch"].toString() == "x86" ) match = false;
        }
        if (r.contains("features")) match = false;
        if (match) allowed = (r["action"].toString() == "allow");
    }
    return allowed;
}

QString mavenName(const QString &n) { return n; }

QStringList expand(const QJsonArray &args, const QMap<QString, QString> &vars) {
    QStringList out;
    auto sub = [&](QString s) {
        for (auto it = vars.begin(); it != vars.end(); ++it) s.replace("${" + it.key() + "}", it.value());
        return s;
    };
    for (const QJsonValue &v : args) {
        if (v.isString()) { out << sub(v.toString()); continue; }
        QJsonObject o = v.toObject();
        if (!ruleAllows(o["rules"].toArray())) continue;
        QJsonValue val = o["value"];
        if (val.isString()) out << sub(val.toString());
        else for (const QJsonValue &x : val.toArray()) out << sub(x.toString());
    }
    return out;
}
} // namespace

bool Launcher::fetchVersions(QStringList &releases, QString &err) {
    auto r = Http::get(QUrl(kManifest));
    if (!r.ok()) { err = "Versionsliste nicht erreichbar (" + QString::number(r.status) + ")"; return false; }
    for (const QJsonValue &v : jsonOf(r.body)["versions"].toArray()) {
        QJsonObject o = v.toObject();
        if (o["type"].toString() == "release") releases << o["id"].toString();
    }
    return !releases.isEmpty();
}

QString Launcher::findJava(int major, const QString &configured) const {
    if (!configured.isEmpty()) return configured;
    // /usr/lib/jvm/*/release lesen (JAVA_VERSION="21.0.x")
    QString best;
#ifdef Q_OS_WIN
    const QString pf = qEnvironmentVariable("ProgramFiles", "C:/Program Files");
    const QString exe = "/bin/java.exe";
    const QStringList bases{pf + "/Java", pf + "/Eclipse Adoptium", pf + "/Microsoft", pf + "/Zulu", pf + "/BellSoft",
                            pf + "/Amazon Corretto", QDir::homePath() + "/.jdks"};
#else
    const QString exe = "/bin/java";
    const QStringList bases{"/usr/lib/jvm", QDir::homePath() + "/.sdkman/candidates/java", QDir::homePath() + "/.jdks"};
#endif
    for (const QString &base : bases) {
        for (const QString &d : QDir(base).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            QString home = base + "/" + d;
            QFile rel(home + "/release");
            if (!QFileInfo::exists(home + exe)) continue;
            int v = 0;
            if (rel.open(QIODevice::ReadOnly)) {
                QRegularExpression re("JAVA_VERSION=\"(\\d+)(?:\\.(\\d+))?");
                auto m = re.match(QString::fromUtf8(rel.readAll()));
                if (m.hasMatch()) v = m.captured(1).toInt() == 1 ? m.captured(2).toInt() : m.captured(1).toInt();
            }
            if (v >= major && best.isEmpty()) best = home + exe;
        }
    }
    return best.isEmpty() ? QString("java") : best;
}

bool Launcher::run(const Instance &inst, const Account &acc, QString &err, const QString &quickJoin) {
    const QString root = wingDir();
    emit log("Lade Versionsliste …");
    auto m = Http::get(QUrl(kManifest));
    if (!m.ok()) { err = "Versionsliste nicht erreichbar"; return false; }
    QString vurl;
    for (const QJsonValue &v : jsonOf(m.body)["versions"].toArray())
        if (v.toObject()["id"].toString() == inst.mcVersion) vurl = v.toObject()["url"].toString();
    if (vurl.isEmpty()) { err = "Version " + inst.mcVersion + " nicht gefunden"; return false; }

    const QString vdir = root + "/versions/" + inst.mcVersion;
    const QString vjson = vdir + "/" + inst.mcVersion + ".json";
    if (!Http::download(QUrl(vurl), vjson, {}, &err)) return false;
    QFile vf(vjson); vf.open(QIODevice::ReadOnly);
    QJsonObject ver = jsonOf(vf.readAll());

    // ---- Download-Liste
    struct Job { QString url, path, sha1; };
    QList<Job> jobs;
    QStringList cp, nativeJars;
    const QString libs = root + "/libraries";
    for (const QJsonValue &lv : ver["libraries"].toArray()) {
        QJsonObject lib = lv.toObject();
        if (!ruleAllows(lib["rules"].toArray())) continue;
        QJsonObject dl = lib["downloads"].toObject();
        if (dl.contains("artifact")) {
            QJsonObject a = dl["artifact"].toObject();
            QString p = libs + "/" + a["path"].toString();
            jobs << Job{a["url"].toString(), p, a["sha1"].toString()};
            // arm-Varianten auf x86_64 nicht in den Classpath
            const QString ap = a["path"].toString();
            if (!ap.contains("natives-linux-arm") && !ap.contains("natives-windows-arm") && !ap.contains("natives-windows-x86")) cp << p;
        }
        QString nk = lib["natives"].toObject()[kOs].toString().replace("${arch}", "64");
        if (!nk.isEmpty() && dl["classifiers"].toObject().contains(nk)) {
            QJsonObject a = dl["classifiers"].toObject()[nk].toObject();
            QString p = libs + "/" + a["path"].toString();
            jobs << Job{a["url"].toString(), p, a["sha1"].toString()};
            nativeJars << p;
        }
    }
    QJsonObject cdl = ver["downloads"].toObject()["client"].toObject();
    const QString clientJar = vdir + "/" + inst.mcVersion + ".jar";
    jobs << Job{cdl["url"].toString(), clientJar, cdl["sha1"].toString()};
    cp << clientJar;

    // ---- Assets
    QJsonObject ai = ver["assetIndex"].toObject();
    const QString assetsDir = root + "/assets";
    const QString idxPath = assetsDir + "/indexes/" + ai["id"].toString() + ".json";
    if (!Http::download(QUrl(ai["url"].toString()), idxPath, ai["sha1"].toString(), &err)) return false;
    QFile af(idxPath); af.open(QIODevice::ReadOnly);
    QJsonObject objs = jsonOf(af.readAll())["objects"].toObject();
    for (auto it = objs.begin(); it != objs.end(); ++it) {
        QString h = it.value().toObject()["hash"].toString();
        jobs << Job{"https://resources.download.minecraft.net/" + h.left(2) + "/" + h, assetsDir + "/objects/" + h.left(2) + "/" + h, h};
    }

    emit log(QString("Lade %1 Dateien (nur fehlende) …").arg(jobs.size()));
    std::atomic<int> done{0};
    std::atomic<bool> failed{false};
    QMutex errMx; QString firstErr;
    const int total = jobs.size();
    emit progress(0, total);
    QThreadPool pool; pool.setMaxThreadCount(12);
    QList<QFuture<void>> futs;
    for (const Job &j : jobs) {
        futs << QtConcurrent::run(&pool, [&, j] {
            if (!failed) {
                QString e;
                if (!Http::download(QUrl(j.url), j.path, j.sha1, &e)) { failed = true; QMutexLocker l(&errMx); if (firstErr.isEmpty()) firstErr = e; }
            }
            int d = ++done;
            if (d % 25 == 0 || d == total) emit progress(d, total);
        });
    }
    for (auto &f : futs) f.waitForFinished();
    if (failed) { err = "Download fehlgeschlagen: " + firstErr; return false; }

    // ---- Natives (Altversionen mit Classifier) entpacken
    const QString natDir = vdir + "/natives";
    QDir().mkpath(natDir);
    for (const QString &jar : nativeJars)
#ifdef Q_OS_WIN
        QProcess::execute("tar", {"-xf", jar, "-C", natDir, "*.dll"});   // bsdtar ist ab Windows 10 dabei
#else
        QProcess::execute("unzip", {"-o", "-q", "-j", jar, "*.so", "-d", natDir});
#endif

    // ---- Start
    const QString gameDir = inst.dir() + "/minecraft";
    QDir().mkpath(gameDir);
    const bool offline = !acc.valid();
    QString uuid = acc.uuid, name = acc.name;
    if (offline) {
        name = qEnvironmentVariable(kUserVar, "Player");
        uuid = QUuid::createUuidV3(QUuid(), QString("OfflinePlayer:" + name).toUtf8()).toString(QUuid::Id128);
    }
    QMap<QString, QString> vars{
        {"auth_player_name", name}, {"version_name", inst.mcVersion}, {"game_directory", gameDir},
        {"assets_root", assetsDir}, {"assets_index_name", ai["id"].toString()}, {"auth_uuid", uuid},
        {"auth_access_token", offline ? "0" : acc.mcToken}, {"clientid", "wingclient"}, {"auth_xuid", "0"},
        {"user_type", offline ? "legacy" : "msa"}, {"version_type", "WingClient"}, {"natives_directory", natDir},
        {"launcher_name", "WingClient"}, {"launcher_version", WING_VERSION}, {"classpath", cp.join(kCpSep)},
        {"library_directory", libs}, {"classpath_separator", QString(kCpSep)}, {"user_properties", "{}"},
        {"game_assets", assetsDir + "/virtual/legacy"}, {"auth_session", "token:0:0"}};

    QStringList jvm, game;
    if (ver.contains("arguments")) {
        jvm = expand(ver["arguments"].toObject()["jvm"].toArray(), vars);
        game = expand(ver["arguments"].toObject()["game"].toArray(), vars);
    } else {   // Altformat (<=1.12)
        jvm = {"-Djava.library.path=" + natDir, "-cp", cp.join(kCpSep)};
        for (QString a : ver["minecraftArguments"].toString().split(' ', Qt::SkipEmptyParts)) {
            for (auto it = vars.begin(); it != vars.end(); ++it) a.replace("${" + it.key() + "}", it.value());
            game << a;
        }
    }
    if (!quickJoin.isEmpty()) {
        const int minor = inst.mcVersion.section('.', 1, 1).toInt();
        if (minor >= 20) game << "--quickPlayMultiplayer" << quickJoin;
        else { game << "--server" << quickJoin.section(':', 0, 0); if (quickJoin.contains(':')) game << "--port" << quickJoin.section(':', 1, 1); }
    }
    int major = ver["javaVersion"].toObject()["majorVersion"].toInt(8);
    QString java = findJava(major, inst.javaPath);
    QStringList args{QString("-Xmx%1M").arg(inst.ramMb), QString("-Xms%1M").arg(qMin(inst.ramMb, 1024))};
    args << inst.jvmArgs.split(' ', Qt::SkipEmptyParts) << jvm << ver["mainClass"].toString() << game;

    emit log(QString("Starte mit %1 (Java %2 erforderlich) als %3%4").arg(java).arg(major).arg(name, offline ? " [Offline]" : ""));
    QProcess p;
    p.setWorkingDirectory(gameDir);
    p.setProcessEnvironment(Sys::cleanEnv());
    p.setProcessChannelMode(QProcess::MergedChannels);
    QObject::connect(&p, &QProcess::readyRead, [&] {
        for (const QByteArray &l : p.readAll().split('\n')) if (!l.trimmed().isEmpty()) emit log(QString::fromUtf8(l));
    });
    p.start(java, args);
    if (!p.waitForStarted(15000)) { err = "Java konnte nicht gestartet werden: " + java; return false; }
    while (!p.waitForFinished(500)) {}
    if (p.exitStatus() == QProcess::CrashExit || p.exitCode() != 0) { err = QString("Minecraft beendet (Code %1)").arg(p.exitCode()); return false; }
    return true;
}
