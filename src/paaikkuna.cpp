#include "paaikkuna.h"
#include "lataukset.h"
#include "pikahaku.h"
#include <QLineEdit>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <QStatusBar>
#include <QFileSystemWatcher>
#include <QProcess>
#include <QShortcut>
#include <QFileInfo>
#include <QDir>

#include "kaynnistys.h"
#include "muistio.h"
#include "muistionakyma.h"
#include "muokkaus.h"
#include "teemat.h"
#include "versio.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QSettings>
#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTime>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace {

// Builds-listan sarakkeet
enum Sarake { SMerkki, SRepo, STila, SOtsikko, SHaara, SAika, SJono, SAsennettu, SMaara };

constexpr int RooliIndeksi = Qt::UserRole + 1;
constexpr int PaivitysVali = 10 * 60 * 1000;  // buildit 10 min välein, kun ikkuna on auki
constexpr int SeurantaVali = 60 * 1000;       // kesken olevat buildit minuutin välein
constexpr int LoytoPaivat = 14;               // näin tuoreet repot tulevat listaan itsestään

QIcon kuvake(const Kohde &k)
{
    static QFileIconProvider tarjoaja;
    const QString polku = asetukset::laajennaYmparisto(k.kohde);
    switch (kaynnistys::laji(k.kohde)) {
    case kaynnistys::Laji::Asetussivu:
    case kaynnistys::Laji::Ohjauspaneeli:
    case kaynnistys::Laji::Konsoli:
        return QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
    case kaynnistys::Laji::Osoite:
        return QApplication::style()->standardIcon(QStyle::SP_DriveNetIcon);
    default:
        break;
    }
    // Pelkkä nimi (rundll32.exe): Windowsin oma työkalu.
    if (!k.kohde.contains(QLatin1Char('\\')) && !k.kohde.contains(QLatin1Char('/')) && !k.kohde.contains(QLatin1Char('%')))
        return QApplication::style()->standardIcon(QStyle::SP_ComputerIcon);
    const QFileInfo fi(polku);
    if (fi.exists())
        return tarjoaja.icon(fi);
    return QApplication::style()->standardIcon(kaynnistys::laji(k.kohde) == kaynnistys::Laji::Kansio
                                                   ? QStyle::SP_DirIcon
                                                   : QStyle::SP_FileIcon);
}

QString vihje(const Kohde &k)
{
    QString t = QStringLiteral("%1: %2").arg(kaynnistys::lajinNimi(kaynnistys::laji(k.kohde)), k.kohde);
    if (!k.argumentit.isEmpty())
        t += QStringLiteral(" ") + k.argumentit;
    if (!kaynnistys::loytyy(k.kohde))
        t += QStringLiteral("\nNot found on this computer");
    return t;
}

QString lyhytNimi(const QString &repo)
{
    return repo.section(QLatin1Char('/'), 1);
}

} // namespace

