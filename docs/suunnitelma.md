# Kotiruutu: suunnitelma

## 1. Mikä Kotiruutu on

Kehittäjän oma aloitusnäkymä Windowsiin. Yksi ikkuna, josta pääsee kaikkeen tavalliseen:
omat ohjelmat (Lipasto, Vihko, Ullakko, Renoise …), Windowsin usein tarvitut paikat
(sovellusten poisto, kansiot, asetussivut) ja omien GitHub-repojen tila (buildit ja jonot).

Kehittäjä 16.12.2026: Kotiruutu voi tehdä "vähän kaikkea, mitä kotiruudun voi kuvitella
tekevän", esim. muistiinpanot ja keltaiset laput (tiekartta). Siksi modulaarisuussääntö on
tärkeä alusta asti.

## 2. Periaatteet ja pakolliset säännöt

1. **Modulaarisuus (PAKOLLINEN).** Uudet ominaisuudet moduuleina, oletuksena pois päältä ja
   näkymättömissä. Ensimmäisessä versiossa ydin on Apps ja Windows; Builds on moduuli, joka on
   poikkeuksellisesti oletuksena päällä (kuului ensimmäiseen versioon), Ctrl+B kytkee sen pois.
2. **Näppäimistö (PAKOLLINEN).** Kaikki käyttö toimii ilman hiirtä. Poikkeus: raahaaminen
   ikkunaan on lisätapa, ei ainoa (Ins tekee saman).
3. **Ei tuhoja.** Del poistaa vain kotiruudulta, ei koskaan ohjelmaa, pikakuvaketta tai kansiota.
   Rikkinäistä asetustiedostoa ei korvata: näytetään varoitus ja oletukset, eikä mitään
   tallenneta ennen kuin tiedosto on korjattu.
4. **Ei tunnuksia.** GitHub-haut tehdään `gh`-komennolla (GitHub CLI), joka käyttää omaa
   kirjautumistaan. Kotiruutu ei tallenna tokeneita.
5. **Teema valittavissa, oletus vaalea** (Ctrl+T: Light / Dark / System; v0.2.0).
   **Luettava kummallakin teemalla.** Ei kovakoodattuja tummia tekstivärejä; tilavärit omat
   sävynsä vaalealle ja tummalle (Ullakossa havaittu ongelma 16.12.2026).
6. Käyttöliittymä englanniksi, dokumentit ja kommentit suomeksi.

## 3. Ikkuna

```
┌ 1 Apps ───────────────────────────────────────────────┐
│ [Lipasto] [Vihko] [Ullakko] [Renoise] …  (kuvakeruudukko) │
├ 2 Windows ─────────┬ 3 Builds ────────────────────────────┤
│ Apps & features   │ ✓ pum      Passed  v0.48.0  main 3 h  PALAUTE.md │
│ Programs and Feat.│ ✗ juniper  Failed  …                  PALAUTE.md │
│ Downloads …       │ ⟳ ullakko  Running …                  tiekartta.md│
└───────────────────┴───────────────────────────────────────┘
 tilarivi: viestit ja virheet
```

- **Apps:** omat ohjelmat kuvakkeina. Enter käynnistää (työkansio = ohjelman kansio).
  Ensimmäisellä käynnistyksellä löydetään C:\dev\lipasto, C:\dev\vihko, C:\dev\ullakko
  (hae-*.ps1-skriptien kansiot) ja uusin Renoise. Puuttuva ohjelma näkyy himmeänä.
- **Windows:** pikalinkit. Oletuksina sovellusten poisto (Asetukset ja vanha Ohjelmat ja
  toiminnot), Lataukset, VST3-kansio, C:\dev, Temp, äänet, käynnistysohjelmat, tallennustila,
  laitehallinta ja ympäristömuuttujat. Oletukset saa takaisin kontekstivalikosta.
- **Builds:** jokaisen repon viimeisin GitHub Actions -ajo (`gh run list -L 1`), haku
  käynnistyksessä, F5:llä ja 10 minuutin välein. Enter avaa ajon sivun, Q jonotiedoston
  GitHubissa, Ctrl+Enter repon.
- **Käynnistys:** Windowsissa ShellExecute, joka hoitaa .exe-, .lnk-, .cpl- ja .msc-tiedostot,
  kansiot ja ms-settings:-osoitteet. %YMPÄRISTÖMUUTTUJAT% laajennetaan.

## 4. Asetustiedosto

`%APPDATA%\Attic Workshop\Kotiruutu\kotiruutu.json`, ihmisluettava ja käsin muokattava.
Ikkunan koko ja paikka Windowsin rekisterissä (QSettings).

```json
{
  "version": 1,
  "apps":  [{ "name": "Vihko", "target": "C:\\dev\\vihko\\Vihko.exe" }],
  "links": [{ "name": "Environment variables", "target": "rundll32.exe",
              "arguments": "sysdm.cpl,EditEnvironmentVariables" }],
  "repos": [{ "repo": "s2000591/pum", "queue": "docs/PALAUTE.md" }],
  "modules": { "builds": true }
}
```

Tallennus aina heti muutoksen jälkeen, QSaveFilellä (ei puolikkaita tiedostoja).

## 5. Microsoft Storen sovellukset

Store-sovelluksilla (esim. Lipaston Store-versio) ei ole tavallista .exe-polkua. Ensimmäisessä
versiossa tapa on: Resurssienhallinnan osoiteriville `shell:AppsFolder`, sovellukselle
pikakuvake työpöydälle ja sen raahaus Kotiruutuun. Parempi tapa on tiekartassa.
