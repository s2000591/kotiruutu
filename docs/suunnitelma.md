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
   **Teemamoottori (v0.4.0):** src/teemat.* (perussävyt + roolivärit, kuten Pumissa). Uusia värejä
   ei kovakoodata: käytetään `teemat::vari(Rooli)`. Uusi teema lisätään taulukkoon, ja testi
   tarkistaa sen luettavuuden. Teemavalitsin (Ctrl+Shift+T) ei ole erillinen moduuli: se on
   olemassa olevan teema-asetuksen laajennus, aukeaa vain näppäimellä eikä lisää kotiruudulle
   valikoita tai nappeja.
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
  GitHubissa, Ctrl+Enter repon. Oman listan jälkeen tulevat itsestään 14 päivän aikana muuttuneet
  repot (v0.6.0, N). Kesken olevat buildit tarkistetaan minuutin välein.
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
  "hiddenRepos": [],
  "modules": { "builds": true, "recentRepos": true }
}
```

Tallennus aina heti muutoksen jälkeen, QSaveFilellä (ei puolikkaita tiedostoja).

## 5. Päivitä (v0.3.0)

Ohjelman repo päätellään kansiosta `C:\dev\<nimi>\` (hae-*.ps1-skriptien oletuskansiot):
repo `s2000591/<nimi>`, skripti `scripts/hae-<nimi>.ps1`; poikkeus Lipasto → `s2000591/photos`.
Vertailu: exe syntyy oman buildinsa aikana, joten jos uusimman onnistuneen buildin alku on exen
aikaleimaa myöhempi, tarjolla on uudempi. Skripti haetaan aina tuoreena GitHubista
(%APPDATA%\…\Kotiruutu\scripts) ja ajetaan näkyvässä PowerShell-ikkunassa, koska skriptit
kertovat etenemisensä ja kysyvät käynnistyksestä. Jos repossa ei ole skriptiä (Loimi), ajetaan
koneen oma `C:\dev\hae-<nimi>.bat` (v0.6.0).

## 6. Muistio (Notes-moduuli, v0.3.0)

- Muistiinpanot ovat `.md`- (ja `.txt`-) tiedostoja repon **`s2000591/muistio`** (yksityinen)
  juuressa. Repo asetuksissa: `"notesRepo"`.
- **Claude** kirjoittaa ja lukee samaa repoa, kun kehittäjä pyytää ("lisää Kotiruudun
  muistioon …"): yksi aihe per tiedosto, selkeä tiedostonimi (näkyy listassa ilman päätettä),
  markdown. Kotiruutu hakee muutokset käynnistyksessä, F5:llä ja ennen jokaista lähetystä.
- Välimuisti `%APPDATA%\Attic Workshop\Kotiruutu\muistio\<repo>`; tilatiedosto kertoo, mihin
  etäversioon (sha) kukin pohjautuu ja mikä odottaa lähetystä.
- **Ei kadoteta mitään:** jos sama muistiinpano muuttui molemmissa päissä, etäversio jää
  alkuperäiseen nimeen ja oma tallennetaan uudeksi "<nimi> (conflict pvm klo).md". Poisto
  poistaa GitHubista, mutta versio jää repon historiaan.

## 7. Microsoft Storen sovellukset

Store-sovelluksilla (esim. Lipaston Store-versio) ei ole tavallista .exe-polkua. Ensimmäisessä
versiossa tapa on: Resurssienhallinnan osoiteriville `shell:AppsFolder`, sovellukselle
pikakuvake työpöydälle ja sen raahaus Kotiruutuun. Parempi tapa on tiekartassa.