Paaikkuna::Paaikkuna(const QString &polku, QWidget *parent)
    : QMainWindow(parent), m_polku(polku.isEmpty() ? asetukset::oletusPolku() : polku)
{
    setWindowTitle(QStringLiteral("Kotiruutu"));
    setAcceptDrops(true);

    bool ok = true;
    QString virhe;
    const bool oliOlemassa = QFileInfo::exists(m_polku);
    m_sisalto = asetukset::lue(m_polku, &ok, &virhe);
    if (!ok) {
        // Rikkinäistä tiedostoa ei korvata: käyttäjä voi korjata sen käsin.
        m_tallennusEsto = true;
        QTimer::singleShot(0, this, [this, virhe] {
            QMessageBox::warning(this, QStringLiteral("Kotiruutu"),
                                 QStringLiteral("Could not read %1:\n%2\n\nDefaults are shown and nothing will be "
                                                "saved until the file is fixed.")
                                     .arg(QDir::toNativeSeparators(m_polku), virhe));
        });
    } else if (!oliOlemassa) {
        tallenna();  // ensimmäinen käynnistys: oletukset näkyviin tiedostoon muokattaviksi
    }

    teemat::kayta(m_sisalto.teema);  // ennen näkymiä, jotta värit ovat oikein alusta asti

    m_ohjelmat = new QListWidget;
    m_ohjelmat->setViewMode(QListView::IconMode);
    m_ohjelmat->setIconSize(QSize(40, 40));
    m_ohjelmat->setGridSize(QSize(112, 84));
    m_ohjelmat->setResizeMode(QListView::Adjust);
    m_ohjelmat->setMovement(QListView::Static);
    m_ohjelmat->setWordWrap(true);
    m_ohjelmat->setUniformItemSizes(true);
    m_ohjelmat->setMinimumHeight(110);

    m_linkit = new QListWidget;
    m_linkit->setIconSize(QSize(20, 20));
    m_linkit->setUniformItemSizes(true);

    m_buildit = new QTreeWidget;
    m_buildit->setColumnCount(SMaara);
    m_buildit->setHeaderLabels({QString(), QStringLiteral("Repository"), QStringLiteral("Status"),
                                QStringLiteral("Last run"), QStringLiteral("Branch"), QStringLiteral("When"),
                                QStringLiteral("Queue"), QStringLiteral("Installed")});
    m_buildit->setRootIsDecorated(false);
    m_buildit->setUniformRowHeights(true);
    m_buildit->setAllColumnsShowFocus(true);
    m_buildit->header()->setStretchLastSection(false);
    m_buildit->header()->setSectionResizeMode(SOtsikko, QHeaderView::Stretch);
    for (int s : {SMerkki, SRepo, STila, SHaara, SAika, SJono, SAsennettu})
        m_buildit->header()->setSectionResizeMode(s, QHeaderView::ResizeToContents);

    for (QAbstractItemView *v : {static_cast<QAbstractItemView *>(m_ohjelmat),
                                 static_cast<QAbstractItemView *>(m_linkit),
                                 static_cast<QAbstractItemView *>(m_buildit)}) {
        v->setContextMenuPolicy(Qt::ActionsContextMenu);
        v->setSelectionMode(QAbstractItemView::SingleSelection);
    }
    connect(m_ohjelmat, &QListWidget::itemActivated, this, [this] { avaaValittu(); });
    connect(m_linkit, &QListWidget::itemActivated, this, [this] { avaaValittu(); });
    connect(m_buildit, &QTreeWidget::itemActivated, this, [this] { avaaValittu(); });

    auto *alarivi = new QSplitter(Qt::Horizontal);
    alarivi->addWidget(rakennaOsio(QStringLiteral("&2  Windows"), m_linkit, &m_linkitOtsikko));
    m_builditOsio = rakennaOsio(QStringLiteral("&3  Builds"), m_buildit, &m_builditOtsikko);
    alarivi->addWidget(m_builditOsio);
    alarivi->setStretchFactor(0, 1);
    alarivi->setStretchFactor(1, 3);

    auto *pystyssa = new QSplitter(Qt::Vertical);
    pystyssa->addWidget(rakennaOsio(QStringLiteral("&1  Apps"), m_ohjelmat));
    pystyssa->addWidget(alarivi);
    pystyssa->setStretchFactor(0, 1);
    pystyssa->setStretchFactor(1, 2);
    // Pikahaun kenttä (Quick search -moduuli): piilossa, kunnes Ctrl+F avaa sen.
    m_haku2 = new QLineEdit;
    m_haku2->setPlaceholderText(QStringLiteral("Search apps, links and repositories · Enter opens the first · ↓ to results · Esc clears"));
    m_haku2->setClearButtonEnabled(true);
    m_haku2->hide();
    m_haku2->installEventFilter(this);
    connect(m_haku2, &QLineEdit::textChanged, this, [this] { sovellaHaku(); });
    connect(m_haku2, &QLineEdit::returnPressed, this, [this] { avaaHaunTulos(); });
    auto *koti = new QWidget;
    auto *kotiAsettelu = new QVBoxLayout(koti);
    kotiAsettelu->setContentsMargins(0, 0, 0, 0);
    kotiAsettelu->setSpacing(0);
    kotiAsettelu->addWidget(m_haku2);
    kotiAsettelu->addWidget(pystyssa, 1);
    m_koti = koti;

    // Notes-moduuli: muistio GitHub-repossa (docs/suunnitelma.md, osa 6).
    m_muistio = new Muistio(this);
    m_muistio->setRepo(m_sisalto.muistioRepo);
    m_muistioNakyma = new MuistioNakyma(m_muistio);
    connect(m_muistioNakyma, &MuistioNakyma::ilmoitus, this, [this](const QString &t, bool v) { ilmoita(t, v); });

    m_valilehdet = new QTabWidget;
    m_valilehdet->setDocumentMode(true);
    m_valilehdet->setTabBarAutoHide(true);  // pelkkä Home: ei välilehtipalkkia
    m_valilehdet->addTab(m_koti, QStringLiteral("Home"));
    setCentralWidget(m_valilehdet);

    m_paivitysHaku = new BuildHaku(this);
    m_paivitysHaku->setSuodatin({QStringLiteral("-b"), QStringLiteral("main"), QStringLiteral("-s"), QStringLiteral("success")});
    connect(m_paivitysHaku, &BuildHaku::valmis, this, [this](const QString &repo, const BuildTila &t) {
        if (t.tila == BuildTila::Tila::Onnistui)
            m_uusinOnnistunut.insert(repo, t.aika);
        taytaOhjelmat();
        for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
            QTreeWidgetItem *it = m_buildit->topLevelItem(i);
            naytaTila(it, m_tilat.value(rivinRepo(it).nimi));
        }
    });
    m_skripti = new SkriptinAjo(this);
    connect(m_skripti, &SkriptinAjo::valmis, this, [this](const QString &, bool ok, const QString &viesti) {
        ilmoita(viesti, !ok);
    });

    m_haku = new BuildHaku(this);
    connect(m_haku, &BuildHaku::valmis, this, [this](const QString &repo, const BuildTila &t) {
        // Verkkokatko ei pyyhi pois tietoa kesken olevasta buildista: seuranta jatkuu.
        const BuildTila vanha = m_tilat.value(repo);
        if (buildit::kesken(vanha.tila) && !buildit::kesken(t.tila) && t.tila != BuildTila::Tila::Virhe)
            m_valmistuneet.append(QStringLiteral("%1 %2").arg(lyhytNimi(repo), buildit::tilanNimi(t.tila).toLower()));
        if (!(buildit::kesken(vanha.tila) && t.tila == BuildTila::Tila::Virhe))
            m_tilat.insert(repo, t);
        if (--m_kesken == 0)
            naytaYhteenveto();
        for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
            QTreeWidgetItem *it = m_buildit->topLevelItem(i);
            if (rivinRepo(it).nimi == repo)
                naytaTila(it, m_tilat.value(repo));
        }
    });
    m_luettelo = new RepoLuettelo(this);
    connect(m_luettelo, &RepoLuettelo::valmis, this, [this](bool ok, const QStringList &repot) {
        if (ok)  // virheessä edelliset löydöt jäävät; repojen omat haut kertovat syyn
            naytaLoydetyt(repot);
    });
    m_seuranta = new QTimer(this);
    m_seuranta->setSingleShot(true);
    m_seuranta->setInterval(SeurantaVali);
    connect(m_seuranta, &QTimer::timeout, this, &Paaikkuna::seuraaKeskeneraisia);
    m_ajastin = new QTimer(this);
    m_ajastin->setInterval(PaivitysVali);
    connect(m_ajastin, &QTimer::timeout, this, [this] {
        if (isActiveWindow() || !isMinimized())
            paivitaBuildit();
    });

    rakennaToiminnot();
    taytaOhjelmat();
    taytaLinkit();
    taytaBuildit();
    asetaBuilditPaalle(m_sisalto.builditPaalla);
    asetaLatauksetPaalle(m_sisalto.latauksetPaalla);
    asetaPikahakuPaalle(m_sisalto.pikahakuPaalla);
    if (m_sisalto.muistioPaalla) {
        m_sisalto.muistioPaalla = false;
        asetaMuistioPaalle(true);
    }

    statusBar()->showMessage(QStringLiteral("F1 shortcuts · drag programs, shortcuts or folders here to add them"));

    QSettings s;
    if (!restoreGeometry(s.value(QStringLiteral("geometry")).toByteArray()))
        resize(980, 640);
    m_ohjelmat->setFocus();
}

QWidget *Paaikkuna::rakennaOsio(const QString &otsikko, QWidget *sisus, QLabel **otsikkoLabel)
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(6, 6, 6, 6);
    l->setSpacing(4);
    auto *o = new QLabel(otsikko);
    QFont f = o->font();
    f.setBold(true);
    o->setFont(f);
    o->setBuddy(sisus);  // Alt+1/2/3 kohdistaa osioon
    l->addWidget(o);
    l->addWidget(sisus, 1);
    if (otsikkoLabel)
        *otsikkoLabel = o;
    return w;
}

