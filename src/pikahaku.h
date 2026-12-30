#pragma once
// Quick search -moduuli (v0.8.0, tiekartan kohta 4): hakusanojen vertailu. Kaikkien välilyönnein
// erotettujen sanojen pitää löytyä tekstistä, kirjainkoosta välittämättä ("pum mi" osuu "Pum Mini").

#include <QString>

namespace pikahaku {

inline bool osuu(const QString &teksti, const QString &haku)
{
    const auto sanat = haku.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString &s : sanat)
        if (!teksti.contains(s, Qt::CaseInsensitive))
            return false;
    return true;
}

} // namespace pikahaku
