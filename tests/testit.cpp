// Ytimen testit: asetustiedosto, käynnistyskohteiden lajit, gh-vastauksen jäsennys.
#include "asetukset.h"
#include "buildit.h"
#include "kaynnistys.h"
#include "teemat.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class Testit : public QObject
{
    Q_OBJECT
private slots:
    void tallennusJaLuku()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("a/kotiruutu.json"));
        Sisalto s;
        s.ohjelmat = {{QStringLiteral("Vihko"), QStringLiteral("C:\\dev\\vihko\\Vihko.exe"), {}}};
        s.linkit = {{QStringLiteral("Env"), QStringLiteral("rundll32.exe"), QStringLiteral("sysdm.cpl,EditEnvironmentVariables")}};
        s.repot = {{QStringLiteral("s2000591/pum"), QStringLiteral("docs/PALAUTE.md")}, {QStringLiteral("s2000591/vihko"), {}}};
        s.builditPaalla = false;
        QVERIFY(asetukset::kirjoita(polku, s));
        bool ok = false;
        const Sisalto l = asetukset::lue(polku, &ok);
        QVERIFY(ok);
        QCOMPARE(l.ohjelmat, s.ohjelmat);
        QCOMPARE(l.linkit, s.linkit);
        QCOMPARE(l.repot, s.repot);
        QCOMPARE(l.builditPaalla, false);
        QCOMPARE(l.teema, QStringLiteral("light"));  // oletus
    }

    void teemaTallentuu()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("t.json"));
        Sisalto s;
        s.teema = QStringLiteral("dark");
        QVERIFY(asetukset::kirjoita(polku, s));
        QCOMPARE(asetukset::lue(polku).teema, QStringLiteral("dark"));
        QCOMPARE(teemat::normalisoi(QStringLiteral("outo")), QStringLiteral("light"));
        QCOMPARE(teemat::seuraava(QStringLiteral("light")), QStringLiteral("dark"));
        QCOMPARE(teemat::seuraava(QStringLiteral("dark")), QStringLiteral("system"));
        QCOMPARE(teemat::seuraava(QStringLiteral("system")), QStringLiteral("light"));
    }

    void puuttuvaTiedostoAntaaOletukset()
    {
        QTemporaryDir d;
        bool ok = false;
        const Sisalto s = asetukset::lue(d.filePath(QStringLiteral("ei.json")), &ok);
        QVERIFY(ok);
        QVERIFY(!s.linkit.isEmpty());
        QCOMPARE(s.linkit.first().kohde, QStringLiteral("ms-settings:appsfeatures"));
        QVERIFY(s.builditPaalla);
    }

    void rikkinainenTiedostoIlmoitetaan()
    {
        QTemporaryDir d;
        const QString polku = d.filePath(QStringLiteral("k.json"));
        QFile f(polku);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{ \"apps\": [ ");
        f.close();
        bool ok = true;
        QString virhe;
        asetukset::lue(polku, &ok, &virhe);
        QVERIFY(!ok);
        QVERIFY(!virhe.isEmpty());
    }

    void ymparistomuuttujat()
    {
        qputenv("KOTIRUUTU_TESTI", "C:\\Users\\k");
        QCOMPARE(asetukset::laajennaYmparisto(QStringLiteral("%KOTIRUUTU_TESTI%\\Downloads")),
                 QStringLiteral("C:\\Users\\k\\Downloads"));
        QCOMPARE(asetukset::laajennaYmparisto(QStringLiteral("%EI_OLE_OLEMASSA_X%\\a")),
                 QStringLiteral("%EI_OLE_OLEMASSA_X%\\a"));
        QCOMPARE(asetukset::laajennaYmparisto(QStringLiteral("100% varma")), QStringLiteral("100% varma"));
    }

    void argumentit()
    {
        QCOMPARE(asetukset::jaaArgumentit(QStringLiteral("a \"b c\"  d")),
                 (QStringList{QStringLiteral("a"), QStringLiteral("b c"), QStringLiteral("d")}));
        QCOMPARE(asetukset::jaaArgumentit(QStringLiteral("\"\"")), QStringList{QString()});
        QVERIFY(asetukset::jaaArgumentit(QStringLiteral("   ")).isEmpty());
    }

    void lajit()
    {
        using kaynnistys::Laji;
        QCOMPARE(kaynnistys::laji(QStringLiteral("ms-settings:appsfeatures")), Laji::Asetussivu);
        QCOMPARE(kaynnistys::laji(QStringLiteral("appwiz.cpl")), Laji::Ohjauspaneeli);
        QCOMPARE(kaynnistys::laji(QStringLiteral("devmgmt.msc")), Laji::Konsoli);
        QCOMPARE(kaynnistys::laji(QStringLiteral("C:\\dev\\vihko\\Vihko.exe")), Laji::Ohjelma);
        QCOMPARE(kaynnistys::laji(QStringLiteral("C:\\Users\\k\\Desktop\\Lipasto.lnk")), Laji::Pikakuvake);
        QCOMPARE(kaynnistys::laji(QStringLiteral("https://github.com")), Laji::Osoite);
        QCOMPARE(kaynnistys::laji(QStringLiteral("C:\\dev")), Laji::Kansio);
        QCOMPARE(kaynnistys::laji(QStringLiteral("%TEMP%")), Laji::Kansio);
    }

    void loytyy()
    {
        QVERIFY(kaynnistys::loytyy(QStringLiteral("ms-settings:appsfeatures")));
        QVERIFY(kaynnistys::loytyy(QStringLiteral("appwiz.cpl")));
        QVERIFY(!kaynnistys::loytyy(QStringLiteral("Z:\\ei\\ole\\olemassa.exe")));
        QVERIFY(!kaynnistys::loytyy(QString()));
        QTemporaryDir d;
        QVERIFY(kaynnistys::loytyy(d.path()));
    }

    void ghOnnistunut()
    {
        const QByteArray j = R"([{"status":"completed","conclusion":"success","displayTitle":"v0.48.0\nlisää",
            "headBranch":"main","workflowName":"Build","createdAt":"2026-12-16T10:00:00Z",
            "url":"https://github.com/s2000591/pum/actions/runs/1"}])";
        const BuildTila t = buildit::jasenna(j);
        QCOMPARE(t.tila, BuildTila::Tila::Onnistui);
        QCOMPARE(t.otsikko, QStringLiteral("v0.48.0"));  // vain ensimmäinen rivi
        QCOMPARE(t.haara, QStringLiteral("main"));
        QCOMPARE(t.osoite, QStringLiteral("https://github.com/s2000591/pum/actions/runs/1"));
        QVERIFY(t.aika.isValid());
    }

    void ghTilat()
    {
        auto tila = [](const char *status, const char *conclusion) {
            return buildit::jasenna(QStringLiteral("[{\"status\":\"%1\",\"conclusion\":\"%2\"}]")
                                        .arg(QLatin1String(status), QLatin1String(conclusion))
                                        .toUtf8())
                .tila;
        };
        QCOMPARE(tila("completed", "failure"), BuildTila::Tila::Epaonnistui);
        QCOMPARE(tila("completed", "timed_out"), BuildTila::Tila::Epaonnistui);
        QCOMPARE(tila("completed", "cancelled"), BuildTila::Tila::Peruttu);
        QCOMPARE(tila("in_progress", ""), BuildTila::Tila::Kaynnissa);
        QCOMPARE(tila("queued", ""), BuildTila::Tila::Jonossa);
        QCOMPARE(buildit::jasenna("[]").tila, BuildTila::Tila::EiAjoja);
        QCOMPARE(buildit::jasenna("not json").tila, BuildTila::Tila::Virhe);
    }

    void ika()
    {
        const QDateTime nyt = QDateTime::fromString(QStringLiteral("2026-12-16T12:00:00Z"), Qt::ISODate);
        QCOMPARE(buildit::ika(nyt.addSecs(-30), nyt), QStringLiteral("just now"));
        QCOMPARE(buildit::ika(nyt.addSecs(-5 * 60), nyt), QStringLiteral("5 min ago"));
        QCOMPARE(buildit::ika(nyt.addSecs(-3 * 3600), nyt), QStringLiteral("3 h ago"));
        QCOMPARE(buildit::ika(nyt.addDays(-2), nyt), QStringLiteral("2 d ago"));
        QCOMPARE(buildit::ika(QDateTime(), nyt), QString());
    }
};

QTEST_GUILESS_MAIN(Testit)
#include "testit.moc"