void Paaikkuna::rakennaToiminnot()
{
    auto teko = [this](const QString &nimi, const QKeySequence &nappain, auto funktio,
                       QList<QWidget *> kohteet, Qt::ShortcutContext konteksti = Qt::WidgetShortcut) {
        for (QWidget *k : kohteet) {
            auto *a = new QAction(nimi, k);
            a->setShortcut(nappain);
            a->setShortcutContext(konteksti);
            connect(a, &QAction::triggered, this, funktio);
            k->addAction(a);
        }
    };
    const QList<QWidget *> listat = {m_ohjelmat, m_linkit};
    const QList<QWidget *> kaikki = {m_ohjelmat, m_linkit, m_buildit};

    teko(QStringLiteral("Open"), QKeySequence(Qt::Key_Return), [this] { avaaValittu(); }, listat);
    teko(QStringLiteral("Show in Explorer"), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Return),
         [this] { avaaValittu(true); }, listat);
    teko(QStringLiteral("Open run page"), QKeySequence(Qt::Key_Return), [this] { avaaValittu(); }, {m_buildit});
    teko(QStringLiteral("Open queue file"), QKeySequence(Qt::Key_Q), [this] { avaaJono(); }, {m_buildit});
    teko(QStringLiteral("Open repository"), QKeySequence(Qt::CTRL | Qt::Key_Return), [this] { avaaRepo(); },
         {m_buildit});
    teko(QStringLiteral("Update (run install script)"), QKeySequence(Qt::Key_U), [this] { paivita(); },
         {m_ohjelmat, m_buildit});
    teko(QStringLiteral("Show recently changed repositories (on / off)"), QKeySequence(Qt::Key_N),
         [this] { asetaLoydaRepot(!m_sisalto.loydaRepot); }, {m_buildit});
    teko(QStringLiteral("Add…"), QKeySequence(Qt::Key_Insert), [this] { lisaa(); }, kaikki);
    teko(QStringLiteral("Edit…"), QKeySequence(Qt::Key_F2), [this] { muokkaa(); }, kaikki);
    teko(QStringLiteral("Move up"), QKeySequence(Qt::CTRL | Qt::Key_Up), [this] { siirra(-1); }, kaikki);
    teko(QStringLiteral("Move down"), QKeySequence(Qt::CTRL | Qt::Key_Down), [this] { siirra(+1); }, kaikki);
    teko(QStringLiteral("Remove"), QKeySequence(Qt::Key_Delete), [this] { poista(); }, kaikki);
    // Ohjelmaruudukossa nuolet vasen/oikea siirtävät valintaa; Ctrl+← / → järjestävät.
    teko(QStringLiteral("Move left"), QKeySequence(Qt::CTRL | Qt::Key_Left), [this] { siirra(-1); }, {m_ohjelmat});
    teko(QStringLiteral("Move right"), QKeySequence(Qt::CTRL | Qt::Key_Right), [this] { siirra(+1); },
         {m_ohjelmat});

    auto koko = [this](const QKeySequence &n, auto f) {
        auto *s = new QShortcut(n, this);
        connect(s, &QShortcut::activated, this, f);
    };
    koko(QKeySequence(Qt::CTRL | Qt::Key_1), [this] { m_valilehdet->setCurrentWidget(m_koti); m_ohjelmat->setFocus(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_2), [this] { m_valilehdet->setCurrentWidget(m_koti); m_linkit->setFocus(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_3), [this] {
        m_valilehdet->setCurrentWidget(m_koti);
        if (m_sisalto.builditPaalla)
            m_buildit->setFocus();
    });
    koko(QKeySequence(Qt::CTRL | Qt::Key_4), [this] {
        if (!m_sisalto.muistioPaalla)
            return;
        m_valilehdet->setCurrentWidget(m_muistioNakyma);
        m_muistioNakyma->kohdista();
    });
    koko(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_M), [this] { asetaMuistioPaalle(!m_sisalto.muistioPaalla); });
    koko(QKeySequence(Qt::Key_F5), [this] {
        paivitaBuildit();
        if (m_sisalto.muistioPaalla)
            m_muistio->synkronoi();
    });
    koko(QKeySequence(Qt::CTRL | Qt::Key_B), [this] { asetaBuilditPaalle(!m_sisalto.builditPaalla); });
    koko(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_D), [this] { asetaLatauksetPaalle(!m_sisalto.latauksetPaalla); });
    koko(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_F), [this] { asetaPikahakuPaalle(!m_sisalto.pikahakuPaalla); });
    koko(QKeySequence(Qt::Key_F1), [this] { naytaOhje(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_T), [this] { asetaTeema(teemat::seuraava(m_sisalto.teema)); });
    koko(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_T), [this] { valitseTeema(); });

    // Linkkilistan kontekstivalikkoon oletusten palautus.
    auto *palauta = new QAction(QStringLiteral("Restore default Windows links"), m_linkit);
    connect(palauta, &QAction::triggered, this, [this] {
        int lisatty = 0;
        for (const Kohde &k : asetukset::oletusLinkit())
            if (!m_sisalto.linkit.contains(k)) {
                m_sisalto.linkit.append(k);
                ++lisatty;
            }
        taytaLinkit();
        tallenna();
        ilmoita(QStringLiteral("%1 default link(s) restored").arg(lisatty));
    });
    m_linkit->addAction(palauta);
    auto *paivitys = new QAction(QStringLiteral("Refresh (F5)"), m_buildit);
    connect(paivitys, &QAction::triggered, this, [this] { paivitaBuildit(); });
    m_buildit->addAction(paivitys);
}

void Paaikkuna::taytaOhjelmat()
{
    const int valittu = m_ohjelmat->currentRow();
    m_ohjelmat->clear();
    for (int i = 0; i < m_sisalto.ohjelmat.size(); ++i) {
        const Kohde &k = m_sisalto.ohjelmat.at(i);
        const paivitykset::Lahde lahde = paivitykset::ohjelmanLahde(k.kohde);
        const bool uudempi = lahde.kelpaa() && paivityksenTila(lahde.repo) == paivitykset::Tila::Uudempi;
        auto *it = new QListWidgetItem(kuvake(k), uudempi ? k.nimi + QStringLiteral(" ↑") : k.nimi, m_ohjelmat);
        it->setToolTip(uudempi ? vihje(k) + QStringLiteral("\nNewer build available (%1): U to update")
                                             .arg(buildit::ika(m_uusinOnnistunut.value(lahde.repo), QDateTime::currentDateTimeUtc()))
                               : vihje(k));
        it->setData(RooliIndeksi, i);
        if (!kaynnistys::loytyy(k.kohde))
            it->setForeground(teemat::vari(teemat::Rooli::Himmea));
    }
    if (m_ohjelmat->count())
        m_ohjelmat->setCurrentRow(qBound(0, valittu, m_ohjelmat->count() - 1));
    sovellaHaku();
}

void Paaikkuna::taytaLinkit()
{
    const int valittu = m_linkit->currentRow();
    m_linkit->clear();
    for (int i = 0; i < m_sisalto.linkit.size(); ++i) {
        const Kohde &k = m_sisalto.linkit.at(i);
        auto *it = new QListWidgetItem(kuvake(k), k.nimi, m_linkit);
        it->setToolTip(vihje(k));
        it->setData(RooliIndeksi, i);
        if (!kaynnistys::loytyy(k.kohde))
            it->setForeground(teemat::vari(teemat::Rooli::Himmea));
    }
    if (m_linkit->count())
        m_linkit->setCurrentRow(qBound(0, valittu, m_linkit->count() - 1));
    sovellaHaku();
}

void Paaikkuna::taytaBuildit()
{
    const int valittu = m_buildit->currentItem() ? m_buildit->indexOfTopLevelItem(m_buildit->currentItem()) : 0;
    const QString valittuRepo = m_buildit->currentItem() ? m_buildit->currentItem()->toolTip(SRepo).section(QLatin1Char('\n'), 0, 0)
                                                         : QString();
    m_buildit->clear();
    const QList<Repo> repot = kaikkiRepot();
    int kohta = -1;
    for (int i = 0; i < repot.size(); ++i) {
        const Repo &r = repot.at(i);
        if (r.nimi == valittuRepo)
            kohta = i;  // valinta seuraa repoa, vaikka rivit siirtyvät
        auto *it = new QTreeWidgetItem(m_buildit);
        it->setText(SRepo, lyhytNimi(r.nimi));
        it->setToolTip(SRepo, r.nimi);
        it->setData(SRepo, RooliIndeksi, i);
        if (i >= m_sisalto.repot.size()) {
            QFont f = it->font(SRepo);
            f.setItalic(true);
            it->setFont(SRepo, f);
            it->setToolTip(SRepo, r.nimi + QStringLiteral("\nChanged in the last %1 days (N on / off, F2 keep, Del hide)").arg(LoytoPaivat));
        }
        it->setText(SJono, r.jono.isEmpty() ? QString() : QFileInfo(r.jono).fileName());
        it->setToolTip(SJono, r.jono.isEmpty() ? QStringLiteral("No queue file (F2 to set)")
                                               : QStringLiteral("%1 (Q to open)").arg(r.jono));
        naytaTila(it, m_tilat.value(r.nimi));
    }
    if (m_buildit->topLevelItemCount())
        m_buildit->setCurrentItem(m_buildit->topLevelItem(qBound(0, kohta >= 0 ? kohta : valittu, m_buildit->topLevelItemCount() - 1)));
    sovellaHaku();
}

