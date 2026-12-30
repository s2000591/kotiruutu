// Ikkunan testit: näppäimistö, tallennus, Builds-moduuli ja gh:n vastaus (vale-gh).
#include "paaikkuna.h"

#include <QApplication>
#include <QStatusBar>
#include <QTabWidget>
#include "muistio.h"
#include "muistionakyma.h"

#include <QDialog>
#include <QFile>
#include <QTimer>
#include <QListWidget>
#include <QLineEdit>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

class Ikkunatestit : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("Attic Workshop Test"));
        QCoreApplication::setApplicationName(QStringLiteral("Kotiruutu Test"));
    }

    void ensimmainenKaynnistysTallentaaOletukset()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Paaikkuna w(polku);
        QVERIFY(QFile::exists(polku));
        QVERIFY(w.linkkiLista()->count() > 0);
        QCOMPARE(w.linkkiLista()->item(0)->text(), QStringLiteral("Apps & features (uninstall)"));
        QCOMPARE(w.buildiLista()->topLevelItemCount(), w.sisalto().repot.size());
    }

    void lisaysSiirtoJaPoisto()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        {
            Paaikkuna w(polku);
            w.setGh(QStringLiteral("ei-gh-testeissa"));  // ei oikeita verkkohakuja
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            const int alku = w.sisalto().ohjelmat.size();
            w.lisaaKohde(Paaikkuna::Osio::Ohjelmat, {QStringLiteral("A"), QStringLiteral("/a.exe"), {}});
            w.lisaaKohde(Paaikkuna::Osio::Ohjelmat, {QStringLiteral("B"), QStringLiteral("/b.exe"), {}});
            QCOMPARE(w.sisalto().ohjelmat.size(), alku + 2);
            w.ohjelmaLista()->setFocus();
            w.ohjelmaLista()->setCurrentRow(alku + 1);
            QTest::keyClick(w.ohjelmaLista(), Qt::Key_Left, Qt::ControlModifier);  // B ennen A:ta
            QCOMPARE(w.sisalto().ohjelmat.at(alku).nimi, QStringLiteral("B"));
            QCOMPARE(w.ohjelmaLista()->currentRow(), alku);
            w.poista(false);
            QCOMPARE(w.sisalto().ohjelmat.size(), alku + 1);
            QCOMPARE(w.sisalto().ohjelmat.last().nimi, QStringLiteral("A"));
        }
        // Säilyy uuteen käynnistykseen.
        Paaikkuna w2(polku);
        QCOMPARE(w2.sisalto().ohjelmat.last().nimi, QStringLiteral("A"));
    }

    void rikkinaistaTiedostoaEiKorvata()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        QFile f(polku);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ rikki");
        f.close();
        Paaikkuna w(polku);
        QVERIFY(w.tallennusEstetty());
        w.lisaaKohde(Paaikkuna::Osio::Ohjelmat, {QStringLiteral("A"), QStringLiteral("/a.exe"), {}});
        QFile g(polku);
        QVERIFY(g.open(QIODevice::ReadOnly));
        QCOMPARE(g.readAll(), QByteArray("{ rikki"));
    }

    void builditModuuliPoisJaTakaisin()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Paaikkuna w(polku);
        w.setGh(QStringLiteral("ei-gh-testeissa"));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.asetaBuilditPaalle(false);
        QVERIFY(!w.buildiLista()->isVisible());
        Paaikkuna w2(polku);
        QVERIFY(!w2.sisalto().builditPaalla);
        w.asetaBuilditPaalle(true);
        QVERIFY(w.buildiLista()->isVisible());
    }

    void pikahakuModuuli()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Sisalto s = asetukset::oletukset();
        s.ohjelmat = {Kohde{QStringLiteral("Ullakko"), QStringLiteral("C:/dev/ullakko/Ullakko.exe"), {}},
                      Kohde{QStringLiteral("Lipasto"), QStringLiteral("C:/dev/photos/Lipasto.exe"), {}},
                      Kohde{QStringLiteral("Renoise"), QStringLiteral("C:/Program Files/Renoise/Renoise.exe"), {}}};
        s.linkit = {Kohde{QStringLiteral("Downloads"), QStringLiteral("%USERPROFILE%\\Downloads"), {}},
                    Kohde{QStringLiteral("Sound settings"), QStringLiteral("ms-settings:sound"), {}}};
        s.repot = {Repo{QStringLiteral("s2000591/ullakko"), {}}, Repo{QStringLiteral("s2000591/pum"), {}}};
        s.loydaRepot = false;
        QVERIFY(asetukset::kirjoita(polku, s));
        Paaikkuna w(polku);
        w.setGh(QStringLiteral("ei-gh-testeissa"));
        w.asetaKaynnistysEsto(true);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto nakyvat = [](QListWidget *l) {
            QStringList n;
            for (int i = 0; i < l->count(); ++i)
                if (!l->item(i)->isHidden())
                    n << l->item(i)->text();
            return n;
        };
        // Oletuksena pois: kenttää ei näy eikä Ctrl+F tee mitään.
        QVERIFY(!w.hakuKentta()->isVisible());
        w.avaaHaku();
        QVERIFY(!w.hakuKentta()->isVisible());
        w.asetaPikahakuPaalle(true);
        QVERIFY(!w.hakuKentta()->isVisible());   // päälläkin kenttä näkyy vasta Ctrl+F:llä
        w.avaaHaku();
        QVERIFY(w.hakuKentta()->isVisible());
        // Kirjoitus suodattaa kaikki kolme osiota; haku osuu myös polkuun.
        QTest::keyClicks(w.hakuKentta(), QStringLiteral("ulla"));
        QCOMPARE(nakyvat(w.ohjelmaLista()), QStringList{QStringLiteral("Ullakko")});
        QVERIFY(nakyvat(w.linkkiLista()).isEmpty());
        QVERIFY(!w.buildiLista()->topLevelItem(0)->isHidden());
        QVERIFY(w.buildiLista()->topLevelItem(1)->isHidden());
        QCOMPARE(w.osumia(), 2);
        w.hakuKentta()->setText(QStringLiteral("photos"));
        QCOMPARE(nakyvat(w.ohjelmaLista()), QStringList{QStringLiteral("Lipasto")});
        // ↓ siirtää tuloksiin, suodatus jää.
        QTest::keyClick(w.hakuKentta(), Qt::Key_Down);
        QCOMPARE(w.ohjelmaLista()->currentItem()->text(), QStringLiteral("Lipasto"));
        QCOMPARE(nakyvat(w.ohjelmaLista()).size(), 1);
        // Enter avaa ensimmäisen osuman (käynnistys estetty testissä) ja sulkee haun; valinta jää siihen.
        w.avaaHaku();
        w.hakuKentta()->setText(QStringLiteral("sound"));
        QTest::keyClick(w.hakuKentta(), Qt::Key_Return);
        QCOMPARE(w.linkkiLista()->currentItem()->text(), QStringLiteral("Sound settings"));
        QVERIFY(!w.hakuKentta()->isVisible());
        QCOMPARE(nakyvat(w.ohjelmaLista()).size(), 3);
        QCOMPARE(nakyvat(w.linkkiLista()).size(), 2);
        // Ei osumia: kerrotaan, Enter ei tee mitään. Esc tyhjentää.
        w.avaaHaku();
        w.hakuKentta()->setText(QStringLiteral("zzzz"));
        QCOMPARE(w.osumia(), 0);
        QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("No matches")));
        QTest::keyClick(w.hakuKentta(), Qt::Key_Return);
        QVERIFY(w.hakuKentta()->isVisible());
        QTest::keyClick(w.hakuKentta(), Qt::Key_Escape);
        QVERIFY(!w.hakuKentta()->isVisible());
        QCOMPARE(nakyvat(w.ohjelmaLista()).size(), 3);
        // Suodatus säilyy, kun lista täytetään uudelleen (esim. buildien päivitys kesken haun).
        w.avaaHaku();
        w.hakuKentta()->setText(QStringLiteral("reno"));
        w.lisaaKohde(Paaikkuna::Osio::Ohjelmat, Kohde{QStringLiteral("Vihko"), QStringLiteral("C:/dev/vihko/Vihko.exe"), {}});
        QCOMPARE(nakyvat(w.ohjelmaLista()), QStringList{QStringLiteral("Renoise")});
        // Säilyy asetuksissa; pois päältä haku sulkeutuu ja rivit palaavat.
        Paaikkuna w2(polku);
        QVERIFY(w2.sisalto().pikahakuPaalla);
        w.asetaPikahakuPaalle(false);
        QVERIFY(!w.hakuKentta()->isVisible());
        QCOMPARE(nakyvat(w.ohjelmaLista()).size(), 4);
    }

    void latauksetModuuli()
    {
        // Oletuksena pois: otsikko kuten ennen, eikä D tee mitään. Päällä: laskuri ja D avaa Ullakon.
        QTemporaryDir d, lataukset;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Sisalto s = asetukset::oletukset();
        s.ohjelmat = {Kohde{QStringLiteral("Ullakko"), QStringLiteral("C:/dev/ullakko/Ullakko.exe"), {}}};
        s.latauskansio = lataukset.path();
        QVERIFY(asetukset::kirjoita(polku, s));
        Paaikkuna w(polku);
        w.setGh(QStringLiteral("ei-gh-testeissa"));
        w.asetaKaynnistysEsto(true);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QCOMPARE(w.linkkienOtsikko(), QStringLiteral("&2  Windows"));
        w.linkkiLista()->setFocus();
        QTest::keyClick(w.linkkiLista(), Qt::Key_D);
        QVERIFY(w.viimeisinKaynnistys().isEmpty());
        w.asetaLatauksetPaalle(true);
        QCOMPARE(w.linkkienOtsikko(), QStringLiteral("&2  Windows · Downloads: empty"));
        // Uusi tiedosto kansioon: laskuri päivittyy itsestään (kansion vahti).
        QFile f(lataukset.filePath(QStringLiteral("setup.exe")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("x");
        f.close();
        QTRY_COMPARE_WITH_TIMEOUT(w.linkkienOtsikko(), QStringLiteral("&2  Windows · Downloads: 1 item · 1 new today"), 5000);
        w.avaaUllakko();
        QCOMPARE(w.viimeisinKaynnistys(), (QStringList{QStringLiteral("C:/dev/ullakko/Ullakko.exe"), lataukset.path()}));
        QVERIFY(QFileInfo::exists(f.fileName()));   // kansioon ei kosketa
        // Säilyy; pois päältä kaikki katoaa.
        Paaikkuna w2(polku);
        QVERIFY(w2.sisalto().latauksetPaalla);
        w.asetaLatauksetPaalle(false);
        QCOMPARE(w.linkkienOtsikko(), QStringLiteral("&2  Windows"));
        // Ilman Ullakkoa Apps-listassa: kerrotaan, ei käynnistetä.
        QTemporaryDir d2;
        Sisalto tyhja = asetukset::oletukset();
        tyhja.ohjelmat.clear();
        tyhja.latauksetPaalla = true;
        tyhja.latauskansio = lataukset.path();
        QVERIFY(asetukset::kirjoita(d2.filePath(QStringLiteral("k.json")), tyhja));
        Paaikkuna w3(d2.filePath(QStringLiteral("k.json")));
        w3.setGh(QStringLiteral("ei-gh-testeissa"));
        w3.asetaKaynnistysEsto(true);
        w3.avaaUllakko();
        QVERIFY(w3.viimeisinKaynnistys().isEmpty());
        QVERIFY(w3.statusBar()->currentMessage().contains(QStringLiteral("not in Apps")));
    }

    void viimeisetRepotListaan()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        const QString uusi = QStringLiteral("s2000591/uusi"), toinen = QStringLiteral("s2000591/toinen");
        {
            Paaikkuna w(polku);
            w.setGh(QStringLiteral("ei-gh-testeissa"));
            const int omat = w.sisalto().repot.size();
            const QString oma = w.sisalto().repot.first().nimi;
            auto *luettelo = w.findChild<RepoLuettelo *>();
            // Omassa listassa oleva ja muistio eivät tule toiseen kertaan.
            emit luettelo->valmis(true, {uusi, oma, w.sisalto().muistioRepo, toinen});
            QCOMPARE(w.loydetytRepot(), (QStringList{uusi, toinen}));
            QCOMPARE(w.buildiLista()->topLevelItemCount(), omat + 2);
            QCOMPARE(w.sisalto().repot.size(), omat);  // ei tallennu omaan listaan
            emit luettelo->valmis(false, {});          // verkkovirhe ei tyhjennä
            QCOMPARE(w.loydetytRepot().size(), 2);

            // Del piilottaa pysyvästi, valinta seuraa repoa.
            w.show();
            QVERIFY(QTest::qWaitForWindowExposed(&w));
            w.buildiLista()->setFocus();
            w.buildiLista()->setCurrentItem(w.buildiLista()->topLevelItem(omat + 1));
            emit luettelo->valmis(true, {toinen, uusi});
            QCOMPARE(w.buildiLista()->currentItem()->text(1), QStringLiteral("toinen"));
            w.buildiLista()->setCurrentItem(w.buildiLista()->topLevelItem(omat + 1));
            w.poista(false);
            QCOMPARE(w.loydetytRepot(), QStringList{toinen});
            QCOMPARE(w.sisalto().piilotetut, QStringList{uusi});
            emit luettelo->valmis(true, {toinen, uusi});
            QCOMPARE(w.loydetytRepot(), QStringList{toinen});

            QTest::keyClick(w.buildiLista(), Qt::Key_N);
            QVERIFY(w.loydetytRepot().isEmpty());
            QCOMPARE(w.buildiLista()->topLevelItemCount(), omat);
        }
        Paaikkuna w2(polku);
        QVERIFY(!w2.sisalto().loydaRepot);
        QCOMPARE(w2.sisalto().piilotetut, QStringList{uusi});
    }

    void keskenOlevanSeuranta()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Sisalto s;
        s.repot = {{QStringLiteral("s2000591/a"), {}}, {QStringLiteral("s2000591/b"), {}}};
        s.loydaRepot = false;
        QVERIFY(asetukset::kirjoita(polku, s));
        Paaikkuna w(polku);
        w.setGh(QStringLiteral("ei-gh-testeissa"));
        QSignalSpy spy(w.haku(), &BuildHaku::valmis);
        const auto kierros = [&](BuildTila::Tila a, BuildTila::Tila b) {
            // Oikea haku epäonnistuu (ei gh:ta); tulokset annetaan itse sen jälkeen.
            w.paivitaBuildit();
            QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 2, 5000);
            spy.clear();
            BuildTila ta, tb;
            ta.tila = a;
            tb.tila = b;
            w.lisaaHakuja(2);
            emit w.haku()->valmis(QStringLiteral("s2000591/a"), ta);
            emit w.haku()->valmis(QStringLiteral("s2000591/b"), tb);
            spy.clear();
        };
        kierros(BuildTila::Tila::Kaynnissa, BuildTila::Tila::Epaonnistui);
        QCOMPARE(w.buildienOtsikko(), QStringLiteral("3  Builds · 1 running · 1 failed"));
        // Seuranta hakee vain kesken olevan, eikä verkkovirhe pyyhi sen tilaa.
        w.seuraaKeskeneraisia();
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 5000);
        QCOMPARE(spy.at(0).at(0).toString(), QStringLiteral("s2000591/a"));
        QCOMPARE(w.buildiLista()->topLevelItem(0)->text(2), QStringLiteral("Running"));
        spy.clear();
        BuildTila ok;
        ok.tila = BuildTila::Tila::Onnistui;
        w.lisaaHakuja(1);
        emit w.haku()->valmis(QStringLiteral("s2000591/a"), ok);
        QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("Finished: a passed"));
        QCOMPARE(w.buildienOtsikko(), QStringLiteral("3  Builds · 1 failed"));
    }

    void muistioModuuliValilehdeksi()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        {
            Paaikkuna w(polku);
            w.muistio()->setGh(QStringLiteral("ei-gh-testeissa"));
            w.muistio()->setKansio(d.filePath(QStringLiteral("muistio")));
            QVERIFY(!w.sisalto().muistioPaalla);  // oletuksena pois
            QVERIFY(w.findChild<QTabWidget *>()->count() == 1);
            w.asetaMuistioPaalle(true);
            QCOMPARE(w.findChild<QTabWidget *>()->count(), 2);
            QVERIFY(w.muistio()->uusi(QStringLiteral("Testi")));
            QCOMPARE(w.muistioNakyma()->lista()->count(), 1);
        }
        Paaikkuna w2(polku);
        QVERIFY(w2.sisalto().muistioPaalla);
        w2.asetaMuistioPaalle(false);
        QCOMPARE(w2.findChild<QTabWidget *>()->count(), 1);
    }

    void teemaVaihtuuJaSailyy()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        {
            Paaikkuna w(polku);
            QVERIFY(QApplication::palette().color(QPalette::Base).lightness() > 200);  // oletus vaalea
            w.asetaTeema(QStringLiteral("dark"));
            QVERIFY(QApplication::palette().color(QPalette::Base).lightness() < 60);
            QVERIFY(QApplication::palette().color(QPalette::Text).lightness() > 200);
        }
        Paaikkuna w2(polku);
        QCOMPARE(w2.sisalto().teema, QStringLiteral("dark"));
        w2.asetaTeema(QStringLiteral("light"));
        QVERIFY(QApplication::palette().color(QPalette::Base).lightness() > 200);
    }

    void teemavalitsinNappaimistolla()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        Paaikkuna w(polku);
        w.asetaTeema(QStringLiteral("light"));
        // Esc: esikatselu peruuntuu, teema ennallaan.
        QTimer::singleShot(0, &w, [&w] {
            QDialog *v = w.teemaValitsin();
            QVERIFY(v);
            auto *l = v->findChild<QListWidget *>();
            QTest::keyClick(l, Qt::Key_Down);  // Light -> Dark (esikatselu)
            QVERIFY(QApplication::palette().color(QPalette::Base).lightness() < 60);
            QTest::keyClick(l, Qt::Key_Escape);
        });
        w.valitseTeema();
        QCOMPARE(w.sisalto().teema, QStringLiteral("light"));
        QVERIFY(QApplication::palette().color(QPalette::Base).lightness() > 200);
        // Nuolet + Enter: valittu teema jää ja tallentuu.
        QTimer::singleShot(0, &w, [&w] {
            auto *l = w.teemaValitsin()->findChild<QListWidget *>();
            for (int i = 0; i < l->count(); ++i)
                if (l->item(i)->data(Qt::UserRole).toString() == QLatin1String("nord"))
                    l->setCurrentRow(i);
            QTest::keyClick(l, Qt::Key_Return);
        });
        w.valitseTeema();
        QCOMPARE(w.sisalto().teema, QStringLiteral("nord"));
        Paaikkuna w2(polku);
        QCOMPARE(w2.sisalto().teema, QStringLiteral("nord"));
        w2.asetaTeema(QStringLiteral("light"));
    }

