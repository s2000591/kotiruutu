#pragma once

#include "asetukset.h"

namespace kaynnistys {

enum class Laji { Ohjelma, Kansio, Asetussivu, Ohjauspaneeli, Konsoli, Pikakuvake, Osoite, Tuntematon };

// Päättelee kohteen lajin (näytetään listassa ja ratkaisee kuvakkeen).
Laji laji(const QString &kohde);
QString lajinNimi(Laji l);

// Onko kohde olemassa? Osoitteet ja Windowsin komennot (ms-settings:, appwiz.cpl …)
// lasketaan aina olemassa oleviksi.
bool loytyy(const QString &kohde);

// Käynnistää kohteen. Windowsissa ShellExecute, joka hoitaa ohjelmat, kansiot, .lnk-, .cpl- ja
// .msc-tiedostot sekä ms-settings:-osoitteet (ja kysyy ylläpitäjän oikeudet, jos ne tarvitaan).
bool kaynnista(const Kohde &k, QString *virhe = nullptr);

} // namespace kaynnistys