void Paaikkuna::naytaTila(QTreeWidgetItem *it, const BuildTila &t)
{
    it->setText(SMerkki, buildit::tilanMerkki(t.tila));
    it->setText(STila, buildit::tilanNimi(t.tila));
    // Värit luettaviksi sekä vaalealla että tummalla teemalla (Windowsin tumma tila).
    // Värit tulevat teemamoottorista (roolivärit), joten ne ovat luettavia joka teemalla.
    QColor vari = palette().color(QPalette::Text);
    if (t.tila == BuildTila::Tila::Onnistui)
        vari = teemat::vari(teemat::Rooli::Onnistui);
    else if (t.tila == BuildTila::Tila::Epaonnistui || t.tila == BuildTila::Tila::Virhe)
        vari = teemat::vari(teemat::Rooli::Virhe);
    else if (t.tila == BuildTila::Tila::Kaynnissa || t.tila == BuildTila::Tila::Jonossa)
        vari = teemat::vari(teemat::Rooli::Kaynnissa);
    it->setForeground(SMerkki, vari);
    it->setForeground(STila, vari);
    it->setText(SOtsikko, t.tila == BuildTila::Tila::Virhe ? t.virhe : t.otsikko);
    it->setToolTip(SOtsikko, t.tila == BuildTila::Tila::Virhe
                                 ? t.virhe
                                 : QStringLiteral("%1\n%2").arg(t.tyonkulku, t.otsikko).trimmed());
    it->setText(SHaara, t.haara);
    it->setText(SAika, buildit::ika(t.aika, QDateTime::currentDateTimeUtc()));
    it->setToolTip(SAika, t.aika.isValid() ? t.aika.toLocalTime().toString(QStringLiteral("d.M.yyyy HH:mm")) : QString());

    const QString repo = rivinRepo(it).nimi;
    switch (paivityksenTila(repo)) {
    case paivitykset::Tila::Uudempi:
        it->setText(SAsennettu, QStringLiteral("↑ update (U)"));
        it->setForeground(SAsennettu, teemat::vari(teemat::Rooli::Paivitys));
        break;
    case paivitykset::Tila::AjanTasalla:
        it->setText(SAsennettu, QStringLiteral("up to date"));
        it->setForeground(SAsennettu, palette().color(QPalette::Text));
        break;
    default:
        it->setText(SAsennettu, QString());
    }
    it->setToolTip(SAsennettu, asennettuExe(repo).isEmpty() ? QStringLiteral("Not installed in C:\\dev")
                                                           : QDir::toNativeSeparators(asennettuExe(repo)));
}

QString Paaikkuna::asennettuExe(const QString &repo) const
{
    if (repo.isEmpty())
        return {};
    for (const Kohde &k : m_sisalto.ohjelmat)
        if (paivitykset::ohjelmanLahde(k.kohde).repo.compare(repo, Qt::CaseInsensitive) == 0
            && QFileInfo::exists(asetukset::laajennaYmparisto(k.kohde)))
            return asetukset::laajennaYmparisto(k.kohde);
    // Kotiruutu itse, kun se ajetaan hae-kotiruutu.ps1:n kansiosta.
    const QString itse = QCoreApplication::applicationFilePath();
    if (paivitykset::ohjelmanLahde(itse).repo.compare(repo, Qt::CaseInsensitive) == 0)
        return itse;
    return {};
}

paivitykset::Tila Paaikkuna::paivityksenTila(const QString &repo) const
{
    const QString exe = asennettuExe(repo);
    if (exe.isEmpty())
        return paivitykset::Tila::EiAsennettu;
    return paivitykset::vertaa(QFileInfo(exe).lastModified().toUTC(), m_uusinOnnistunut.value(repo));
}

void Paaikkuna::haePaivitykset()
{
    QList<paivitykset::Lahde> lahteet;
    const auto lisaa = [&](const paivitykset::Lahde &l) {
        if (!l.kelpaa() || asennettuExe(l.repo).isEmpty())
            return;
        for (const auto &x : lahteet)
            if (x.repo.compare(l.repo, Qt::CaseInsensitive) == 0)
                return;
        lahteet.append(l);
    };
    for (const Kohde &k : m_sisalto.ohjelmat)
        lisaa(paivitykset::ohjelmanLahde(k.kohde));
    for (const Repo &r : kaikkiRepot())
        lisaa(paivitykset::reponLahde(r.nimi));
    for (const auto &l : lahteet)
        m_paivitysHaku->hae(l.repo, {QStringLiteral("-w"), l.tyonkulku});
}

void Paaikkuna::paivita()
{
    paivitykset::Lahde lahde;
    if (kohdistettuOsio() == Osio::Buildit) {
        if (QTreeWidgetItem *it = m_buildit->currentItem())
            lahde = paivitykset::reponLahde(rivinRepo(it).nimi);
    } else if (QListWidgetItem *it = m_ohjelmat->currentItem()) {
        lahde = paivitykset::ohjelmanLahde(m_sisalto.ohjelmat.at(it->data(RooliIndeksi).toInt()).kohde);
        if (!lahde.kelpaa()) {
            ilmoita(QStringLiteral("U works for programs installed in C:\\dev\\<name> by a hae-*.ps1 script"), true);
            return;
        }
    }
    if (!lahde.kelpaa())
        return;
    ilmoita(QStringLiteral("Getting %1 from %2…").arg(lahde.skripti, lahde.repo));
    m_skripti->aja(lahde);
}

void Paaikkuna::asetaMuistioPaalle(bool paalla)
{
    const bool muuttui = m_sisalto.muistioPaalla != paalla;
    m_sisalto.muistioPaalla = paalla;
    const int i = m_valilehdet->indexOf(m_muistioNakyma);
    if (paalla && i < 0) {
        m_valilehdet->addTab(m_muistioNakyma, QStringLiteral("Notes"));
        m_muistio->lataaValimuisti();
        m_muistio->synkronoi();
    } else if (!paalla && i >= 0) {
        m_valilehdet->removeTab(i);
        m_muistio->synkronoi();  // lähettää vielä odottavat muutokset
    }
    if (muuttui) {
        tallenna();
        ilmoita(paalla ? QStringLiteral("Notes module on (Ctrl+4 opens, Ctrl+Shift+M turns off)")
                       : QStringLiteral("Notes module off (Ctrl+Shift+M)"));
    }
}

void Paaikkuna::paivitaBuildit()
{
    m_haettuKerran = true;
    if (!m_sisalto.builditPaalla) {
        haePaivitykset();  // Apps-osion ↑-merkit toimivat ilman Builds-moduuliakin
        return;
    }
    if (m_kesken > 0)
        return;  // edellinen kierros on vielä kesken (jokainen haku päättyy viimeistään aikarajaan)
    for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
        QTreeWidgetItem *it = m_buildit->topLevelItem(i);
        it->setText(SMerkki, buildit::tilanMerkki(BuildTila::Tila::Haetaan));
    }
    const QList<Repo> repot = kaikkiRepot();
    for (const Repo &r : repot)
        haeTila(r.nimi);
    if (m_sisalto.loydaRepot)
        m_luettelo->hae(paivitykset::omistaja(), QDateTime::currentDateTimeUtc().addDays(-LoytoPaivat));
    haePaivitykset();
    ilmoita(QStringLiteral("Checking %1 repositories…").arg(repot.size()));
}

