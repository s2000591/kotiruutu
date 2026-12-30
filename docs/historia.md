# Versiohistoria

## v0.8.0 (30.12.2026): Quick search -moduuli (oletuksena pois)

Kehittäjä 30.12.2026: "Tee 2 4 ja 5" (4 = tiekartan kohta 4, pikahaku). Haarassa `kehitys/pikahaku-0.8`.

- **Ctrl+Shift+F** kytkee moduulin. Päällä **Ctrl+F** avaa hakukentän Home-näkymän yläreunaan.
- Kirjoittaminen suodattaa Apps-, Windows- ja Builds-osiot yhtä aikaa. Kaikkien sanojen pitää
  löytyä nimestä tai kohteen polusta ("pum mi" osuu Pum Miniin, "photos" Lipastoon).
- **Enter** avaa ensimmäisen osuman (Apps, sitten Windows, sitten Builds: ajon sivu) ja sulkee haun.
  **↓** siirtää tuloksiin suodatuksen pysyessä, **Esc** tyhjentää ja sulkee.
- Pois päältä kenttää eikä Ctrl+F:ää ole. Notes-välilehdellä Ctrl+F ei avaa hakua.
- Clauden rajaus: muistiinpanoja ei haeta vielä (tiekartan kohdassa mainittu "ja muistiinpanot").
- Ydin `src/pikahaku.h`. Testit: pikahakuOsuu, pikahakuModuuli.
- **Ei testattu:** Windowsissa ajaminen.

## v0.7.0 (30.12.2026): Downloads-moduuli (oletuksena pois)

Kehittäjä 30.12.2026: "katso mihin kotiruutu ja ullakko jäi ja jatka niitä". Tiekartan kohta 3.
Haarassa `kehitys/lataukset-0.7`, joka on tehty v0.6.0:n haaran `kehitys/buildit-0.6` päälle.

- **Ctrl+Shift+D** kytkee moduulin. Päällä Windows-osion otsikossa näkyy Lataukset-kansion tila:
  "Windows · Downloads: 14 items · 3 new today · 1 unfinished". Päivittyy itsestään, kun kansio muuttuu.
- **D** avaa Ullakon suoraan Lataukset-kansioon (Apps-listan Ullakko; kansio annetaan argumenttina).
  Jos Ullakkoa ei ole Apps-listassa, tilarivi kertoo sen.
- Pois päältä ei ole laskuria, kansion vahtia eikä D-näppäintä.
- Kansio: käyttäjän Lataukset, tai asetustiedoston `downloadsFolder`.
- Moduuli vain lukee kansion listauksen; se ei avaa, siirrä eikä poista mitään.
- Ydin `src/lataukset.*`. Testit: latauksetLaskuri, latauksetModuuli.
- **Ei testattu:** Windowsissa ajaminen, oikea Ullakon käynnistys.
- Huomio: testi `muistioPoistoJaNimenvaihto` (Notes, v0.3.0) epäonnistui kerran neljästä ajosta
  Linuxissa. Ei liity tähän versioon; syytä ei ole selvitetty.

## v0.6.0 (30.12.2026): buildit itsestään ajan tasalla

- **Viime aikoina muuttuneet repot (N):** Builds-lista näyttää oman listan jälkeen kursiivilla
  kaikki omat repot, joihin on pushattu 14 päivän aikana (`gh repo list`), uusin ensin. Uutta
  projektia ei tarvitse lisätä käsin. F2 ottaa repon omaan listaan, Del piilottaa (Ins tuo
  takaisin), N kytkee pois. Muistiorepo ei tule listaan.
- **Kesken olevien seuranta:** jonossa ja käynnissä olevat buildit tarkistetaan minuutin välein.
  Kun build valmistuu, tilarivi kertoo sen ja tehtäväpalkin kuvake vilkkuu.
- Osion otsikossa yhteenveto: "3 Builds · 2 running · 1 failed".
- gh-hakuja enintään 6 rinnakkain, ja jumittunut haku lopetetaan minuutissa.
- **Päivitä (U) ja ↑ toimivat Loimille** (workflow "Loimi Windows"). Jos repossa ei ole
  hakuskriptiä, ajetaan koneen oma `C:\dev\hae-<nimi>.bat`.

## v0.5.0 (16.12.2026): yhteinen teemaluettelo

- Yhteinen teemaluettelo (kehittäjä 16.12.2026: "yhteinen teemaluettelo ok, hyvä idea"): samat teemat Kotiruudussa, Ullakossa ja Vihkossa (src/teemat.* yhteinen tiedosto).
  Vihkosta uudet teemat 80s Neon, CGA ja Nakkikioski (Ctrl+Shift+T).

## v0.4.0 (16.12.2026): teemamoottori

- Kehittäjä 16.12.2026: "voit tehdä teemamoottorin nyt". Sama periaate kuin Pumissa: teemalla
  perussävyt (tausta, pohja, himmeä, teksti, kirkas, korostus) ja roolivärit (Onnistui, Virhe,
  Käynnissä, Päivitys, Linkki, Himmeä). Yksiväriteemoissa roolit kirkkaustasoista.
