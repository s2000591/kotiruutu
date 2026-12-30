#include "lataukset.h"

#include <QDir>
#include <QStandardPaths>

namespace lataukset {

QString oletuskansio()
{
    return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
}

Tila laske(const QString &kansio, const QDateTime &nyt)
{
    Tila t;
    const QDir d(kansio);
    if (kansio.isEmpty() || !d.exists())
        return t;
    t.loytyy = true;
    static const QStringList keskenPaatteet{QStringLiteral("crdownload"), QStringLiteral("part"), QStringLiteral("tmp"),
                                            QStringLiteral("download")};
    for (const QFileInfo &fi : d.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (fi.fileName().compare(QLatin1String("desktop.ini"), Qt::CaseInsensitive) == 0)
            continue;
        ++t.kohteita;
        if (fi.lastModified().date() == nyt.date())
            ++t.tanaan;
        if (fi.isFile() && keskenPaatteet.contains(fi.suffix().toLower()))
            ++t.kesken;
    }
    return t;
}

QString teksti(const Tila &t)
{
    if (!t.loytyy)
        return QStringLiteral("Downloads: folder not found");
    if (t.kohteita == 0)
        return QStringLiteral("Downloads: empty");
    QString s = QStringLiteral("Downloads: %1 item%2").arg(t.kohteita).arg(t.kohteita == 1 ? QString() : QStringLiteral("s"));
    if (t.tanaan > 0)
        s += QStringLiteral(" · %1 new today").arg(t.tanaan);
    if (t.kesken > 0)
        s += QStringLiteral(" · %1 unfinished").arg(t.kesken);
    return s;
}

} // namespace lataukset