void Paaikkuna::setGh(const QString &ohjelma)
{
    m_haku->setGh(ohjelma);
    m_paivitysHaku->setGh(ohjelma);
    m_luettelo->setGh(ohjelma);
}

QStringList Paaikkuna::loydetytRepot() const
{
    QStringList l;
    for (const Repo &r : m_loydetyt)
        l.append(r.nimi);
    return l;
}

QString Paaikkuna::buildienOtsikko() const
{
    return m_builditOtsikko->text().remove(QLatin1Char('&'));
}

QList<Repo> Paaikkuna::kaikkiRepot() const
{
    return m_sisalto.repot + m_loydetyt;
}

Repo Paaikkuna::rivinRepo(const QTreeWidgetItem *it) const
{
    return it ? kaikkiRepot().value(it->data(SRepo, RooliIndeksi).toInt()) : Repo{};
}

bool Paaikkuna::onLoydetty(const QTreeWidgetItem *it) const
{
    return it && it->data(SRepo, RooliIndeksi).toInt() >= m_sisalto.repot.size();
}

void Paaikkuna::haeTila(const QString &repo)
{
    ++m_kesken;
    m_haku->hae(repo);
}

void Paaikkuna::naytaLoydetyt(const QStringList &repot)
{
    if (!m_sisalto.loydaRepot || !m_sisalto.builditPaalla)
        return;
    const QStringList vanhat = loydetytRepot();
    QStringList ohita = m_sisalto.piilotetut;
    ohita.append(m_sisalto.muistioRepo);  // muistiinpanot, ei koodia
    for (const Repo &r : m_sisalto.repot)
        ohita.append(r.nimi);
    m_loydetyt.clear();
    for (const QString &nimi : repot)
        if (!ohita.contains(nimi, Qt::CaseInsensitive))
            m_loydetyt.append({nimi, {}});
    if (loydetytRepot() == vanhat)
        return;
    taytaBuildit();
    for (const Repo &r : m_loydetyt)
        if (!vanhat.contains(r.nimi))
            haeTila(r.nimi);
}

void Paaikkuna::poistaLoydetyista(const QString &repo)
{
    m_loydetyt.removeIf([&](const Repo &r) { return r.nimi.compare(repo, Qt::CaseInsensitive) == 0; });
    m_sisalto.piilotetut.removeIf([&](const QString &p) { return p.compare(repo, Qt::CaseInsensitive) == 0; });
}

void Paaikkuna::asetaLoydaRepot(bool paalla)
{
    m_sisalto.loydaRepot = paalla;
    tallenna();
    if (!paalla) {
        m_loydetyt.clear();
        taytaBuildit();
        ilmoita(QStringLiteral("Recently changed repositories hidden (N)"));
        return;
    }
    m_luettelo->hae(paivitykset::omistaja(), QDateTime::currentDateTimeUtc().addDays(-LoytoPaivat));
    ilmoita(QStringLiteral("Showing repositories changed in the last %1 days (N)").arg(LoytoPaivat));
}

void Paaikkuna::seuraaKeskeneraisia()
{
    if (!m_sisalto.builditPaalla || m_kesken > 0)
        return;  // käynnissä oleva kierros käynnistää seurannan uudelleen lopuksi
    for (const Repo &r : kaikkiRepot())
        if (buildit::kesken(m_tilat.value(r.nimi).tila))
            haeTila(r.nimi);
}

void Paaikkuna::naytaYhteenveto()
{
    int vikoja = 0, kesken = 0;
    for (const Repo &r : kaikkiRepot()) {
        const BuildTila::Tila t = m_tilat.value(r.nimi).tila;
        vikoja += t == BuildTila::Tila::Epaonnistui;
        kesken += buildit::kesken(t);
    }
    QString otsikko = QStringLiteral("&3  Builds");
    if (kesken)
        otsikko += QStringLiteral(" · %1 running").arg(kesken);
    if (vikoja)
        otsikko += QStringLiteral(" · %1 failed").arg(vikoja);
    m_builditOtsikko->setText(otsikko);

    if (!m_valmistuneet.isEmpty()) {
        ilmoita(QStringLiteral("Finished: %1").arg(m_valmistuneet.join(QStringLiteral(", "))), vikoja > 0);
        QApplication::alert(this);  // tehtäväpalkki vilkkuu, jos ikkuna ei ole edessä
        m_valmistuneet.clear();
        haePaivitykset();           // uusi build voi olla päivitys asennettuun (↑)
    } else {
        const QString klo = QTime::currentTime().toString(QStringLiteral("HH:mm"));
        ilmoita(vikoja ? QStringLiteral("Builds checked %1 · %2 failed").arg(klo).arg(vikoja)
                       : QStringLiteral("Builds checked %1").arg(klo),
                vikoja > 0);
    }
    if (kesken)
        m_seuranta->start();
    else
        m_seuranta->stop();
}

void Paaikkuna::asetaBuilditPaalle(bool paalla)
{
    const bool muuttui = m_sisalto.builditPaalla != paalla;
    m_sisalto.builditPaalla = paalla;
    m_builditOsio->setVisible(paalla);
    if (paalla)
        m_ajastin->start();
    else
        m_ajastin->stop();
    if (!paalla)
        m_seuranta->stop();
    if (muuttui) {
        tallenna();
        ilmoita(paalla ? QStringLiteral("Builds module on (Ctrl+B)") : QStringLiteral("Builds module off (Ctrl+B)"));
        if (paalla && isVisible())
            paivitaBuildit();
    }
}

// --- Quick search -moduuli (v0.8.0) ----------------------------------------------------------------

void Paaikkuna::asetaPikahakuPaalle(bool paalla)
{
    const bool muuttui = m_sisalto.pikahakuPaalla != paalla;
    m_sisalto.pikahakuPaalla = paalla;
    delete m_hakuNappain;   // pois päältä Ctrl+F:ää ei ole
    m_hakuNappain = nullptr;
    if (paalla) {
        m_hakuNappain = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), m_koti);
        m_hakuNappain->setContext(Qt::WidgetWithChildrenShortcut);   // Notes-välilehdellä Ctrl+F jää sille
        connect(m_hakuNappain, &QShortcut::activated, this, [this] { avaaHaku(); });
    } else {
        suljeHaku();
    }
    if (muuttui) {
        tallenna();
        ilmoita(paalla ? QStringLiteral("Quick search module on: Ctrl+F searches (Ctrl+Shift+F turns off)")
                       : QStringLiteral("Quick search module off (Ctrl+Shift+F)"));
    }
}

void Paaikkuna::avaaHaku()
{
    if (!m_sisalto.pikahakuPaalla)
        return;
    m_valilehdet->setCurrentWidget(m_koti);
    m_haku2->show();
    m_haku2->setFocus();
    m_haku2->selectAll();
}

void Paaikkuna::suljeHaku()
{
    const bool kohdistus = m_haku2->hasFocus();
    m_haku2->clear();   // textChanged palauttaa rivit
    m_haku2->hide();
    sovellaHaku();
    if (kohdistus)
        m_ohjelmat->setFocus();
}

