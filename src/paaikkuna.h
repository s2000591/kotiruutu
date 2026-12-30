#pragma once

#include "asetukset.h"
#include "buildit.h"
#include "paivitykset.h"

#include <QHash>
#include <QMainWindow>

class QDialog;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QTabWidget;
class QTimer;
class Muistio;
class MuistioNakyma;
class SkriptinAjo;
class QTreeWidget;
class QTreeWidgetItem;
class QLineEdit;
class QFileSystemWatcher;
class QShortcut;
class QWidget;

// Kotiruudun ainoa näkymä: ohjelmat ylhäällä, Windowsin pikalinkit ja buildit alla
// (docs/suunnitelma.md, osa 3).
class Paaikkuna : public QMainWindow
{
    Q_OBJECT
public:
    enum class Osio { Ohjelmat, Linkit, Buildit };

    // polku = asetustiedosto; tyhjä = oletussijainti (testit antavat oman).
    explicit Paaikkuna(const QString &polku = {}, QWidget *parent = nullptr);

    const Sisalto &sisalto() const { return m_sisalto; }
    QListWidget *ohjelmaLista() const { return m_ohjelmat; }
    QListWidget *linkkiLista() const { return m_linkit; }
    QTreeWidget *buildiLista() const { return m_buildit; }
    BuildHaku *haku() const { return m_haku; }
    void setGh(const QString &ohjelma);          // testit: kaikki gh-haut
    void lisaaHakuja(int n) { m_kesken += n; }   // testit: valmis-signaalit annetaan itse
    QStringList loydetytRepot() const;           // itsestään listaan tulleet (ei tallenneta)
    QString buildienOtsikko() const;             // "3  Builds · 1 running"
    bool tallennusEstetty() const { return m_tallennusEsto; }

    void lisaaKohde(Osio osio, const Kohde &k);  // raahaus ja testit
    void paivitaBuildit();                       // F5
    void asetaLoydaRepot(bool paalla);           // N: viime aikoina muuttuneet repot listaan
    void seuraaKeskeneraisia();                  // ajastin: kesken olevien buildien tila uudelleen
    void asetaBuilditPaalle(bool paalla);        // Ctrl+B
    void siirra(int suunta);                     // Ctrl+↑ / Ctrl+↓ kohdistetussa osiossa
    void poista(bool kysy = true);               // Del
    void asetaTeema(const QString &nimi);        // Ctrl+T vaihtaa seuraavaan; tallentaa
    void valitseTeema();                         // Ctrl+Shift+T: teemavalitsin (esikatselu nuolilla)
    void asetaMuistioPaalle(bool paalla);        // Ctrl+Shift+M
    void asetaLatauksetPaalle(bool paalla);      // Ctrl+Shift+D (Downloads-moduuli, v0.7.0)
    void paivitaLataukset();                     // laskuri Windows-osion otsikkoon
    void avaaUllakko();                          // D: Ullakko Lataukset-kansioon
    QString linkkienOtsikko() const;             // "2  Windows · Downloads: 14 items"
    QString latauskansio() const;
    QString ullakonPolku() const;                // Apps-listan Ullakko; tyhjä, jos ei ole
    QStringList viimeisinKaynnistys() const { return m_kaynnistetty; }  // testit: ohjelma ja argumentit
    void asetaKaynnistysEsto(bool e) { m_kaynnistysEsto = e; }          // testit: ei käynnistetä oikeasti
    void asetaPikahakuPaalle(bool paalla);       // Ctrl+Shift+F (Quick search -moduuli, v0.8.0)
    void avaaHaku();                             // Ctrl+F: hakukenttä näkyviin ja kohdistus siihen
    void suljeHaku();                            // Esc: haku tyhjäksi, kaikki rivit takaisin
    void sovellaHaku();                          // piilottaa rivit, jotka eivät osu
    bool valitseHaunTulos();                     // ensimmäinen osuma valituksi ja kohdistetuksi; false = ei osumia
    void avaaHaunTulos();                        // Enter hakukentässä
    QLineEdit *hakuKentta() const { return m_haku2; }
    int osumia() const;
    void paivita();                              // U: valitun ohjelman / repon hae-skripti
    Muistio *muistio() const { return m_muistio; }
    MuistioNakyma *muistioNakyma() const { return m_muistioNakyma; }
    BuildHaku *paivitysHaku() const { return m_paivitysHaku; }
    SkriptinAjo *skriptinAjo() const { return m_skripti; }
    paivitykset::Tila paivityksenTila(const QString &repo) const;

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void closeEvent(QCloseEvent *e) override;
    void showEvent(QShowEvent *e) override;
    void changeEvent(QEvent *e) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    QWidget *rakennaOsio(const QString &otsikko, QWidget *sisus, QLabel **otsikkoLabel = nullptr);
    void rakennaToiminnot();
    void taytaOhjelmat();
    void taytaLinkit();
    void taytaBuildit();
    void naytaTila(QTreeWidgetItem *it, const BuildTila &t);
    void tallenna();
    Osio kohdistettuOsio() const;
    QList<Kohde> &kohteet(Osio o);
    QListWidget *lista(Osio o) const;

