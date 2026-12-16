#include "buildit.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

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

} // namespace buildit

BuildHaku::BuildHaku(QObject *parent) : QObject(parent) {}

BuildHaku::~BuildHaku()
{
    for (QProcess *p : findChildren<QProcess *>()) {
        p->disconnect(this);
        p->kill();
        p->waitForFinished(1000);
    }
}

void BuildHaku::hae(const QString &repo)
{
    auto *p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p, repo](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;  // muut virheet tulevat finished-signaalin kautta
        BuildTila t;
        t.tila = BuildTila::Tila::Virhe;
        t.virhe = QStringLiteral("GitHub CLI not found: winget install GitHub.cli, then gh auth login");
        emit valmis(repo, t);
        p->deleteLater();
    });
    connect(p, &QProcess::finished, this, [this, p, repo](int koodi, QProcess::ExitStatus) {
        BuildTila t;
        if (koodi == 0) {
            t = buildit::jasenna(p->readAllStandardOutput());
        } else {
            t.tila = BuildTila::Tila::Virhe;
            const QString viesti = QString::fromUtf8(p->readAllStandardError()).trimmed();
            t.virhe = viesti.isEmpty() ? QStringLiteral("gh failed (exit %1)").arg(koodi) : viesti.section(QLatin1Char('\n'), 0, 0);
        }
        emit valmis(repo, t);
        p->deleteLater();
    });
    p->start(m_gh, QStringList{QStringLiteral("run"), QStringLiteral("list"), QStringLiteral("-R"), repo,
                               QStringLiteral("-L"), QStringLiteral("1"), QStringLiteral("--json"),
                               QString::fromLatin1(buildit::ghKentat())}
                       + m_suodatin);
}