void Paaikkuna::sovellaHaku()
{
    if (!m_haku2)
        return;
    const QString h = m_haku2->isHidden() ? QString() : m_haku2->text().trimmed();
    for (Osio o : {Osio::Ohjelmat, Osio::Linkit}) {
        QListWidget *l = lista(o);
        for (int i = 0; i < l->count(); ++i) {
            const Kohde &k = kohteet(o).at(l->item(i)->data(RooliIndeksi).toInt());
            l->item(i)->setHidden(!pikahaku::osuu(k.nimi + QLatin1Char(' ') + k.kohde, h));
        }
    }
    for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
        QTreeWidgetItem *it = m_buildit->topLevelItem(i);
        it->setHidden(!pikahaku::osuu(rivinRepo(it).nimi, h));
    }
    if (!h.isEmpty())
        statusBar()->showMessage(osumia() == 0 ? QStringLiteral("No matches for \"%1\"").arg(h)
                                               : QStringLiteral("%1 match(es) · Enter opens the first · ↓ to results").arg(osumia()));
    else if (m_haku2->isVisible())
        statusBar()->clearMessage();
}

int Paaikkuna::osumia() const
{
    int n = 0;
    for (QListWidget *l : {m_ohjelmat, m_linkit})
        for (int i = 0; i < l->count(); ++i)
            n += !l->item(i)->isHidden();
    if (m_sisalto.builditPaalla)
        for (int i = 0; i < m_buildit->topLevelItemCount(); ++i)
            n += !m_buildit->topLevelItem(i)->isHidden();
    return n;
}

bool Paaikkuna::valitseHaunTulos()
{
    for (QListWidget *l : {m_ohjelmat, m_linkit})
        for (int i = 0; i < l->count(); ++i)
            if (!l->item(i)->isHidden()) {
                l->setCurrentRow(i);
                l->setFocus();
                return true;
            }
    if (m_sisalto.builditPaalla)
        for (int i = 0; i < m_buildit->topLevelItemCount(); ++i)
            if (!m_buildit->topLevelItem(i)->isHidden()) {
                m_buildit->setCurrentItem(m_buildit->topLevelItem(i));
                m_buildit->setFocus();
                return true;
            }
    return false;
}

void Paaikkuna::avaaHaunTulos()
{
    if (m_haku2->text().trimmed().isEmpty() || !valitseHaunTulos())
        return;
    if (!m_kaynnistysEsto)
        avaaValittu();   // ohjelma tai linkki käynnistyy; Builds-rivillä ajon sivu, kuten Enter listassa
    // Haku pois, mutta valinta jää avattuun kohteeseen.
    m_haku2->clear();
    m_haku2->hide();
    sovellaHaku();
}

bool Paaikkuna::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_haku2 && e->type() == QEvent::KeyPress) {
        const auto *k = static_cast<QKeyEvent *>(e);
        if (k->key() == Qt::Key_Escape) {
            suljeHaku();
            return true;
        }
        if (k->key() == Qt::Key_Down) {
            valitseHaunTulos();   // tuloksiin; suodatus jää voimaan, Ctrl+F palaa kenttään
            return true;
        }
    }
    return QMainWindow::eventFilter(o, e);
}

// --- Downloads-moduuli (v0.7.0) --------------------------------------------------------------------

QString Paaikkuna::latauskansio() const
{
    return m_sisalto.latauskansio.isEmpty() ? lataukset::oletuskansio() : m_sisalto.latauskansio;
}

QString Paaikkuna::linkkienOtsikko() const
{
    return m_linkitOtsikko->text();
}

QString Paaikkuna::ullakonPolku() const
{
    for (const Kohde &k : m_sisalto.ohjelmat)
        if (k.nimi.compare(QLatin1String("Ullakko"), Qt::CaseInsensitive) == 0
            || QFileInfo(k.kohde).completeBaseName().compare(QLatin1String("Ullakko"), Qt::CaseInsensitive) == 0)
            return k.kohde;
    return {};
}

void Paaikkuna::asetaLatauksetPaalle(bool paalla)
{
    const bool muuttui = m_sisalto.latauksetPaalla != paalla;
    m_sisalto.latauksetPaalla = paalla;
    // Pois päältä mitään ei ole: ei vahtia, ei näppäintä, otsikko kuten ennen.
    delete m_latausVahti;
    m_latausVahti = nullptr;
    delete m_ullakkoNappain;
    m_ullakkoNappain = nullptr;
    if (paalla) {
        m_latausVahti = new QFileSystemWatcher(this);
        if (QFileInfo(latauskansio()).isDir())
            m_latausVahti->addPath(latauskansio());
        connect(m_latausVahti, &QFileSystemWatcher::directoryChanged, this, [this] { paivitaLataukset(); });
        m_ullakkoNappain = new QShortcut(QKeySequence(Qt::Key_D), m_koti);
        m_ullakkoNappain->setContext(Qt::WidgetWithChildrenShortcut);   // ei Notes-välilehdellä kirjoittaessa
        connect(m_ullakkoNappain, &QShortcut::activated, this, [this] { avaaUllakko(); });
    }
    paivitaLataukset();
    if (muuttui) {
        tallenna();
        ilmoita(paalla ? QStringLiteral("Downloads module on: D opens Ullakko in Downloads (Ctrl+Shift+D turns off)")
                       : QStringLiteral("Downloads module off (Ctrl+Shift+D)"));
    }
}

void Paaikkuna::paivitaLataukset()
{
    QString otsikko = QStringLiteral("&2  Windows");
    if (m_sisalto.latauksetPaalla)
        otsikko += QStringLiteral(" · ") + lataukset::teksti(lataukset::laske(latauskansio(), QDateTime::currentDateTime()));
    m_linkitOtsikko->setText(otsikko);
}

void Paaikkuna::avaaUllakko()
{
    const QString exe = ullakonPolku();
    if (exe.isEmpty()) {
        ilmoita(QStringLiteral("Ullakko is not in Apps. Add it (Ins) and D opens it in Downloads."), true);
        return;
    }
    if (!m_kaynnistysEsto && !QFileInfo::exists(exe)) {
        ilmoita(QStringLiteral("Ullakko was not found at %1").arg(QDir::toNativeSeparators(exe)), true);
        return;
    }
    m_kaynnistetty = QStringList{exe, latauskansio()};
    if (!m_kaynnistysEsto && !QProcess::startDetached(exe, {QDir::toNativeSeparators(latauskansio())})) {
        ilmoita(QStringLiteral("Could not start Ullakko."), true);
        return;
    }
    ilmoita(QStringLiteral("Ullakko opened in %1").arg(QDir::toNativeSeparators(latauskansio())));
}

Paaikkuna::Osio Paaikkuna::kohdistettuOsio() const
{
    QWidget *f = QApplication::focusWidget();
    if (f == m_linkit)
        return Osio::Linkit;
    if (f == m_buildit)
        return Osio::Buildit;
    return Osio::Ohjelmat;
}

QList<Kohde> &Paaikkuna::kohteet(Osio o)
{
    return o == Osio::Linkit ? m_sisalto.linkit : m_sisalto.ohjelmat;
}

QListWidget *Paaikkuna::lista(Osio o) const
{
    return o == Osio::Linkit ? m_linkit : m_ohjelmat;
}

