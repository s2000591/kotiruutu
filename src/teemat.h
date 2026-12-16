#pragma once

#include <QColor>
#include <QList>
#include <QPalette>
#include <QString>

// YHTEINEN TIEDOSTO: sama teemat.h/.cpp Kotiruudussa, Ullakossa ja Vihkossa; pidä samana (muutos kaikkiin).
// Yhteinen teemaluettelo (kehittäjä 16.12.2026): samat teemat samoilla tunnuksilla kaikissa ohjelmissa.
// Vihko käyttää omia käsin tehtyjä editoriteemojaan, kun sellainen on, ja laskee muut näistä.
// Teemamoottori (Kotiruutu v0.4.0, Ullakko v0.3.0): sama periaate kuin Pumissa. Jokaisella teemalla on perussävyt
// (tausta, pohja, himmeä, teksti, kirkas, korostus) ja roolivärit (tilat, päivitys, linkki).
// Yksiväriteemoissa (esim. meripihka) roolit lasketaan teeman omista kirkkaustasoista; tilan
// erottaa silloin myös merkki (✓ ✗ ●).
//
// "light" on oletus (kehittäjä 16.12.2026: haluaa käyttää Kotiruutua vaaleana, vaikka Windows
// olisi tummassa tilassa). "system" seuraa Windowsin vaaleaa/tummaa tilaa (Light tai Dark).
namespace teemat {

enum class Rooli {
    Onnistui,   // build läpi
    Virhe,      // build epäonnistui, haku epäonnistui, tilarivin virhe
    Kaynnissa,  // build käynnissä tai jonossa
    Paivitys,   // uudempi build saatavilla (↑)
    Linkki,
    Himmea,     // puuttuva ohjelma tai linkki
};

struct Teema {
    QString id;      // asetustiedostossa: "light", "nord", …
    QString nimi;    // näytetään: "Light", "Nord", …
    bool tumma = false;
    QColor tausta;   // ikkuna
    QColor pohja;    // listat, tekstikentät
    QColor himmea;   // poissa käytöstä, puuttuvat
    QColor teksti;
    QColor kirkas;   // korostettu teksti
    QColor korostus; // valinta
    // Roolivärit (Onnistui, Virhe, Kaynnissa, Paivitys, Linkki). Tyhjä = yksiväriteema.
    QList<QColor> roolit;
};

const QList<Teema> &kaikki();            // Light, Dark ensin; System ei ole listassa (se valitsee niistä)
QString normalisoi(const QString &id);  // tuntematon -> "light"; "system" ja kaikki teemat kelpaavat
QString seuraava(const QString &id);    // Ctrl+T: light -> dark -> system -> light (muut teemat -> light)
QString naytettavaNimi(const QString &id);
const Teema &haeTeema(const QString &id);  // "system" -> Light tai Dark Windowsin tilan mukaan
QPalette paletti(const Teema &t);
QColor rooliVari(const Teema &t, Rooli r);

void kayta(const QString &id);          // sovelluksen paletti (ja Qt 6.8+: värimalli otsikkopalkille)
const Teema &nykyinen();                // viimeksi kaytetty
QColor vari(Rooli r);                   // nykyisen teeman roolin väri

double kontrasti(const QColor &a, const QColor &b);  // WCAG-kontrastisuhde (1..21), testejä varten
QColor sekoita(const QColor &a, const QColor &b, double t);  // t = 0 -> a, 1 -> b

} // namespace teemat
