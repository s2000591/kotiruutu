#pragma once
// Downloads-moduuli (v0.7.0, tiekartan kohta 3): Lataukset-kansion tila Windows-osion otsikkoon ja
// näppäin, joka avaa Ullakon suoraan siihen kansioon. Vain lukee kansion listauksen: ei avaa,
// siirrä eikä poista mitään (siivous on Ullakon tehtävä).

#include <QDateTime>
#include <QString>

namespace lataukset {

struct Tila
{
    bool loytyy = false;   // kansio on olemassa
    int kohteita = 0;      // tiedostot ja kansiot ylimmällä tasolla (ei piilotettuja, ei desktop.ini)
    int tanaan = 0;        // muokattu tänään (uudet lataukset)
    int kesken = 0;        // keskeneräiset lataukset (.crdownload, .part, .tmp, .download)
};

QString oletuskansio();                                    // käyttäjän Lataukset
Tila laske(const QString &kansio, const QDateTime &nyt);   // nyt annetaan, jotta testi on vakaa
QString teksti(const Tila &t);                             // "Downloads: 14 items · 3 new today"

} // namespace lataukset