#ifndef Q_OS_WIN
    void valeGhNayttaaTilan()
    {
        // Vale-gh tulostaa onnistuneen ajon kaikille repoille.
        QTemporaryDir d;
        const QString gh = d.filePath(QStringLiteral("gh"));
        QFile f(gh);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\necho '[{\"status\":\"completed\",\"conclusion\":\"success\",\"displayTitle\":\"ok\","
                "\"headBranch\":\"main\",\"createdAt\":\"2026-12-16T10:00:00Z\",\"url\":\"u\"}]'\n");
        f.close();
        f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);

        Paaikkuna w(d.filePath(QStringLiteral("k.json")));
        w.setGh(gh);
        QSignalSpy spy(w.haku(), &BuildHaku::valmis);
        w.paivitaBuildit();
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), w.sisalto().repot.size(), 10000);
        QCOMPARE(w.buildiLista()->topLevelItem(0)->text(2), QStringLiteral("Passed"));
        QCOMPARE(w.buildiLista()->topLevelItem(0)->text(3), QStringLiteral("ok"));
    }

    void puuttuvaGhKerrotaan()
    {
        QTemporaryDir d;
        Paaikkuna w(d.filePath(QStringLiteral("k.json")));
        w.setGh(d.filePath(QStringLiteral("ei-gh")));
        QSignalSpy spy(w.haku(), &BuildHaku::valmis);
        w.paivitaBuildit();
        QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 1, 10000);
        QCOMPARE(w.buildiLista()->topLevelItem(0)->text(2), QStringLiteral("Error"));
        QVERIFY(w.buildiLista()->topLevelItem(0)->text(3).contains(QStringLiteral("GitHub CLI")));
    }
#endif
};

QTEST_MAIN(Ikkunatestit)
#include "ikkunatestit.moc"
