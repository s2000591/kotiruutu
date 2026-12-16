#include "paaikkuna.h"

#include "kaynnistys.h"
#include "muokkaus.h"
#include "teemat.h"
#include "versio.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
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
#include <QStatusBar>
#include <QStyle>
#include <QTime>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace {

// Builds-listan sarakkeet
enum Sarake { SMerkki, SRepo, STila, SOtsikko, SHaara, SAika, SJono, SMaara };

constexpr int RooliIndeksi = Qt::UserRole + 1;
constexpr int PaivitysVali = 10 * 60 * 1000;  // buildit 10 min välein, kun ikkuna on auki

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
                                QStringLiteral("Queue")});
    m_buildit->setRootIsDecorated(false);
    m_buildit->setUniformRowHeights(true);
    m_buildit->setAllColumnsShowFocus(true);
    m_buildit->header()->setStretchLastSection(false);
    m_buildit->header()->setSectionResizeMode(SOtsikko, QHeaderView::Stretch);
    for (int s : {SMerkki, SRepo, STila, SHaara, SAika, SJono})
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
    alarivi->addWidget(rakennaOsio(QStringLiteral("&2  Windows"), m_linkit));
    m_builditOsio = rakennaOsio(QStringLiteral("&3  Builds"), m_buildit);
    alarivi->addWidget(m_builditOsio);
    alarivi->setStretchFactor(0, 1);
    alarivi->setStretchFactor(1, 3);

    auto *pystyssa = new QSplitter(Qt::Vertical);
    pystyssa->addWidget(rakennaOsio(QStringLiteral("&1  Apps"), m_ohjelmat));
    pystyssa->addWidget(alarivi);
    pystyssa->setStretchFactor(0, 1);
    pystyssa->setStretchFactor(1, 2);
    setCentralWidget(pystyssa);

    m_haku = new BuildHaku(this);
    connect(m_haku, &BuildHaku::valmis, this, [this](const QString &repo, const BuildTila &t) {
        m_tilat.insert(repo, t);
        if (--m_kesken == 0) {
            int vikoja = 0;
            for (const Repo &r : m_sisalto.repot)
                vikoja += m_tilat.value(r.nimi).tila == BuildTila::Tila::Epaonnistui;
            ilmoita(vikoja ? QStringLiteral("Builds checked %1 · %2 failed").arg(QTime::currentTime().toString(QStringLiteral("HH:mm"))).arg(vikoja)
                           : QStringLiteral("Builds checked %1").arg(QTime::currentTime().toString(QStringLiteral("HH:mm"))),
                    vikoja > 0);
        }
        for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
            QTreeWidgetItem *it = m_buildit->topLevelItem(i);
            const int r = it->data(SRepo, RooliIndeksi).toInt();
            if (r >= 0 && r < m_sisalto.repot.size() && m_sisalto.repot.at(r).nimi == repo)
                naytaTila(it, t);
        }
    });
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
    koko(QKeySequence(Qt::CTRL | Qt::Key_1), [this] { m_ohjelmat->setFocus(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_2), [this] { m_linkit->setFocus(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_3), [this] {
        if (m_builditOsio->isVisible())
            m_buildit->setFocus();
    });
    koko(QKeySequence(Qt::Key_F5), [this] { paivitaBuildit(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_B), [this] { asetaBuilditPaalle(!m_sisalto.builditPaalla); });
    koko(QKeySequence(Qt::Key_F1), [this] { naytaOhje(); });
    koko(QKeySequence(Qt::CTRL | Qt::Key_T), [this] { asetaTeema(teemat::seuraava(m_sisalto.teema)); });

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
        auto *it = new QListWidgetItem(kuvake(k), k.nimi, m_ohjelmat);
        it->setToolTip(vihje(k));
        it->setData(RooliIndeksi, i);
        if (!kaynnistys::loytyy(k.kohde))
            it->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
    }
    if (m_ohjelmat->count())
        m_ohjelmat->setCurrentRow(qBound(0, valittu, m_ohjelmat->count() - 1));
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
            it->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
    }
    if (m_linkit->count())
        m_linkit->setCurrentRow(qBound(0, valittu, m_linkit->count() - 1));
}

