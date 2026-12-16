#pragma once

#include <QString>

// Teema: "light" (oletus), "dark" tai "system" (seuraa Windowsin vaaleaa/tummaa tilaa).
// Kehittäjä 16.12.2026: haluaa käyttää Kotiruutua vaaleana, vaikka Windows olisi tummassa tilassa.
namespace teemat {

QString normalisoi(const QString &nimi);  // tuntematon -> "light"
QString seuraava(const QString &nimi);    // Ctrl+T: light -> dark -> system -> light
QString naytettavaNimi(const QString &nimi);
void kayta(const QString &nimi);          // asettaa sovelluksen paletin (ja Qt 6.8+: värimallin)

} // namespace teemat
