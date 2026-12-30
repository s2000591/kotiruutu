#include "buildit.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>

#include <algorithm>

namespace buildit {

QByteArray ghKentat()
{
    return QByteArrayLiteral("status,conclusion,displayTitle,headBranch,workflowName,createdAt,url");
}

BuildTila jasenna(const QByteArray &ghJson)
{
    BuildTila t;
    QJsonParseError jv;
    const QJsonDocument d = QJsonDocument::fromJson(ghJson, &jv);
    if (jv.error != QJsonParseError::NoError || !d.isArray()) {
        t.tila = BuildTila::Tila::Virhe;
        t.virhe = QStringLiteral("Unexpected answer from gh");
        return t;
    }
    const QJsonArray a = d.array();
    if (a.isEmpty()) {
        t.tila = BuildTila::Tila::EiAjoja;
        return t;
    }
    const QJsonObject o = a.first().toObject();
    t.otsikko = o.value(QStringLiteral("displayTitle")).toString().section(QLatin1Char('\n'), 0, 0);
    t.haara = o.value(QStringLiteral("headBranch")).toString();
    t.tyonkulku = o.value(QStringLiteral("workflowName")).toString();
    t.osoite = o.value(QStringLiteral("url")).toString();
    t.aika = QDateTime::fromString(o.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
    const QString status = o.value(QStringLiteral("status")).toString();
    const QString conclusion = o.value(QStringLiteral("conclusion")).toString();
    if (status == QLatin1String("completed")) {
        if (conclusion == QLatin1String("success"))
            t.tila = BuildTila::Tila::Onnistui;
        else if (conclusion == QLatin1String("cancelled") || conclusion == QLatin1String("skipped"))
            t.tila = BuildTila::Tila::Peruttu;
        else
            t.tila = BuildTila::Tila::Epaonnistui;  // failure, timed_out, startup_failure …
    } else if (status == QLatin1String("queued") || status == QLatin1String("waiting")
               || status == QLatin1String("pending") || status == QLatin1String("requested")) {
        t.tila = BuildTila::Tila::Jonossa;
    } else {
        t.tila = BuildTila::Tila::Kaynnissa;  // in_progress
    }
    return t;
}

QString tilanMerkki(BuildTila::Tila t)
{
    switch (t) {
    case BuildTila::Tila::Haetaan: return QStringLiteral("…");
    case BuildTila::Tila::Onnistui: return QStringLiteral("✓");
    case BuildTila::Tila::Epaonnistui: return QStringLiteral("✗");
    case BuildTila::Tila::Kaynnissa: return QStringLiteral("⟳");
    case BuildTila::Tila::Jonossa: return QStringLiteral("◷");
    case BuildTila::Tila::Peruttu: return QStringLiteral("–");
    case BuildTila::Tila::EiAjoja: return QStringLiteral("·");
    case BuildTila::Tila::Virhe: return QStringLiteral("!");
    }
    return {};
}

QString tilanNimi(BuildTila::Tila t)
{
    switch (t) {
    case BuildTila::Tila::Haetaan: return QStringLiteral("Checking");
    case BuildTila::Tila::Onnistui: return QStringLiteral("Passed");
    case BuildTila::Tila::Epaonnistui: return QStringLiteral("Failed");
    case BuildTila::Tila::Kaynnissa: return QStringLiteral("Running");
    case BuildTila::Tila::Jonossa: return QStringLiteral("Queued");
    case BuildTila::Tila::Peruttu: return QStringLiteral("Cancelled");
    case BuildTila::Tila::EiAjoja: return QStringLiteral("No runs");
    case BuildTila::Tila::Virhe: return QStringLiteral("Error");
    }
    return {};
}

QString ika(const QDateTime &aika, const QDateTime &nyt)
{
    if (!aika.isValid())
        return {};
    const qint64 s = aika.secsTo(nyt);
    if (s < 60)
        return QStringLiteral("just now");
    if (s < 3600)
        return QStringLiteral("%1 min ago").arg(s / 60);
    if (s < 86400)
        return QStringLiteral("%1 h ago").arg(s / 3600);
    return QStringLiteral("%1 d ago").arg(s / 86400);
}

bool kesken(BuildTila::Tila t)
{
    return t == BuildTila::Tila::Kaynnissa || t == BuildTila::Tila::Jonossa;
}

QStringList viimeisetRepot(const QByteArray &ghJson, const QDateTime &alku, bool *ok)
{
    QJsonParseError jv;
    const QJsonDocument d = QJsonDocument::fromJson(ghJson, &jv);
    const bool kelpaa = jv.error == QJsonParseError::NoError && d.isArray();
    if (ok)
        *ok = kelpaa;
    if (!kelpaa)
        return {};
    QList<QPair<QDateTime, QString>> loydetyt;
    for (const QJsonValue &v : d.array()) {
        const QString nimi = v.toObject().value(QStringLiteral("nameWithOwner")).toString();
        const QDateTime aika = QDateTime::fromString(v.toObject().value(QStringLiteral("pushedAt")).toString(), Qt::ISODate);
        if (!nimi.isEmpty() && aika.isValid() && aika >= alku)
            loydetyt.append({aika, nimi});
    }
    std::sort(loydetyt.begin(), loydetyt.end(), [](const auto &a, const auto &b) {
        return a.first != b.first ? a.first > b.first : a.second < b.second;
    });
    QStringList tulos;
    for (const auto &l : loydetyt)
        tulos.append(l.second);
    return tulos;
}

} // namespace buildit

namespace {

constexpr int Aikaraja = 60 * 1000;  // jumittunut gh lopetetaan, jotta jono ei pysähdy

void pysaytaLapset(QObject *o)
{
    for (QProcess *p : o->findChildren<QProcess *>()) {
        p->disconnect(o);
        p->kill();
        p->waitForFinished(1000);
    }
}

} // namespace

BuildHaku::BuildHaku(QObject *parent) : QObject(parent) {}

BuildHaku::~BuildHaku()
{
    m_jono.clear();
    pysaytaLapset(this);
}

void BuildHaku::hae(const QString &repo, const QStringList &lisaehdot)
{
    m_jono.enqueue({repo, lisaehdot});
    seuraava();
}

void BuildHaku::seuraava()
{
    while (m_ajossa < Rinnakkain && !m_jono.isEmpty()) {
        ++m_ajossa;
        kaynnista(m_jono.dequeue());
    }
}

void BuildHaku::valmistui(const QString &repo, const BuildTila &tila)
{
    --m_ajossa;
    emit valmis(repo, tila);
    seuraava();
}

void BuildHaku::kaynnista(const Pyynto &pyynto)
{
    const QString repo = pyynto.repo;
    auto *p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p, repo](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;  // muut virheet tulevat finished-signaalin kautta
        p->deleteLater();
        BuildTila t;
        t.tila = BuildTila::Tila::Virhe;
        t.virhe = QStringLiteral("GitHub CLI not found: winget install GitHub.cli, then gh auth login");
        // Jonon kautta: virhe voi tulla jo start()-kutsun sisällä.
        QMetaObject::invokeMethod(this, [this, repo, t] { valmistui(repo, t); }, Qt::QueuedConnection);
    });
    connect(p, &QProcess::finished, this, [this, p, repo](int koodi, QProcess::ExitStatus loppu) {
        p->deleteLater();
        BuildTila t;
        if (loppu == QProcess::NormalExit && koodi == 0) {
            t = buildit::jasenna(p->readAllStandardOutput());
        } else {
            t.tila = BuildTila::Tila::Virhe;
            const QString viesti = QString::fromUtf8(p->readAllStandardError()).trimmed();
            t.virhe = loppu != QProcess::NormalExit ? QStringLiteral("gh did not answer")
                      : viesti.isEmpty()            ? QStringLiteral("gh failed (exit %1)").arg(koodi)
                                                    : viesti.section(QLatin1Char('\n'), 0, 0);
        }
        valmistui(repo, t);
    });
    QTimer::singleShot(Aikaraja, p, [p] { p->kill(); });
    p->start(m_gh, QStringList{QStringLiteral("run"), QStringLiteral("list"), QStringLiteral("-R"), repo,
                               QStringLiteral("-L"), QStringLiteral("1"), QStringLiteral("--json"),
                               QString::fromLatin1(buildit::ghKentat())}
                       + m_suodatin + pyynto.ehdot);
}

RepoLuettelo::RepoLuettelo(QObject *parent) : QObject(parent) {}

RepoLuettelo::~RepoLuettelo()
{
    pysaytaLapset(this);
}

void RepoLuettelo::hae(const QString &omistaja, const QDateTime &alku)
{
    auto *p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        p->deleteLater();
        QMetaObject::invokeMethod(this, [this] { emit valmis(false, {}); }, Qt::QueuedConnection);
    });
    connect(p, &QProcess::finished, this, [this, p, alku](int koodi, QProcess::ExitStatus loppu) {
        p->deleteLater();
        bool ok = loppu == QProcess::NormalExit && koodi == 0;
        QStringList repot;
        if (ok)
            repot = buildit::viimeisetRepot(p->readAllStandardOutput(), alku, &ok);
        emit valmis(ok, repot);
    });
    QTimer::singleShot(Aikaraja, p, [p] { p->kill(); });
    p->start(m_gh, {QStringLiteral("repo"), QStringLiteral("list"), omistaja, QStringLiteral("--limit"), QStringLiteral("200"),
                    QStringLiteral("--no-archived"), QStringLiteral("--source"), QStringLiteral("--json"),
                    QStringLiteral("nameWithOwner,pushedAt")});
}
