#include "kaynnistys.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QUrl>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shellapi.h>
#endif

namespace kaynnistys {

static bool onOsoite(const QString &k)
{
    // "C:\..." ei ole osoite, vaikka siinä on kaksoispiste.
    static const QStringList etuliitteet = {QStringLiteral("ms-settings:"), QStringLiteral("http://"),
                                           QStringLiteral("https://"), QStringLiteral("shell:"),
                                           QStringLiteral("mailto:")};
    for (const QString &e : etuliitteet)
        if (k.startsWith(e, Qt::CaseInsensitive))
            return true;
    return false;
}

static bool onPelkkaNimi(const QString &k)
{
    // appwiz.cpl, devmgmt.msc, rundll32.exe: Windows löytää nämä itse (System32).
    return !k.contains(QLatin1Char('/')) && !k.contains(QLatin1Char('\\')) && !k.contains(QLatin1Char(':'));
}

Laji laji(const QString &kohde)
{
    const QString k = kohde.trimmed();
    if (k.startsWith(QStringLiteral("ms-settings:"), Qt::CaseInsensitive))
        return Laji::Asetussivu;
    if (onOsoite(k))
        return Laji::Osoite;
    const QString pieni = k.toLower();
    if (pieni.endsWith(QStringLiteral(".cpl")))
        return Laji::Ohjauspaneeli;
    if (pieni.endsWith(QStringLiteral(".msc")))
        return Laji::Konsoli;
    if (pieni.endsWith(QStringLiteral(".lnk")) || pieni.endsWith(QStringLiteral(".url")))
        return Laji::Pikakuvake;
    if (pieni.endsWith(QStringLiteral(".exe")) || pieni.endsWith(QStringLiteral(".bat"))
        || pieni.endsWith(QStringLiteral(".cmd")) || pieni.endsWith(QStringLiteral(".ps1")))
        return Laji::Ohjelma;
    const QFileInfo fi(asetukset::laajennaYmparisto(k));
    if (fi.isDir())
        return Laji::Kansio;
    if (fi.exists())
        return Laji::Tuntematon;
    // Puuttuva polku ilman tiedostopäätettä on todennäköisimmin kansio (esim. C:\dev toisella koneella).
    if (!onPelkkaNimi(k) && fi.suffix().isEmpty())
        return Laji::Kansio;
    return Laji::Tuntematon;
}

QString lajinNimi(Laji l)
{
    switch (l) {
    case Laji::Ohjelma: return QStringLiteral("Program");
    case Laji::Kansio: return QStringLiteral("Folder");
    case Laji::Asetussivu: return QStringLiteral("Windows Settings");
    case Laji::Ohjauspaneeli: return QStringLiteral("Control Panel");
    case Laji::Konsoli: return QStringLiteral("Management console");
    case Laji::Pikakuvake: return QStringLiteral("Shortcut");
    case Laji::Osoite: return QStringLiteral("Address");
    case Laji::Tuntematon: return QStringLiteral("File");
    }
    return {};
}

bool loytyy(const QString &kohde)
{
    const QString k = kohde.trimmed();
    if (k.isEmpty())
        return false;
    if (onOsoite(k) || onPelkkaNimi(k))
        return true;
    return QFileInfo::exists(asetukset::laajennaYmparisto(k));
}

bool kaynnista(const Kohde &kohde, QString *virhe)
{
    const QString k = asetukset::laajennaYmparisto(kohde.kohde.trimmed());
    const QString arg = asetukset::laajennaYmparisto(kohde.argumentit);
    if (k.isEmpty()) {
        if (virhe)
            *virhe = QStringLiteral("No target set.");
        return false;
    }
    if (!loytyy(k)) {
        if (virhe)
            *virhe = QStringLiteral("Not found: %1").arg(QDir::toNativeSeparators(k));
        return false;
    }
#ifdef Q_OS_WIN
    const QString polku = onOsoite(k) ? k : QDir::toNativeSeparators(k);
    // Ohjelman työkansioksi sen oma kansio (moni ohjelma etsii tiedostojaan sieltä).
    QString tyokansio;
    const QFileInfo fi(polku);
    if (!onOsoite(k) && fi.isFile())
        tyokansio = QDir::toNativeSeparators(fi.absolutePath());
    const auto tulos = reinterpret_cast<INT_PTR>(ShellExecuteW(
        nullptr, L"open", reinterpret_cast<LPCWSTR>(polku.utf16()),
        arg.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(arg.utf16()),
        tyokansio.isEmpty() ? nullptr : reinterpret_cast<LPCWSTR>(tyokansio.utf16()), SW_SHOWNORMAL));
    if (tulos <= 32) {
        if (virhe)
            *virhe = QStringLiteral("Windows could not open %1 (error %2).").arg(polku).arg(tulos);
        return false;
    }
    return true;
#else
    // Muut järjestelmät: vain kehitystä ja testejä varten.
    bool ok;
    if (onOsoite(k))
        ok = QDesktopServices::openUrl(QUrl(k));
    else if (QFileInfo(k).isDir())
        ok = QDesktopServices::openUrl(QUrl::fromLocalFile(k));
    else
        ok = QProcess::startDetached(k, asetukset::jaaArgumentit(arg), QFileInfo(k).absolutePath());
    if (!ok && virhe)
        *virhe = QStringLiteral("Could not open %1.").arg(k);
    return ok;
#endif
}

} // namespace kaynnistys
