// YHTEINEN TIEDOSTO Kotiruudun, Ullakon ja Vihkon kesken (ks. teemat.h).
#include "teemat.h"

#include <QGuiApplication>
#include <QStyleHints>
#include <QtMath>

namespace teemat {

static QColor C(unsigned v) { return QColor::fromRgb(v); }

// Roolivärien järjestys: Onnistui, Virhe, Kaynnissa, Paivitys, Linkki.
// Testi (testit.cpp, teematLuettavia) tarkistaa, että teksti ja roolivärit erottuvat pohjasta.
static QList<Teema> rakenna()
{
    return {
        {QStringLiteral("light"), QStringLiteral("Light"), false,
         C(0xefefef), C(0xffffff), C(0xa0a4a8), C(0x1f2328), C(0x000000), C(0x308cc6),
         {C(0x1a7f37), C(0xcf222e), C(0x9a6700), C(0x9a6700), C(0x0969da)}},
        {QStringLiteral("dark"), QStringLiteral("Dark"), true,
         C(0x2b2d30), C(0x1e1f22), C(0x7d8590), C(0xe6edf3), C(0xffffff), C(0x2f65ca),
         {C(0x3fb950), C(0xf85149), C(0xd29922), C(0xd29922), C(0x58a6ff)}},
        // Paperi: lämmin seepia, vaalea
        {QStringLiteral("paper"), QStringLiteral("Paper"), false,
         C(0xece3d0), C(0xfbf6ea), C(0xa89f8c), C(0x3b3226), C(0x1a140c), C(0x8a5a2b),
         {C(0x4a721c), C(0xa8301c), C(0x7f5400), C(0x7f5400), C(0x2f5f8a)}},
        // Solarized: sävyt Ethan Schoonoverin paletista, vaaleassa korostusvärit hieman tummennettu
        {QStringLiteral("solarized-light"), QStringLiteral("Solarized Light"), false,
         C(0xeee8d5), C(0xfdf6e3), C(0x93a1a1), C(0x4a5f66), C(0x073642), C(0x268bd2),
         {C(0x5f6d00), C(0xc42a28), C(0x8a6800), C(0xb0420f), C(0x1f72ad)}},
        {QStringLiteral("solarized-dark"), QStringLiteral("Solarized Dark"), true,
         C(0x073642), C(0x002b36), C(0x586e75), C(0x93a1a1), C(0xfdf6e3), C(0x268bd2),
         {C(0x859900), C(0xe0524f), C(0xb58900), C(0xcb4b16), C(0x4aa3e0)}},
        // Nord: viileä siniharmaa, pastellit
        {QStringLiteral("nord"), QStringLiteral("Nord"), true,
         C(0x3b4252), C(0x2e3440), C(0x6b7891), C(0xd8dee9), C(0xeceff4), C(0x5e81ac),
         {C(0xa3be8c), C(0xd57780), C(0xebcb8b), C(0xd08770), C(0x88c0d0)}},
        // C64: violetti pohja (kuten Pumin C64-teemassa)
        {QStringLiteral("c64"), QStringLiteral("C64"), true,
         C(0x352a80), C(0x2a2170), C(0x6a5fc4), C(0xb4acf5), C(0xe2deff), C(0x5b4fb8),
         {C(0x9ad284), C(0xf08070), C(0xd0dc80), C(0xd0dc80), C(0x8cc8d8)}},
        // Vihkosta (v0.2.0): perussävyt Vihkon editoriteemoista (ikkuna = Vihkon paneeli).
        {QStringLiteral("neon"), QStringLiteral("80s Neon"), true,
         C(0x0f0720), C(0x140a24), C(0x6a5a8a), C(0xe6dcff), C(0xffffff), C(0x4a1f6e),
         {C(0x2de2e6), C(0xff2a6d), C(0xf9c80e), C(0xff8bd1), C(0x2de2e6)}},
        {QStringLiteral("cga"), QStringLiteral("CGA"), true,
         C(0x0000aa), C(0x000000), C(0x8a8a8a), C(0xffffff), C(0xffffff), C(0xaa00aa),
         {C(0x55ff55), C(0xff5555), C(0xffff55), C(0xff55ff), C(0x55ffff)}},
        {QStringLiteral("nakkikioski"), QStringLiteral("Nakkikioski"), true,
         C(0x0b0e15), C(0x10131c), C(0x5a6470), C(0xdfe4e8), C(0xfff6d0), C(0x7a6000),
         {C(0x7cc35b), C(0xe8321f), C(0xe3b505), C(0xff8a3d), C(0xffd23f)}},
        // Yksiväriteemat (Pumista): roolit kirkkaustasoina
        {QStringLiteral("amber"), QStringLiteral("Amber (VT220)"), true,
         C(0x140f08), C(0x0b0906), C(0x7a5620), C(0xe0a040), C(0xffcf7a), C(0x6e4d1c), {}},
        {QStringLiteral("green"), QStringLiteral("Green phosphor"), true,
         C(0x0a120c), C(0x050a06), C(0x2d7a4a), C(0x4fd36a), C(0xb4ffc0), C(0x22603a), {}},
    };
}

const QList<Teema> &kaikki()
{
    static const QList<Teema> t = rakenna();
    return t;
}

static const Teema *etsi(const QString &id)
{
    for (const Teema &t : kaikki())
        if (t.id == id)
            return &t;
    return nullptr;
}

QString normalisoi(const QString &id)
{
    const QString n = id.trimmed().toLower();
    if (n == QLatin1String("system") || etsi(n))
        return n;
    return QStringLiteral("light");
}

QString seuraava(const QString &id)
{
    const QString n = normalisoi(id);
    if (n == QLatin1String("light"))
        return QStringLiteral("dark");
    if (n == QLatin1String("dark"))
        return QStringLiteral("system");
    return QStringLiteral("light");
}

QString naytettavaNimi(const QString &id)
{
    const QString n = normalisoi(id);
    if (n == QLatin1String("system"))
        return QStringLiteral("System (follows Windows)");
    return etsi(n)->nimi;
}

static bool windowsTumma()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
#else
    return false;
#endif
}

