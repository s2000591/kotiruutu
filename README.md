# Kotiruutu

Oma aloitusnäkymä: omat ohjelmat yhdellä klikillä, Windowsin pikalinkit (sovellusten poisto,
kansiot, asetussivut) sekä omien GitHub-repojen buildit ja jonotiedostot.

Dokumentit ja mihin mikin kirjataan: [docs/README.md](docs/README.md).

## Käännös ja testiversio

GitHub Actions kääntää Windows-version jokaisesta mainiin tulevasta koodimuutoksesta.
Uusin versio kansioon `C:\dev\kotiruutu`: `scripts\hae-kotiruutu.ps1` (vaatii GitHub CLI:n).

Paikallisesti: Qt 6 (Widgets), CMake 3.21+.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