    void avaaValittu(bool kansioon = false);
    void avaaJono();
    void avaaRepo();
    void lisaa();
    void muokkaa();
    void naytaOhje();
    void naytaTeema(const QString &nimi);  // käyttää teemaa ja värittää listat, ei tallenna
    bool m_esikatselu = false;             // teemavalitsin auki: Windowsin ThemeChange ei palauta teemaa
public:
    QDialog *teemaValitsin() const { return m_teemaValitsin; }  // testejä varten
private:
    QDialog *m_teemaValitsin = nullptr;
    void ilmoita(const QString &teksti, bool virhe = false);

    QString m_polku;
    Sisalto m_sisalto;
    bool m_tallennusEsto = false;

    QListWidget *m_ohjelmat = nullptr;
    QListWidget *m_linkit = nullptr;
    QTreeWidget *m_buildit = nullptr;
    QWidget *m_builditOsio = nullptr;
    BuildHaku *m_haku = nullptr;
    QTimer *m_ajastin = nullptr;
    QHash<QString, BuildTila> m_tilat;  // repo -> viimeisin tila
    QHash<QString, QDateTime> m_uusinOnnistunut;  // repo -> uusimman onnistuneen mainin Build-ajon alku
    QString asennettuExe(const QString &repo) const;
    void haePaivitykset();
    BuildHaku *m_paivitysHaku = nullptr;
    SkriptinAjo *m_skripti = nullptr;
    Muistio *m_muistio = nullptr;
    MuistioNakyma *m_muistioNakyma = nullptr;
    QTabWidget *m_valilehdet = nullptr;
    QWidget *m_koti = nullptr;
    bool m_haettuKerran = false;
    int m_kesken = 0;  // käynnissä olevat haut (tilarivin yhteenveto, kun kaikki valmiina)

    // Builds-rivit: ensin käyttäjän oma lista, sitten itsestään löytyneet (N).
    QList<Repo> kaikkiRepot() const;
    Repo rivinRepo(const QTreeWidgetItem *it) const;
    bool onLoydetty(const QTreeWidgetItem *it) const;
    void haeTila(const QString &repo);
    void naytaLoydetyt(const QStringList &repot);
    void naytaYhteenveto();
    void poistaLoydetyista(const QString &repo);
    QList<Repo> m_loydetyt;
    RepoLuettelo *m_luettelo = nullptr;
    QTimer *m_seuranta = nullptr;
    QStringList m_valmistuneet;  // seuratut buildit, jotka valmistuivat tällä kierroksella
    QLabel *m_builditOtsikko = nullptr;
    QLabel *m_linkitOtsikko = nullptr;
    QLineEdit *m_haku2 = nullptr;           // pikahaun kenttä (piilossa, kun haku ei ole auki)
    QShortcut *m_hakuNappain = nullptr;     // Ctrl+F on olemassa vain, kun moduuli on päällä
    QFileSystemWatcher *m_latausVahti = nullptr;
    QShortcut *m_ullakkoNappain = nullptr;  // on olemassa vain, kun Downloads-moduuli on päällä
    QStringList m_kaynnistetty;
    bool m_kaynnistysEsto = false;
};