void Paaikkuna::avaaValittu(bool kansioon)
{
    const Osio o = kohdistettuOsio();
    if (o == Osio::Buildit) {
        QTreeWidgetItem *it = m_buildit->currentItem();
        if (!it)
            return;
        const Repo r = rivinRepo(it);
        const BuildTila t = m_tilat.value(r.nimi);
        const QString osoite = t.osoite.isEmpty() ? QStringLiteral("https://github.com/%1/actions").arg(r.nimi) : t.osoite;
        QDesktopServices::openUrl(QUrl(osoite));
        return;
    }
    QListWidgetItem *it = lista(o)->currentItem();
    if (!it)
        return;
    const Kohde &k = kohteet(o).at(it->data(RooliIndeksi).toInt());
    if (kansioon) {
        const QFileInfo fi(asetukset::laajennaYmparisto(k.kohde));
        if (!fi.exists()) {
            ilmoita(QStringLiteral("Not a file or folder on this computer: %1").arg(k.kohde), true);
            return;
        }
        Kohde explorer{QString(), QStringLiteral("explorer.exe"),
                       QStringLiteral("/select,\"%1\"").arg(QDir::toNativeSeparators(fi.absoluteFilePath()))};
        QString virhe;
        if (!kaynnistys::kaynnista(explorer, &virhe))
            ilmoita(virhe, true);
        return;
    }
    QString virhe;
    if (kaynnistys::kaynnista(k, &virhe))
        ilmoita(QStringLiteral("Opened %1").arg(k.nimi));
    else
        ilmoita(virhe, true);
}

void Paaikkuna::avaaJono()
{
    QTreeWidgetItem *it = m_buildit->currentItem();
    if (!it)
        return;
    const Repo r = rivinRepo(it);
    if (r.jono.isEmpty()) {
        ilmoita(QStringLiteral("No queue file set for %1 (F2 to set)").arg(r.nimi), true);
        return;
    }
    // HEAD = repon oletushaara, oli se main tai jokin muu.
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/%1/blob/HEAD/%2").arg(r.nimi, r.jono)));
}

void Paaikkuna::avaaRepo()
{
    QTreeWidgetItem *it = m_buildit->currentItem();
    if (!it)
        return;
    QDesktopServices::openUrl(
        QUrl(QStringLiteral("https://github.com/%1").arg(rivinRepo(it).nimi)));
}

void Paaikkuna::lisaaKohde(Osio osio, const Kohde &k)
{
    if (osio == Osio::Buildit)
        return;
    kohteet(osio).append(k);
    osio == Osio::Linkit ? taytaLinkit() : taytaOhjelmat();
    lista(osio)->setCurrentRow(lista(osio)->count() - 1);
    tallenna();
    ilmoita(QStringLiteral("Added %1").arg(k.nimi));
}

void Paaikkuna::lisaa()
{
    const Osio o = kohdistettuOsio();
    if (o == Osio::Buildit) {
        RepoDialogi d(QStringLiteral("Add repository"), Repo{QStringLiteral("s2000591/"), {}}, this);
        if (d.exec() != QDialog::Accepted)
            return;
        poistaLoydetyista(d.repo().nimi);
        m_sisalto.repot.append(d.repo());
        taytaBuildit();
        m_buildit->setCurrentItem(m_buildit->topLevelItem(m_sisalto.repot.size() - 1));
        tallenna();
        if (m_sisalto.builditPaalla)
            haeTila(d.repo().nimi);
        return;
    }
    KohdeDialogi d(o == Osio::Linkit ? QStringLiteral("Add link") : QStringLiteral("Add app"), Kohde{}, this);
    if (d.exec() == QDialog::Accepted)
        lisaaKohde(o, d.kohde());
    lista(o)->setFocus();
}

void Paaikkuna::muokkaa()
{
    const Osio o = kohdistettuOsio();
    if (o == Osio::Buildit) {
        QTreeWidgetItem *it = m_buildit->currentItem();
        if (!it)
            return;
        const int i = it->data(SRepo, RooliIndeksi).toInt();
        const Repo vanha = rivinRepo(it);
        const bool loydetty = onLoydetty(it);
        RepoDialogi d(loydetty ? QStringLiteral("Keep repository") : QStringLiteral("Edit repository"), vanha, this);
        if (d.exec() != QDialog::Accepted)
            return;
        // Dialogin aikana löydetyt ovat voineet päivittyä; oma lista muuttuu vain käyttäjän toimista.
        if (loydetty) {
            poistaLoydetyista(vanha.nimi);
            poistaLoydetyista(d.repo().nimi);
            m_sisalto.repot.append(d.repo());
        } else {
            m_sisalto.repot[i] = d.repo();
        }
        taytaBuildit();
        tallenna();
        if (d.repo().nimi != vanha.nimi && m_sisalto.builditPaalla)
            haeTila(d.repo().nimi);
        return;
    }
    QListWidgetItem *it = lista(o)->currentItem();
    if (!it)
        return;
    const int i = it->data(RooliIndeksi).toInt();
    KohdeDialogi d(QStringLiteral("Edit"), kohteet(o).at(i), this);
    if (d.exec() != QDialog::Accepted)
        return;
    kohteet(o)[i] = d.kohde();
    o == Osio::Linkit ? taytaLinkit() : taytaOhjelmat();
    tallenna();
}

void Paaikkuna::siirra(int suunta)
{
    const Osio o = kohdistettuOsio();
    if (o == Osio::Buildit) {
        QTreeWidgetItem *it = m_buildit->currentItem();
        if (!it)
            return;
        if (onLoydetty(it)) {
            ilmoita(QStringLiteral("Found automatically: F2 keeps it in your own list, then it can be moved"), true);
            return;
        }
        const int i = m_buildit->indexOfTopLevelItem(it), j = i + suunta;
        if (j < 0 || j >= m_sisalto.repot.size())
            return;
        m_sisalto.repot.swapItemsAt(i, j);
        taytaBuildit();
        m_buildit->setCurrentItem(m_buildit->topLevelItem(j));
        tallenna();
        return;
    }
    QListWidget *l = lista(o);
    const int i = l->currentRow(), j = i + suunta;
    if (i < 0 || j < 0 || j >= kohteet(o).size())
        return;
    kohteet(o).swapItemsAt(i, j);
    o == Osio::Linkit ? taytaLinkit() : taytaOhjelmat();
    l->setCurrentRow(j);
    tallenna();
}

void Paaikkuna::poista(bool kysy)
{
    const Osio o = kohdistettuOsio();
    QString nimi;
    int i = -1;
    if (o == Osio::Buildit) {
        if (QTreeWidgetItem *it = m_buildit->currentItem()) {
            i = m_buildit->indexOfTopLevelItem(it);
            nimi = rivinRepo(it).nimi;
        }
    } else if (QListWidgetItem *it = lista(o)->currentItem()) {
        i = it->data(RooliIndeksi).toInt();
        nimi = kohteet(o).at(i).nimi;
    }
    if (i < 0)
        return;
    // Poistaa vain kotiruudulta, ei koskaan itse ohjelmaa tai kansiota.
    if (kysy
        && QMessageBox::question(this, QStringLiteral("Remove"),
                                 QStringLiteral("Remove \"%1\" from Kotiruutu?\n(Nothing is deleted from the computer.)")
                                     .arg(nimi))
               != QMessageBox::Yes)
        return;
    if (o == Osio::Buildit) {
        // Nimen mukaan: löydetyt rivit ovat voineet vaihtua kysymyksen aikana.
        m_sisalto.repot.removeIf([&](const Repo &r) { return r.nimi == nimi; });
        poistaLoydetyista(nimi);
        m_sisalto.piilotetut.append(nimi);  // ei takaisin itsestään; Ins tuo takaisin
        taytaBuildit();
    } else {
        kohteet(o).removeAt(i);
        o == Osio::Linkit ? taytaLinkit() : taytaOhjelmat();
    }
    tallenna();
    ilmoita(QStringLiteral("Removed %1").arg(nimi));
}