const Teema &haeTeema(const QString &id)
{
    const QString n = normalisoi(id);
    if (n == QLatin1String("system"))
        return *etsi(windowsTumma() ? QStringLiteral("dark") : QStringLiteral("light"));
    return *etsi(n);
}

QColor sekoita(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * t), float(a.greenF() + (b.greenF() - a.greenF()) * t),
                            float(a.blueF() + (b.blueF() - a.blueF()) * t));
}

static double luminanssi(const QColor &c)
{
    auto k = [](double v) { return v <= 0.03928 ? v / 12.92 : qPow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * k(c.redF()) + 0.7152 * k(c.greenF()) + 0.0722 * k(c.blueF());
}

double kontrasti(const QColor &a, const QColor &b)
{
    const double la = luminanssi(a), lb = luminanssi(b);
    return (qMax(la, lb) + 0.05) / (qMin(la, lb) + 0.05);
}

QColor rooliVari(const Teema &t, Rooli r)
{
    if (r == Rooli::Himmea)
        return t.himmea;
    const int i = int(r);
    if (i < t.roolit.size())
        return t.roolit.at(i);
    // Yksiväriteema: kirkkaustasot (kuten Pumissa); merkki ✓ ✗ ● erottaa tilat.
    switch (r) {
    case Rooli::Virhe:
    case Rooli::Paivitys:
    case Rooli::Linkki:
        return t.kirkas;
    case Rooli::Kaynnissa:
        return sekoita(t.teksti, t.himmea, 0.25);
    default:
        return t.teksti;
    }
}

QPalette paletti(const Teema &t)
{
    QPalette p;
    // Valitun rivin teksti: se perusväreistä, joka erottuu korostusväristä parhaiten.
    QColor valittuTeksti = t.kirkas;
    for (const QColor &c : {QColor(Qt::white), QColor(Qt::black), t.pohja})
        if (kontrasti(c, t.korostus) > kontrasti(valittuTeksti, t.korostus))
            valittuTeksti = c;

    p.setColor(QPalette::Window, t.tausta);
    p.setColor(QPalette::WindowText, t.teksti);
    p.setColor(QPalette::Base, t.pohja);
    p.setColor(QPalette::AlternateBase, sekoita(t.pohja, t.tausta, 0.5));
    p.setColor(QPalette::Text, t.teksti);
    p.setColor(QPalette::Button, t.tumma ? sekoita(t.tausta, t.teksti, 0.06) : t.tausta);
    p.setColor(QPalette::ButtonText, t.teksti);
    p.setColor(QPalette::BrightText, t.kirkas);
    p.setColor(QPalette::Highlight, t.korostus);
    p.setColor(QPalette::HighlightedText, valittuTeksti);
    p.setColor(QPalette::ToolTipBase, t.id == QLatin1String("light") ? QColor(0xff, 0xff, 0xdc) : t.pohja);
    p.setColor(QPalette::ToolTipText, t.teksti);
    p.setColor(QPalette::PlaceholderText, t.himmea);
    p.setColor(QPalette::Link, rooliVari(t, Rooli::Linkki));
    p.setColor(QPalette::LinkVisited, rooliVari(t, Rooli::Linkki));
    // Fusionin kehykset ja varjot taustasta.
    p.setColor(QPalette::Light, t.tumma ? t.tausta.lighter(170) : sekoita(t.tausta, Qt::white, 0.8));
    p.setColor(QPalette::Midlight, t.tumma ? t.tausta.lighter(140) : sekoita(t.tausta, Qt::white, 0.3));
    p.setColor(QPalette::Mid, t.tausta.darker(t.tumma ? 115 : 130));
    p.setColor(QPalette::Dark, t.tausta.darker(t.tumma ? 165 : 150));
    p.setColor(QPalette::Shadow, t.tausta.darker(t.tumma ? 270 : 200));
    for (auto r : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, r, t.himmea);
    return p;
}

static QString kaytossa = QStringLiteral("light");

void kayta(const QString &id)
{
    const QString n = normalisoi(id);
    kaytossa = n;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Värimalli kertoo myös Windowsille ikkunan otsikkopalkin värin. System: Windows päättää.
    if (n == QLatin1String("system"))
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Unknown);
    else
        QGuiApplication::styleHints()->setColorScheme(etsi(n)->tumma ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
#endif
    QGuiApplication::setPalette(paletti(haeTeema(n)));
}

const Teema &nykyinen() { return haeTeema(kaytossa); }

QColor vari(Rooli r) { return rooliVari(nykyinen(), r); }

} // namespace teemat
