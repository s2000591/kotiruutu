#include "paivitykset.h"

#include "kaynnistys.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace paivitykset {

QString omistaja()
{
    return QStringLiteral("s2000591");
}

Lahde ohjelmanLahde(const QString &kohde)
{
    // C:\dev\<nimi>\<Ohjelma>.exe
    // Kenoviivat itse: QDir::fromNativeSeparators ei muunna niitä muualla kuin Windowsissa (testit).
    const QString polku = QString(asetukset::laajennaYmparisto(kohde)).replace(QLatin1Char('\\'), QLatin1Char('/')).toLower();
    if (!polku.startsWith(QLatin1String("c:/dev/")) || !polku.endsWith(QLatin1String(".exe")))
        return {};
    const QString nimi = polku.mid(7).section(QLatin1Char('/'), 0, 0);
    if (nimi.isEmpty() || polku.mid(7).count(QLatin1Char('/')) != 1)
        return {};
    if (nimi == QLatin1String("lipasto"))
        return {omistaja() + QStringLiteral("/photos"), QStringLiteral("scripts/hae-lipasto.ps1")};
    return reponLahde(omistaja() + QLatin1Char('/') + nimi);
}

Lahde reponLahde(const QString &repo)
{
    const QString nimi = repo.section(QLatin1Char('/'), 1).toLower();
    if (nimi.isEmpty())
        return {};
    if (nimi == QLatin1String("photos"))
        return {repo, QStringLiteral("scripts/hae-lipasto.ps1")};
    Lahde l{repo, QStringLiteral("scripts/hae-%1.ps1").arg(nimi)};
    if (nimi == QLatin1String("loimi"))
        l.tyonkulku = QStringLiteral("Loimi Windows");
    return l;
}

QString paikallinenSkripti(const QString &repo, const QString &kansio)
{
    const QString nimi = repo.section(QLatin1Char('/'), 1).toLower();
    const QString polku = QDir(kansio).filePath(QStringLiteral("hae-%1.bat").arg(nimi));
    return !nimi.isEmpty() && QFileInfo(polku).isFile() ? polku : QString();
}

Tila vertaa(const QDateTime &exeMuokattu, const QDateTime &uusinBuildAlkoi)
{
    if (!exeMuokattu.isValid())
        return Tila::EiAsennettu;
    if (!uusinBuildAlkoi.isValid())
        return Tila::Tuntematon;
    return uusinBuildAlkoi > exeMuokattu ? Tila::Uudempi : Tila::AjanTasalla;
}

} // namespace paivitykset

SkriptinAjo::SkriptinAjo(QObject *parent) : QObject(parent) {}

void SkriptinAjo::aja(const paivitykset::Lahde &lahde)
{
    if (!lahde.kelpaa()) {
        emit valmis(lahde.repo, false, QStringLiteral("No install script known for this item"));
        return;
    }
    const QString kansio = m_kansio.isEmpty()
                               ? QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                                     .filePath(QStringLiteral("scripts"))
                               : m_kansio;
    QDir().mkpath(kansio);
    const QString tiedosto = QDir(kansio).filePath(QFileInfo(lahde.skripti).fileName());

    auto *p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p, lahde](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        emit valmis(lahde.repo, false, QStringLiteral("GitHub CLI not found: winget install GitHub.cli"));
        p->deleteLater();
    });
    connect(p, &QProcess::finished, this, [this, p, lahde, tiedosto](int koodi, QProcess::ExitStatus) {
        p->deleteLater();
        if (koodi != 0) {
            // Repossa ei ole skriptiä: koneen oma C:\dev\hae-<nimi>.bat, jos sellainen on.
            const QString oma = paivitykset::paikallinenSkripti(lahde.repo, m_paikalliset);
            if (!oma.isEmpty()) {
                QString v;
                const bool ok = kaynnistys::kaynnista(Kohde{QString(), oma, {}}, &v);
                emit valmis(lahde.repo, ok, ok ? QStringLiteral("Running %1").arg(QDir::toNativeSeparators(oma)) : v);
                return;
            }
            const QString virhe = QString::fromUtf8(p->readAllStandardError()).trimmed().section(QLatin1Char('\n'), 0, 0);
            emit valmis(lahde.repo, false,
                        QStringLiteral("Could not get %1 from %2: %3").arg(lahde.skripti, lahde.repo, virhe));
            return;
        }
        QFile f(tiedosto);
        if (!f.open(QIODevice::WriteOnly)) {
            emit valmis(lahde.repo, false, f.errorString());
            return;
        }
        f.write(p->readAllStandardOutput());
        f.close();
        // Näkyvä ikkuna: skriptit kertovat etenemisensä ja kysyvät lopuksi käynnistyksestä.
        const Kohde ps{QString(), QStringLiteral("powershell.exe"),
                       QStringLiteral("-NoProfile -ExecutionPolicy Bypass -File \"%1\"")
                           .arg(QDir::toNativeSeparators(tiedosto))};
        QString virhe;
        if (!kaynnistys::kaynnista(ps, &virhe)) {
            emit valmis(lahde.repo, false, virhe);
            return;
        }
        emit valmis(lahde.repo, true, QStringLiteral("Running %1").arg(QFileInfo(tiedosto).fileName()));
    });
    p->start(m_gh, {QStringLiteral("api"), QStringLiteral("repos/%1/contents/%2").arg(lahde.repo, lahde.skripti),
                    QStringLiteral("-H"), QStringLiteral("Accept: application/vnd.github.raw")});
}