void Paaikkuna::taytaBuildit()
{
    const int valittu = m_buildit->currentItem() ? m_buildit->indexOfTopLevelItem(m_buildit->currentItem()) : 0;
    m_buildit->clear();
    for (int i = 0; i < m_sisalto.repot.size(); ++i) {
        const Repo &r = m_sisalto.repot.at(i);
        auto *it = new QTreeWidgetItem(m_buildit);
        it->setText(SRepo, lyhytNimi(r.nimi));
        it->setToolTip(SRepo, r.nimi);
        it->setData(SRepo, RooliIndeksi, i);
        it->setText(SJono, r.jono.isEmpty() ? QString() : QFileInfo(r.jono).fileName());
        it->setToolTip(SJono, r.jono.isEmpty() ? QStringLiteral("No queue file (F2 to set)")
                                               : QStringLiteral("%1 (Q to open)").arg(r.jono));
        naytaTila(it, m_tilat.value(r.nimi));
    }
    if (m_buildit->topLevelItemCount())
        m_buildit->setCurrentItem(m_buildit->topLevelItem(qBound(0, valittu, m_buildit->topLevelItemCount() - 1)));
}

void Paaikkuna::naytaTila(QTreeWidgetItem *it, const BuildTila &t)
{
    it->setText(SMerkki, buildit::tilanMerkki(t.tila));
    it->setText(STila, buildit::tilanNimi(t.tila));
    // Värit luettaviksi sekä vaalealla että tummalla teemalla (Windowsin tumma tila).
    const bool tumma = palette().color(QPalette::Base).lightness() < 128;
    QColor vari = palette().color(QPalette::Text);
    if (t.tila == BuildTila::Tila::Onnistui)
        vari = tumma ? QColor(0x3f, 0xb9, 0x50) : QColor(0x1a, 0x7f, 0x37);
    else if (t.tila == BuildTila::Tila::Epaonnistui || t.tila == BuildTila::Tila::Virhe)
        vari = tumma ? QColor(0xf8, 0x51, 0x49) : QColor(0xcf, 0x22, 0x2e);
    else if (t.tila == BuildTila::Tila::Kaynnissa || t.tila == BuildTila::Tila::Jonossa)
        vari = tumma ? QColor(0xd2, 0x99, 0x22) : QColor(0x9a, 0x67, 0x00);
    it->setForeground(SMerkki, vari);
    it->setForeground(STila, vari);
    it->setText(SOtsikko, t.tila == BuildTila::Tila::Virhe ? t.virhe : t.otsikko);
    it->setToolTip(SOtsikko, t.tila == BuildTila::Tila::Virhe
                                 ? t.virhe
                                 : QStringLiteral("%1\n%2").arg(t.tyonkulku, t.otsikko).trimmed());
    it->setText(SHaara, t.haara);
    it->setText(SAika, buildit::ika(t.aika, QDateTime::currentDateTimeUtc()));
    it->setToolTip(SAika, t.aika.isValid() ? t.aika.toLocalTime().toString(QStringLiteral("d.M.yyyy HH:mm")) : QString());
}