void Paaikkuna::naytaOhje()
{
    QMessageBox::information(
        this, QStringLiteral("Kotiruutu %1").arg(QStringLiteral(KOTIRUUTU_VERSIO)),
        QStringLiteral("<table cellpadding=2>"
                       "<tr><td><b>Ctrl+1 / 2 / 3</b></td><td>Apps / Windows / Builds (Tab also moves)</td></tr>"
                       "<tr><td><b>Enter</b></td><td>Open (Builds: the run page)</td></tr>"
                       "<tr><td><b>Ctrl+Shift+Enter</b></td><td>Show in Explorer</td></tr>"
                       "<tr><td><b>Q</b></td><td>Builds: open the queue file</td></tr>"
                       "<tr><td><b>Ctrl+Enter</b></td><td>Builds: open the repository</td></tr>"
                       "<tr><td><b>Ins / F2 / Del</b></td><td>Add / edit / remove (only from Kotiruutu)</td></tr>"
                       "<tr><td><b>Ctrl+arrows</b></td><td>Move the selected item</td></tr>"
                       "<tr><td><b>F5</b></td><td>Refresh builds (running ones are checked every minute)</td></tr>"
                       "<tr><td><b>N</b></td><td>Builds: recently changed repositories on / off (in italics; F2 keeps, Del hides)</td></tr>"
                       "<tr><td><b>Ctrl+B</b></td><td>Builds module on / off</td></tr>"
                       "<tr><td><b>Ctrl+T</b></td><td>Theme: Light / Dark / System</td></tr>"
                       "<tr><td><b>Ctrl+Shift+T</b></td><td>All themes (arrows preview, Enter keeps, Esc cancels)</td></tr>"
                       "<tr><td><b>U</b></td><td>Apps / Builds: update (runs the repo's install script); ↑ = newer build</td></tr>"
                       "<tr><td><b>Ctrl+Shift+M</b></td><td>Notes module on / off; Ctrl+4 opens Notes</td></tr>"
                       "<tr><td><b>Ctrl+Shift+D</b></td><td>Downloads module on / off: item count in the Windows heading, D opens Ullakko there</td></tr>"
                       "<tr><td><b>Ctrl+Shift+F</b></td><td>Quick search module on / off: Ctrl+F searches apps, links and repositories, Enter opens the first, Esc clears</td></tr>"
                       "<tr><td><b>Notes</b></td><td>Ins new · F2 rename · Del delete · Enter edit · Esc list · Ctrl+S sync</td></tr>"
                       "</table><p>Drop programs, shortcuts or folders on the window to add them.<br>"
                       "Settings: %1</p>")
            .arg(QDir::toNativeSeparators(m_polku).toHtmlEscaped()));
}

void Paaikkuna::asetaTeema(const QString &nimi)
{
    m_sisalto.teema = teemat::normalisoi(nimi);
    naytaTeema(m_sisalto.teema);
    tallenna();
    ilmoita(QStringLiteral("Theme: %1 (Ctrl+T, Ctrl+Shift+T: all themes)").arg(teemat::naytettavaNimi(m_sisalto.teema)));
}

void Paaikkuna::naytaTeema(const QString &nimi)
{
    teemat::kayta(nimi);
    // Listojen omat värit (himmeät puuttuvat, tilavärit) lasketaan paletista: täytetään uudelleen.
    taytaOhjelmat();
    taytaLinkit();
    for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
        QTreeWidgetItem *it = m_buildit->topLevelItem(i);
        naytaTila(it, m_tilat.value(rivinRepo(it).nimi));
    }
}

void Paaikkuna::valitseTeema()
{
    // Teemavalitsin (v0.4.0): pelkkä näppäimellä aukeava ikkuna, ei valikkoja eikä näkyviä nappeja
    // kotiruudulla. Nuolet esikatselevat heti, Enter pitää, Esc palauttaa entisen.
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Theme"));
    auto *lista = new QListWidget(&d);
    auto lisaa = [lista](const QString &id) {
        auto *it = new QListWidgetItem(teemat::naytettavaNimi(id), lista);
        it->setData(Qt::UserRole, id);
    };
    lisaa(QStringLiteral("system"));
    for (const teemat::Teema &t : teemat::kaikki())
        lisaa(t.id);
    const QString alkuperainen = m_sisalto.teema;
    for (int i = 0; i < lista->count(); ++i)
        if (lista->item(i)->data(Qt::UserRole).toString() == alkuperainen)
            lista->setCurrentRow(i);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d);
    connect(napit, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    connect(lista, &QListWidget::itemActivated, &d, &QDialog::accept);
    auto *asettelu = new QVBoxLayout(&d);
    asettelu->addWidget(new QLabel(QStringLiteral("Arrows preview · Enter keeps · Esc cancels"), &d));
    asettelu->addWidget(lista);
    asettelu->addWidget(napit);
    m_esikatselu = true;
    connect(lista, &QListWidget::currentItemChanged, &d, [this](QListWidgetItem *it) {
        if (it)
            naytaTeema(it->data(Qt::UserRole).toString());
    });
    m_teemaValitsin = &d;
    lista->setFocus();
    const bool ok = d.exec() == QDialog::Accepted && lista->currentItem();
    m_teemaValitsin = nullptr;
    m_esikatselu = false;
    if (ok)
        asetaTeema(lista->currentItem()->data(Qt::UserRole).toString());
    else
        naytaTeema(alkuperainen);
}

void Paaikkuna::changeEvent(QEvent *e)
{
    QMainWindow::changeEvent(e);
    // System-teema: Windowsin vaalea/tumma tila vaihtui kesken käytön.
    if (e->type() == QEvent::ThemeChange && m_sisalto.teema == QLatin1String("system") && !m_esikatselu)
        QTimer::singleShot(0, this, [this] { asetaTeema(QStringLiteral("system")); });
}

void Paaikkuna::ilmoita(const QString &teksti, bool virhe)
{
    statusBar()->setStyleSheet(virhe ? QStringLiteral("color: %1;").arg(teemat::vari(teemat::Rooli::Virhe).name())
                                     : QString());
    statusBar()->showMessage(teksti, virhe ? 8000 : 4000);
}

void Paaikkuna::tallenna()
{
    if (m_tallennusEsto)
        return;
    QString virhe;
    if (!asetukset::kirjoita(m_polku, m_sisalto, &virhe))
        ilmoita(QStringLiteral("Could not save settings: %1").arg(virhe), true);
}

void Paaikkuna::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
}

void Paaikkuna::dropEvent(QDropEvent *e)
{
    for (const QUrl &u : e->mimeData()->urls()) {
        if (!u.isLocalFile())
            continue;
        const QFileInfo fi(u.toLocalFile());
        const Kohde k{fi.isDir() ? fi.fileName() : fi.completeBaseName(),
                      QDir::toNativeSeparators(fi.absoluteFilePath()), {}};
        // Kansiot Windows-linkkeihin, kaikki muu ohjelmiin.
        lisaaKohde(fi.isDir() ? Osio::Linkit : Osio::Ohjelmat, k);
    }
    e->acceptProposedAction();
}

void Paaikkuna::showEvent(QShowEvent *e)
{
    QMainWindow::showEvent(e);
    if (!m_haettuKerran)
        QTimer::singleShot(0, this, [this] { paivitaBuildit(); });
}

void Paaikkuna::closeEvent(QCloseEvent *e)
{
    QSettings().setValue(QStringLiteral("geometry"), saveGeometry());
    QMainWindow::closeEvent(e);
}
