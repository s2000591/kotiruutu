# Kotiruutu: ohjeet koodia tai suunnitelmaa muuttavalle

Lue ennen muutoksia [docs/suunnitelma.md](docs/suunnitelma.md), erityisesti:

- **Kotiruutu on kehittäjän oma aloitusnäkymä:** omat ohjelmat, Windowsin pikalinkit, buildit ja
  jonot yhdessä ikkunassa. Se voi kasvaa "kaikeksi mitä kotiruudun voi kuvitella tekevän", mutta
  vain moduuleina.
- **PAKOLLINEN SÄÄNTÖ: modulaarisuus, ei valikkojen täyttämistä.** Jokainen uusi ominaisuus
  menee moduuliin, joka on oletuksena pois päältä eikä näy mitenkään, kun se on pois.
  (Poikkeus: ensimmäisen version Builds-moduuli on oletuksena päällä, koska se kuului
  ensimmäiseen versioon. Ctrl+B kytkee sen pois.)
- **PAKOLLINEN SÄÄNTÖ: toimii hyvin pelkällä näppäimistöllä.** Poikkeukset kirjataan
  suunnitelmaan perusteluineen.
- **Pikanäppäimet tarkistetaan ennen tekemisen alkamista:** [docs/pikanappaimet.md](docs/pikanappaimet.md).
  Samat näppäimet kuin Lipastossa ja Ullakossa, kun toiminto on sama.
- **Ei tee tuhoja:** poistaminen poistaa vain kotiruudulta, ei koskaan itse ohjelmaa tai
  tiedostoa. Rikkinäistä asetustiedostoa ei korvata huomaamatta.
- **Ei tallenna tunnuksia:** GitHub-tiedot haetaan `gh`-komennolla, joka käyttää omaa
  kirjautumistaan.
- **Värit teemamoottorista** (src/teemat.*): ei kovakoodattuja värejä, vaan paletti tai
  `teemat::vari(Rooli)`. Testi `teematLuettavia` tarkistaa jokaisen teeman kontrastit.
  src/teemat.* on yhteinen tiedosto Ullakon ja Vihkon kanssa (pidä samana kaikissa).
- **Muistio (Notes-moduuli):** kun kehittäjä pyytää lisäämään jotain "Kotiruudun muistioon",
  kirjoita .md-tiedosto repon `s2000591/muistio` juureen (yksi aihe per tiedosto, selkeä nimi,
  suomeksi), commitoi ja pushaa (Clauden istunnossa GitHubin API-kirjoitus ei ole sallittu, git push on).
  Lue samasta reposta, kun hän viittaa muistioonsa. Ks. docs/suunnitelma.md osa 6.
- **Käyttöliittymä englanniksi**, dokumentit ja kommentit suomeksi.
- **Työtapa:** kehittäjän ideoita ei toteuteta heti, vaan ne kirjataan
  ([docs/tiekartta.md](docs/tiekartta.md)), ja toteutetaan vasta luvalla. Bugit saa korjata
  heti. Valmis versio kirjataan [docs/historia.md](docs/historia.md):hen.