void Paaikkuna::paivitaBuildit()
{
    if (!m_sisalto.builditPaalla)
        return;
    m_haettuKerran = true;
    for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
        QTreeWidgetItem *it = m_buildit->topLevelItem(i);
        it->setText(SMerkki, buildit::tilanMerkki(BuildTila::Tila::Haetaan));
    }
    m_kesken = m_sisalto.repot.size();
    for (const Repo &r : m_sisalto.repot)
        m_haku->hae(r.nimi);
    ilmoita(QStringLiteral("Checking %1 repositories…").arg(m_sisalto.repot.size()));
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
    if (muuttui) {
        tallenna();
        ilmoita(paalla ? QStringLiteral("Builds module on (Ctrl+B)") : QStringLiteral("Builds module off (Ctrl+B)"));
        if (paalla && isVisible())
            paivitaBuildit();
    }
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
        const Repo &r = m_sisalto.repot.at(it->data(SRepo, RooliIndeksi).toInt());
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
    const Repo &r = m_sisalto.repot.at(it->data(SRepo, RooliIndeksi).toInt());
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
        QUrl(QStringLiteral("https://github.com/%1").arg(m_sisalto.repot.at(it->data(SRepo, RooliIndeksi).toInt()).nimi)));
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
        m_sisalto.repot.append(d.repo());
        taytaBuildit();
        m_buildit->setCurrentItem(m_buildit->topLevelItem(m_buildit->topLevelItemCount() - 1));
        tallenna();
        if (m_sisalto.builditPaalla) {
            ++m_kesken;
            m_haku->hae(d.repo().nimi);
        }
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
        RepoDialogi d(QStringLiteral("Edit repository"), m_sisalto.repot.at(i), this);
        if (d.exec() != QDialog::Accepted)
            return;
        const bool uusiNimi = d.repo().nimi != m_sisalto.repot.at(i).nimi;
        m_sisalto.repot[i] = d.repo();
        taytaBuildit();
        tallenna();
        if (uusiNimi && m_sisalto.builditPaalla) {
            ++m_kesken;
            m_haku->hae(d.repo().nimi);
        }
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
            nimi = m_sisalto.repot.at(i).nimi;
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
        m_sisalto.repot.removeAt(i);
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
                       "<tr><td><b>F5</b></td><td>Refresh builds</td></tr>"
                       "<tr><td><b>Ctrl+B</b></td><td>Builds module on / off</td></tr>"
                       "<tr><td><b>Ctrl+T</b></td><td>Theme: Light / Dark / System</td></tr>"
                       "</table><p>Drop programs, shortcuts or folders on the window to add them.<br>"
                       "Settings: %1</p>")
            .arg(QDir::toNativeSeparators(m_polku).toHtmlEscaped()));
}

void Paaikkuna::asetaTeema(const QString &nimi)
{
    m_sisalto.teema = teemat::normalisoi(nimi);
    teemat::kayta(m_sisalto.teema);
    // Listojen omat värit (himmeät puuttuvat, tilavärit) lasketaan paletista: täytetään uudelleen.
    taytaOhjelmat();
    taytaLinkit();
    for (int i = 0; i < m_buildit->topLevelItemCount(); ++i) {
        QTreeWidgetItem *it = m_buildit->topLevelItem(i);
        const int r = it->data(SRepo, RooliIndeksi).toInt();
        if (r >= 0 && r < m_sisalto.repot.size())
            naytaTila(it, m_tilat.value(m_sisalto.repot.at(r).nimi));
    }
    tallenna();
    ilmoita(QStringLiteral("Theme: %1 (Ctrl+T)").arg(teemat::naytettavaNimi(m_sisalto.teema)));
}

void Paaikkuna::changeEvent(QEvent *e)
{
    QMainWindow::changeEvent(e);
    // System-teema: Windowsin vaalea/tumma tila vaihtui kesken käytön.
    if (e->type() == QEvent::ThemeChange && m_sisalto.teema == QLatin1String("system"))
        QTimer::singleShot(0, this, [this] { asetaTeema(QStringLiteral("system")); });
}

void Paaikkuna::ilmoita(const QString &teksti, bool virhe)
{
    const bool tumma = palette().color(QPalette::Window).lightness() < 128;
    statusBar()->setStyleSheet(virhe ? (tumma ? QStringLiteral("color: #f85149;") : QStringLiteral("color: #cf222e;"))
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
    if (!m_haettuKerran && m_sisalto.builditPaalla)
        QTimer::singleShot(0, this, [this] { paivitaBuildit(); });
}

void Paaikkuna::closeEvent(QCloseEvent *e)
{
    QSettings().setValue(QStringLiteral("geometry"), saveGeometry());
    QMainWindow::closeEvent(e);
}
