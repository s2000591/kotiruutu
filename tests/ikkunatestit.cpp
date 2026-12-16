// Ikkunan testit: näppäimistö, tallennus, Builds-moduuli ja gh:n vastaus (vale-gh).
#include "paaikkuna.h"

#include <QApplication>
#include <QTabWidget>
#include "muistio.h"
#include "muistionakyma.h"

#include <QDialog>
#include <QFile>
#include <QTimer>
#include <QListWidget>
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
            w.haku()->setGh(QStringLiteral("ei-gh-testeissa"));  // ei oikeita verkkohakuja
            w.paivitysHaku()->setGh(QStringLiteral("ei-gh-testeissa"));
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
        w.haku()->setGh(QStringLiteral("ei-gh-testeissa"));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.asetaBuilditPaalle(false);
        QVERIFY(!w.buildiLista()->isVisible());
        Paaikkuna w2(polku);
        QVERIFY(!w2.sisalto().builditPaalla);
        w.asetaBuilditPaalle(true);
        QVERIFY(w.buildiLista()->isVisible());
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
        w.haku()->setGh(gh);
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
        w.haku()->setGh(d.filePath(QStringLiteral("ei-gh")));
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
