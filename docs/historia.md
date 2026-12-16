# Versiohistoria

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
