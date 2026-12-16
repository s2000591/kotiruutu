#include "teemat.h"

#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>

namespace teemat {

QString normalisoi(const QString &nimi)
{
    const QString n = nimi.trimmed().toLower();
    if (n == QLatin1String("dark") || n == QLatin1String("system"))
        return n;
    return QStringLiteral("light");
}

QString seuraava(const QString &nimi)
{
    const QString n = normalisoi(nimi);
    if (n == QLatin1String("light"))
        return QStringLiteral("dark");
    if (n == QLatin1String("dark"))
        return QStringLiteral("system");
    return QStringLiteral("light");
}

QString naytettavaNimi(const QString &nimi)
{
    const QString n = normalisoi(nimi);
    if (n == QLatin1String("dark"))
        return QStringLiteral("Dark");
    if (n == QLatin1String("system"))
        return QStringLiteral("System (follows Windows)");
    return QStringLiteral("Light");
}

static QPalette vaalea()
{
    QPalette p;
    const QColor ikkuna(0xef, 0xef, 0xef), teksti(0x1f, 0x23, 0x28), himmea(0xa0, 0xa4, 0xa8);
    p.setColor(QPalette::Window, ikkuna);
    p.setColor(QPalette::WindowText, teksti);
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor(0xf6, 0xf8, 0xfa));
    p.setColor(QPalette::Text, teksti);
    p.setColor(QPalette::Button, ikkuna);
    p.setColor(QPalette::ButtonText, teksti);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, QColor(0x30, 0x8c, 0xc6));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, QColor(0xff, 0xff, 0xdc));
    p.setColor(QPalette::ToolTipText, teksti);
    p.setColor(QPalette::PlaceholderText, himmea);
    p.setColor(QPalette::Link, QColor(0x09, 0x69, 0xda));
    p.setColor(QPalette::Light, Qt::white);
    p.setColor(QPalette::Midlight, QColor(0xe3, 0xe3, 0xe3));
    p.setColor(QPalette::Mid, QColor(0xb8, 0xb8, 0xb8));
    p.setColor(QPalette::Dark, QColor(0x9f, 0x9f, 0x9f));
    p.setColor(QPalette::Shadow, QColor(0x76, 0x76, 0x76));
    for (auto r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, r, himmea);
    return p;
}

static QPalette tumma()
{
    QPalette p;
    const QColor ikkuna(0x2b, 0x2d, 0x30), teksti(0xe6, 0xed, 0xf3), himmea(0x7d, 0x85, 0x90);
    p.setColor(QPalette::Window, ikkuna);
    p.setColor(QPalette::WindowText, teksti);
    p.setColor(QPalette::Base, QColor(0x1e, 0x1f, 0x22));
    p.setColor(QPalette::AlternateBase, QColor(0x26, 0x28, 0x2b));
    p.setColor(QPalette::Text, teksti);
    p.setColor(QPalette::Button, QColor(0x35, 0x37, 0x3b));
    p.setColor(QPalette::ButtonText, teksti);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Highlight, QColor(0x2f, 0x65, 0xca));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, QColor(0x3c, 0x3f, 0x44));
    p.setColor(QPalette::ToolTipText, teksti);
    p.setColor(QPalette::PlaceholderText, himmea);
    p.setColor(QPalette::Link, QColor(0x58, 0xa6, 0xff));
    p.setColor(QPalette::Light, QColor(0x4a, 0x4d, 0x52));
    p.setColor(QPalette::Midlight, QColor(0x3e, 0x41, 0x46));
    p.setColor(QPalette::Mid, QColor(0x26, 0x28, 0x2b));
    p.setColor(QPalette::Dark, QColor(0x1a, 0x1b, 0x1d));
    p.setColor(QPalette::Shadow, QColor(0x10, 0x10, 0x10));
    for (auto r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, r, himmea);
    return p;
}

void kayta(const QString &nimi)
{
    const QString n = normalisoi(nimi);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Värimalli kertoo myös Windowsille ikkunan otsikkopalkin värin.
    QGuiApplication::styleHints()->setColorScheme(n == QLatin1String("dark")    ? Qt::ColorScheme::Dark
                                                  : n == QLatin1String("light") ? Qt::ColorScheme::Light
                                                                                : Qt::ColorScheme::Unknown);
#endif
    if (n == QLatin1String("dark")) {
        QGuiApplication::setPalette(tumma());
        return;
    }
    if (n == QLatin1String("light")) {
        QGuiApplication::setPalette(vaalea());
        return;
    }
    // System: seurataan Windowsia (Qt 6.5+ kertoo värimallin); vanhemmissa vaalea.
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QGuiApplication::setPalette(QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? tumma()
                                                                                                    : vaalea());
#else
    QGuiApplication::setPalette(vaalea());
#endif
}

} // namespace teemat