- Teemat: Light (oletus), Dark, Paper, Solarized Light, Solarized Dark, Nord, C64,
  Amber (VT220), Green phosphor; lisäksi System (Light tai Dark Windowsin mukaan).
- Ctrl+T kiertää edelleen Light → Dark → System. **Ctrl+Shift+T** avaa teemavalitsimen:
  nuolet esikatselevat heti, Enter pitää, Esc palauttaa entisen.
- Kaikki kovakoodatut tilavärit (Builds, ↑ update, tilarivin virhe) tulevat nyt rooleista.
- Testi `teematLuettavia`: jokaisessa teemassa teksti vähintään 4.5:1 ja tilavärit 3:1
  pohjaa vasten (WCAG), valitun rivin teksti erottuu korostuksesta.

## v0.3.1 (16.12.2026): muistion listahaku

- Muistion juurihakemiston haku osoitteella `repos/<repo>/contents` (ilman loppukauttaviivaa):
  kanonisempi muoto, joka toimii myös välityspalvelinten läpi. Repo `s2000591/muistio` luotu, ja
  siinä on ensimmäinen muistiinpano (Tallennusikkuna).

## v0.3.0 (16.12.2026): Päivitä ja Muistio

- **Päivitä (U):** Apps- ja Builds-osiossa. Asennetun ohjelman (C:\dev\<nimi>\…exe, myös
  Kotiruutu itse) exen aikaa verrataan repon uusimman onnistuneen buildin alkuun (Build, main,
  success, kuten hae-*.ps1:ssä). Uudempi build: ohjelman nimen perään ↑, Builds-listan
  Installed-sarakkeeseen "↑ update (U)", muuten "up to date". U hakee repon oman
  `scripts/hae-<nimi>.ps1`:n GitHubista (Lipasto: photos-repon hae-lipasto.ps1) ja ajaa sen
  näkyvässä PowerShell-ikkunassa. Tarkistus käynnistyksessä, F5:llä ja 10 min välein.
- **Notes-moduuli (Ctrl+Shift+M, oletuksena pois):** oma välilehti (Ctrl+4). Muistiinpanot
  ovat .md-tiedostoja repon `s2000591/muistio` juuressa; Claude voi lukea ja kirjoittaa samaa
  repoa. Tallennus kirjoittaessa paikalliseen välimuistiin heti ja GitHubiin 5 s päästä (Ctrl+S
  heti, F5 myös). Ristiriidassa oma versio talteen "(conflict …)"-muistiinpanoksi, mitään ei
  kadoteta. Toimii ilman verkkoa välimuistista. Ins uusi, F2 nimeä, Del poista, Enter
  kirjoittamaan, Esc listaan.
- Testit: ydin 18 ja ikkuna 8 Linuxilla (muistion synkronointi, ristiriita, poisto ja
  välimuisti vale-gh:lla); Windowsissa ydin 13 ja ikkuna 6.

## v0.2.0 (16.12.2026): teema

- **Teema Light / Dark / System** (Ctrl+T vaihtaa, tallentuu asetuksiin `"theme"`). Oletus
  **Light**: kehittäjä haluaa Kotiruudun vaaleana, vaikka Windows olisi tummassa tilassa.
  System seuraa Windowsia myös kesken käytön. Qt 6.8:lla myös ikkunan otsikkopalkki seuraa.
- Testit: ydin 11, ikkuna 7.

## v0.1.0 (16.12.2026): ensimmäinen versio

- **Apps:** omat ohjelmat kuvakeruudukkona, Enter käynnistää. Ensimmäisellä käynnistyksellä
  löydetään C:\dev\lipasto, C:\dev\vihko, C:\dev\ullakko ja uusin Renoise. Lisäys Ins:llä tai
  raahaamalla (.exe, .lnk, mikä tahansa tiedosto; kansiot menevät Windows-osioon).
- **Windows:** pikalinkit, oletuksina sovellusten poisto (ms-settings:appsfeatures ja vanha
  appwiz.cpl), Lataukset, VST3-kansio, C:\dev, Temp, äänet, käynnistysohjelmat, tallennustila,
  laitehallinta, ympäristömuuttujat. Oletukset palautettavissa kontekstivalikosta.
- **Builds-moduuli (Ctrl+B):** 11 repon viimeisin GitHub Actions -ajo `gh`:lla (tila, otsikko,
  haara, aika), F5 ja 10 min välein. Enter = ajon sivu, Q = jonotiedosto, Ctrl+Enter = repo.
  Puuttuvasta gh:sta selkeä ohje riville.
- Asetukset `%APPDATA%\Attic Workshop\Kotiruutu\kotiruutu.json`; rikkinäistä ei korvata.
- Tilavärit luettavissa vaalealla ja tummalla teemalla.
- Testit: ydin 10, ikkuna 6 (Linuxilla vale-gh:lla; Windowsissa 4).
