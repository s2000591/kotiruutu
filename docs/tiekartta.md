# Tiekartta

## Valmis

- **v0.1.0 (16.12.2026):** Apps, Windows, Builds-moduuli (ks. [historia.md](historia.md)).
- **v0.2.0 (16.12.2026):** teema Light / Dark / System, oletus Light.
- **v0.3.0 (16.12.2026):** Päivitä (U) ja Notes-moduuli (yhteinen muistio Clauden kanssa).
- **v0.4.0 (16.12.2026):** teemamoottori (roolivärit, 9 valmista teemaa, valitsin Ctrl+Shift+T).
- **v0.6.0 (30.12.2026):** viime aikoina muuttuneet repot itsestään (N), kesken olevien buildien seuranta, Loimen päivitys.

## Muutosjono (ideat, toteutetaan vasta luvalla)

1. **Teemamoottori, jatko** (ideat v0.4.0:n jälkeen): (a) oma teema asetustiedostosta
   (perussävyt ja roolivärit heksakoodeina, kuten Pumin idea 10), (b) ~~sama teemataulukko
   Ullakkoon ja Vihkoon~~ tehty: Ullakko v0.3.0, yhteinen luettelo Vihkon kanssa Kotiruutu v0.5.0.
2. **Muistio, jatko:** (a) linkit omiin muistiinpanotiedostoihin koneella (avautuvat Vihkossa),
   (b) keltaiset laput suoraan kotiruudulle (Home-näkymään, samoista muistio-tiedostoista?),
   (c) markdownin näyttö (otsikot, listat) tai avaus Vihkossa, (d) haku muistiinpanoista.
3. ~~Lataukset-laskuri~~ tehty v0.7.0 (Downloads-moduuli, haarassa `kehitys/lataukset-0.7`). Alkuperäinen idea: **Lataukset-laskuri:** Windows-osiossa Lataukset-kansion tiedostomäärä; näppäin avaa Ullakon
   suoraan Latauksiin.
4. ~~Pikahaku~~ tehty v0.8.0 (Quick search -moduuli, haarassa `kehitys/pikahaku-0.8`); muistiinpanojen haku jäi tekemättä. Alkuperäinen idea: **Pikahaku:** kirjoittaminen suodattaa ohjelmat, linkit, repot (ja muistiinpanot), Enter avaa.
5. **Viimeisimmät projektit:** Renoisen viimeksi avatut kappaleet, Vihkon viimeiset tiedostot.
6. **Päivän tila -rivi** ylhäällä: esim. "2 builds failed · 12 files in Downloads · 3 open in Pum".
7. **Jonojen sisältö Builds-moduuliin:** avoimien kohtien määrä jonotiedostosta (vaatii repojen
   kirjauskäytännön tuntemisen tai yhteisen merkintätavan) ja pikanäppäin koko jonoon.
8. **Päivitä, jatko:** pluginit (asennettu VST3 vs. uusin build, hae-vst.ps1); ohjelmakohtainen
   repo / skripti asetuksiin (nyt päätellään C:\dev-kansiosta); Lipaston editori-build
   (hae-lipasto.ps1 -Editori).
9. **Microsoft Storen sovellukset suoraan listaan** (shell:AppsFolder-luettelo valittavaksi).
10. Pieni pikanäppäinpaneeli näkyviin pysyvästi (sama ajatus kuin Ullakossa).
11. **Tiedostohaku Everythingillä** (kehittäjä 17.12.2026: "hyvä idea kotiruutuun"; moduuli,
    oletuksena pois): välitön nimihaku koko koneelta voidtoolsin Everythingin kautta
    (komentorivityökalu es.exe tai Everything SDK), ilman omaa indeksointia. Sopii kohdan 4
    pikahakuun omaksi osiokseen ("Files"): Enter avaa tiedoston, toinen näppäin avaa sen kansion.
    Vaatii, että Everything on asennettu ja käynnissä; muuten moduuli kertoo sen eikä tee mitään.
    Sama haku voisi myöhemmin auttaa Ullakkoa löytämään saman tiedoston kopiot muualta.
