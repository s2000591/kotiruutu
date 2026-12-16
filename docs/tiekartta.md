# Tiekartta

## Valmis

- **v0.1.0 (16.12.2026):** Apps, Windows, Builds-moduuli (ks. [historia.md](historia.md)).
- **v0.2.0 (16.12.2026):** teema Light / Dark / System, oletus Light.

## Muutosjono (ideat, toteutetaan vasta luvalla)

1. **Muistiinpanot-moduuli (kehittäjä 16.12.2026: "ei tartte tulla ekaan versioon").**
   (a) Linkit omiin muistiinpanotiedostoihin (txt, md, Vihkon tiedostot): avautuvat Vihkossa tai
   oletusohjelmassa; ehkä tiedoston alun esikatselu.
   (b) Itse ohjelmaan kirjoitettavat muistiinpanot **keltaisina lappuina** (tai vastaavina):
   kirjoitus suoraan kotiruutuun, tallennus asetuskansioon tekstinä, ei pilveä.
   Moduuli, oletuksena pois.
   (c) **Yhteinen muistio Clauden kanssa** (kehittäjä 16.12.2026 klo 20.37–20.40): välilehti, johon
   Claude voi kirjoittaa pyynnöstä ("lisää nämä muistiin kotiruutuun", esim. tallennusikkunan
   näppäinkomennot) ja jonka sisällön Claude voi myös lukea ("sama toisinpäin"). Ehdotus:
   muistiot markdown-tiedostoina GitHub-repossa (oma yksityinen repo, esim. s2000591/muistio,
   jotta ei sotkeudu koodiin eikä käynnistä buildeja); Kotiruutu lukee ja kirjoittaa ne `gh`:lla
   (sama kirjautuminen kuin Buildsissa), Claude lisää repon istuntoon ja lukee / kirjoittaa
   suoraan. Paikallinen välimuisti, jotta toimii ilman verkkoa. Keltaiset laput (b) voisivat
   olla samoja tiedostoja.
2. **Jonojen sisältö Builds-moduuliin:** avoimien kohtien määrä jonotiedostosta (Pumin
   PALAUTE.md: "ei tehdä vielä" / "Tehty vX", Ullakon tiekartta.md jne.). Vaatii jokaisen repon
   kirjauskäytännön tuntemisen; ensin yhteinen merkintätapa tai repo-kohtainen sääntö.
3. **Päivitä-nappi:** ohjelman rivillä "hae uusin build" eli hae-*.ps1 kyseiselle ohjelmalle
   (Lipasto, Vihko, Ullakko, pluginit hae-vst.ps1:llä). Näyttää, onko asennettu versio vanhempi
   kuin uusin onnistunut build.
4. **Microsoft Storen sovellukset suoraan listaan** (shell:AppsFolder-luettelo valittavaksi,
   ilman työpöydän pikakuvaketta).
5. **Pluginien versiot** (asennettu VST3-versio vs. uusin julkaisu); karsittiin ensimmäisestä
   versiosta 16.12.2026.
6. Teemat (sama teemamoottori kuin Pumissa?) ja pieni pikanäppäinpaneeli näkyviin pysyvästi
   (Ullakkoon pyydetty 16.12.2026, sama ajatus sopisi tänne).
