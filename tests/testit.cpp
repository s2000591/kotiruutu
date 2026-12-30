// Ytimen testit: asetustiedosto, käynnistyskohteiden lajit, gh-vastauksen jäsennys.
#include "asetukset.h"
#include "buildit.h"
#include "kaynnistys.h"
#include "teemat.h"

#include <QSet>
#include "muistio.h"
#include "paivitykset.h"
#include "lataukset.h"
#include "pikahaku.h"

#include <QDir>
#include <QSignalSpy>

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#ifndef Q_OS_WIN
namespace {
    struct Vale
    {
        QTemporaryDir eta, paikka;
        QString gh;
        Vale()
        {
            gh = QFINDTESTDATA("vale_gh.py");
            qputenv("VALE_GH_DIR", eta.path().toLocal8Bit());
        }
        void kirjoita(const QString &nimi, const QByteArray &teksti)
        {
            QFile f(eta.filePath(nimi));
            f.open(QIODevice::WriteOnly);
            f.write(teksti);
        }
        QByteArray lue(const QString &nimi)
        {
            QFile f(eta.filePath(nimi));
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        }
    };

void alusta(Muistio &m, Vale &v)
    {
        m.setGh(v.gh);
        m.setKansio(v.paikka.path());
        m.setViive(60000);  // testit synkronoivat itse
        m.lataaValimuisti();
    }

bool synkronoi(Muistio &m)
    {
        QSignalSpy spy(&m, &Muistio::synkronoitu);
        m.synkronoi();
        return spy.wait(10000) || spy.count() > 0;
    }

} // namespace
#endif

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
        QCOMPARE(teemat::seuraava(QStringLiteral("nord")), QStringLiteral("light"));  // muut teemat -> Light
        QCOMPARE(teemat::normalisoi(QStringLiteral(" Nord ")), QStringLiteral("nord"));
        QCOMPARE(teemat::naytettavaNimi(QStringLiteral("amber")), QStringLiteral("Amber (VT220)"));
    }

    void teematLuettavia()
    {
        // Teemamoottori v0.4.0: jokainen teema luettava (WCAG: teksti 4.5:1, tilavärit 3:1).
        QSet<QString> idt;
        for (const teemat::Teema &t : teemat::kaikki()) {
            QVERIFY2(!idt.contains(t.id), qPrintable(t.id));
            idt.insert(t.id);
            QCOMPARE(teemat::normalisoi(t.id), t.id);
            QVERIFY(t.roolit.isEmpty() || t.roolit.size() == 5);
            const auto tarkista = [&](const QColor &a, const QColor &b, double min, const char *mika) {
                const double k = teemat::kontrasti(a, b);
                QVERIFY2(k >= min, qPrintable(QStringLiteral("%1 %2: %3").arg(t.id, QLatin1String(mika)).arg(k, 0, 'f', 2)));
            };
            tarkista(t.teksti, t.pohja, 4.5, "text/base");
            tarkista(t.teksti, t.tausta, 4.5, "text/window");
            for (auto r : {teemat::Rooli::Onnistui, teemat::Rooli::Virhe, teemat::Rooli::Kaynnissa,
                           teemat::Rooli::Paivitys, teemat::Rooli::Linkki})
                tarkista(teemat::rooliVari(t, r), t.pohja, 3.0, "role/base");
            tarkista(teemat::rooliVari(t, teemat::Rooli::Virhe), t.tausta, 3.0, "error/window");
            const QPalette p = teemat::paletti(t);
            tarkista(p.color(QPalette::HighlightedText), p.color(QPalette::Highlight), 3.0, "selection");
            QCOMPARE(t.tumma, t.pohja.lightness() < 128);
        }
        QVERIFY(idt.contains(QStringLiteral("light")) && idt.contains(QStringLiteral("dark")));
        QCOMPARE(teemat::haeTeema(QStringLiteral("outo")).id, QStringLiteral("light"));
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

    void viimeisetRepot()
    {
        const QByteArray j = R"([{"nameWithOwner":"o/vanha","pushedAt":"2026-12-01T10:00:00Z"},
            {"nameWithOwner":"o/a","pushedAt":"2026-12-28T10:00:00Z"},
            {"nameWithOwner":"o/b","pushedAt":"2026-12-30T10:00:00Z"}])";
        const QDateTime alku = QDateTime::fromString(QStringLiteral("2026-12-16T10:00:00Z"), Qt::ISODate);
        bool ok = false;
        QCOMPARE(buildit::viimeisetRepot(j, alku, &ok), (QStringList{QStringLiteral("o/b"), QStringLiteral("o/a")}));
        QVERIFY(ok);
        QVERIFY(buildit::viimeisetRepot("not json", alku, &ok).isEmpty());
        QVERIFY(!ok);
    }

    void hakujonoVastaaJokaiseen()
    {
        // Enemmän hakuja kuin rinnakkaisia paikkoja: jokaisesta täsmälleen yksi vastaus.
        BuildHaku h;
        h.setGh(QStringLiteral("ei-gh-testeissa"));
        QSignalSpy spy(&h, &BuildHaku::valmis);
        const int n = BuildHaku::Rinnakkain * 3 + 1;
        for (int i = 0; i < n; ++i)
            h.hae(QString::number(i));
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), n, 10000);
        QTest::qWait(50);
        QCOMPARE(spy.count(), n);
    }

    void loimenPaivitys()
    {
        using namespace paivitykset;
        QCOMPARE(ohjelmanLahde(QStringLiteral("C:\\dev\\loimi\\Loimi.exe")).tyonkulku, QStringLiteral("Loimi Windows"));
        QCOMPARE(reponLahde(QStringLiteral("s2000591/vihko")).tyonkulku, QStringLiteral("Build"));
        QTemporaryDir d;
        QVERIFY(paikallinenSkripti(QStringLiteral("s2000591/loimi"), d.path()).isEmpty());
        QFile f(d.filePath(QStringLiteral("hae-loimi.bat")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        QCOMPARE(paikallinenSkripti(QStringLiteral("s2000591/loimi"), d.path()), f.fileName());
    }

    void paivitystenLahteet()
    {
        using namespace paivitykset;
        QCOMPARE(ohjelmanLahde(QStringLiteral("C:\\dev\\vihko\\Vihko.exe")).repo, QStringLiteral("s2000591/vihko"));
        QCOMPARE(ohjelmanLahde(QStringLiteral("C:\\dev\\vihko\\Vihko.exe")).skripti, QStringLiteral("scripts/hae-vihko.ps1"));
        QCOMPARE(ohjelmanLahde(QStringLiteral("C:\\dev\\lipasto\\Lipasto.exe")).repo, QStringLiteral("s2000591/photos"));
        QCOMPARE(ohjelmanLahde(QStringLiteral("C:\\dev\\lipasto\\Lipasto.exe")).skripti, QStringLiteral("scripts/hae-lipasto.ps1"));
        QVERIFY(!ohjelmanLahde(QStringLiteral("C:\\Program Files\\Renoise\\Renoise.exe")).kelpaa());
        QVERIFY(!ohjelmanLahde(QStringLiteral("C:\\dev\\a\\b\\c.exe")).kelpaa());
        QCOMPARE(reponLahde(QStringLiteral("s2000591/photos")).skripti, QStringLiteral("scripts/hae-lipasto.ps1"));
        QCOMPARE(reponLahde(QStringLiteral("s2000591/kotiruutu")).skripti, QStringLiteral("scripts/hae-kotiruutu.ps1"));
        const QDateTime exe = QDateTime::fromString(QStringLiteral("2026-12-16T10:05:00Z"), Qt::ISODate);
        QCOMPARE(vertaa(exe, exe.addSecs(-300)), Tila::AjanTasalla);  // oma build alkoi ennen exeä
        QCOMPARE(vertaa(exe, exe.addSecs(3600)), Tila::Uudempi);
        QCOMPARE(vertaa(QDateTime(), exe), Tila::EiAsennettu);
        QCOMPARE(vertaa(exe, QDateTime()), Tila::Tuntematon);
    }

    void muistionNimet()
    {
        QCOMPARE(Muistio::normalisoiNimi(QStringLiteral(" Save dialog ")), QStringLiteral("Save dialog.md"));
        QCOMPARE(Muistio::normalisoiNimi(QStringLiteral("a/b:c")), QStringLiteral("a-b-c.md"));
        QCOMPARE(Muistio::normalisoiNimi(QStringLiteral("muistiot.txt")), QStringLiteral("muistiot.txt"));
        QCOMPARE(Muistio::normalisoiNimi(QStringLiteral(".piilo")), QStringLiteral("piilo.md"));
        QVERIFY(!Muistio::kelpaaNimeksi(QStringLiteral("   ")));
        const QDateTime t = QDateTime::fromString(QStringLiteral("2026-12-16T20:55:00"), Qt::ISODate);
        QCOMPARE(Muistio::ristiriitaNimi(QStringLiteral("Lista.md"), t), QStringLiteral("Lista (conflict 2026-12-16 2055).md"));
    }

#ifndef Q_OS_WIN
    void muistioTyhjaanRepoon()
    {
        Vale v;
        QFile(v.eta.filePath(QStringLiteral(".empty"))).open(QIODevice::WriteOnly);
        Muistio m;
        alusta(m, v);
        QVERIFY(m.uusi(QStringLiteral("Save dialog")));
        m.asetaTeksti(QStringLiteral("Save dialog.md"), QStringLiteral("Alt+D: osoiterivi"));
        QVERIFY(synkronoi(m));
        QCOMPARE(v.lue(QStringLiteral("Save dialog.md")), QByteArray("Alt+D: osoiterivi"));
        QVERIFY(!m.tiedosto(QStringLiteral("Save dialog.md"))->muokattu);
    }

    void muistioHakeeClaudenMuutokset()
    {
        Vale v;
        v.kirjoita(QStringLiteral("Ideat.md"), "eka");
        Muistio m;
        alusta(m, v);
        QVERIFY(synkronoi(m));
        QCOMPARE(m.tiedosto(QStringLiteral("Ideat.md"))->teksti, QStringLiteral("eka"));
        v.kirjoita(QStringLiteral("Ideat.md"), "eka\ntoka äö");  // Claude muokkaa repossa
        v.kirjoita(QStringLiteral("Uusi.md"), "uusi");
        QVERIFY(synkronoi(m));
        QCOMPARE(m.tiedosto(QStringLiteral("Ideat.md"))->teksti, QStringLiteral("eka\ntoka äö"));
        QCOMPARE(m.tiedosto(QStringLiteral("Uusi.md"))->teksti, QStringLiteral("uusi"));
        // Välimuisti: toimii ilman verkkoa seuraavalla käynnistyksellä.
        Muistio m2;
        m2.setKansio(v.paikka.path());
        m2.lataaValimuisti();
        QCOMPARE(m2.tiedostot().size(), 2);
        QCOMPARE(m2.tiedosto(QStringLiteral("Ideat.md"))->teksti, QStringLiteral("eka\ntoka äö"));
    }

    void muistioRistiriitaEiKadota()
    {
        Vale v;
        v.kirjoita(QStringLiteral("Lista.md"), "alku");
        Muistio m;
        alusta(m, v);
        QVERIFY(synkronoi(m));
        m.asetaTeksti(QStringLiteral("Lista.md"), QStringLiteral("oma muutos"));
        v.kirjoita(QStringLiteral("Lista.md"), "etä muutos");
        QVERIFY(synkronoi(m));
        QCOMPARE(m.tiedosto(QStringLiteral("Lista.md"))->teksti, QStringLiteral("etä muutos"));
        QString kopio;
        for (const auto &t : m.tiedostot())
            if (t.nimi.contains(QStringLiteral("conflict")))
                kopio = t.nimi;
        QVERIFY(!kopio.isEmpty());
        QCOMPARE(v.lue(kopio), QByteArray("oma muutos"));
    }

    void muistioPoistoJaNimenvaihto()
    {
        Vale v;
        v.kirjoita(QStringLiteral("Vanha.md"), "teksti");
        v.kirjoita(QStringLiteral("Pois.md"), "x");
        Muistio m;
        alusta(m, v);
        QVERIFY(synkronoi(m));
        m.poista(QStringLiteral("Pois.md"));
        QVERIFY(m.nimeaUudelleen(QStringLiteral("Vanha.md"), QStringLiteral("Uusi nimi")));
        QVERIFY(synkronoi(m));
        QVERIFY(!QFile::exists(v.eta.filePath(QStringLiteral("Pois.md"))));
        QVERIFY(!QFile::exists(v.eta.filePath(QStringLiteral("Vanha.md"))));
        QCOMPARE(v.lue(QStringLiteral("Uusi nimi.md")), QByteArray("teksti"));
        // Seuraava kierros ei tuo poistettuja takaisin.
        QVERIFY(synkronoi(m));
        QCOMPARE(m.tiedostot().size(), 1);
    }

    void muistioPuuttuvaRepo()
    {
        Vale v;
        Muistio m;
        alusta(m, v);
        m.setGh(QStringLiteral("/ei/ole/gh"));
        QSignalSpy tila(&m, &Muistio::tila);
        QVERIFY(synkronoi(m));
        bool virhe = false;
        for (const auto &a : tila)
            virhe |= a.at(1).toBool();
        QVERIFY(virhe);
    }
#endif

    void ika()
    {
        const QDateTime nyt = QDateTime::fromString(QStringLiteral("2026-12-16T12:00:00Z"), Qt::ISODate);
        QCOMPARE(buildit::ika(nyt.addSecs(-30), nyt), QStringLiteral("just now"));
        QCOMPARE(buildit::ika(nyt.addSecs(-5 * 60), nyt), QStringLiteral("5 min ago"));
        QCOMPARE(buildit::ika(nyt.addSecs(-3 * 3600), nyt), QStringLiteral("3 h ago"));
        QCOMPARE(buildit::ika(nyt.addDays(-2), nyt), QStringLiteral("2 d ago"));
        QCOMPARE(buildit::ika(QDateTime(), nyt), QString());
    }

    void pikahakuOsuu()
    {
        QVERIFY(pikahaku::osuu(QStringLiteral("Pum Mini C:/dev/pum/PumMini.exe"), QStringLiteral("pum mi")));
        QVERIFY(pikahaku::osuu(QStringLiteral("Pum Mini"), QStringLiteral("  MINI   pum ")));
        QVERIFY(!pikahaku::osuu(QStringLiteral("Pum Mini"), QStringLiteral("pum maxi")));
        QVERIFY(pikahaku::osuu(QStringLiteral("mikä tahansa"), QString()));   // tyhjä haku näyttää kaiken
        QVERIFY(pikahaku::osuu(QStringLiteral("Äänitys"), QStringLiteral("ääni")));
        Sisalto s;
        QVERIFY(!s.pikahakuPaalla);
    }

    void latauksetLaskuri()
    {
        QTemporaryDir d;
        const QDateTime nyt = QDateTime::currentDateTime();
        auto tee = [&](const QString &nimi, int paiviaSitten) {
            QFile f(d.filePath(nimi));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("x");
            f.close();
            QVERIFY(f.open(QIODevice::ReadWrite));
            QVERIFY(f.setFileTime(nyt.addDays(-paiviaSitten), QFileDevice::FileModificationTime));
        };
        QCOMPARE(lataukset::teksti(lataukset::laske(d.path(), nyt)), QStringLiteral("Downloads: empty"));
        tee(QStringLiteral("vanha.zip"), 30);
        QCOMPARE(lataukset::teksti(lataukset::laske(d.path(), nyt)), QStringLiteral("Downloads: 1 item"));
        tee(QStringLiteral("uusi.exe"), 0);
        tee(QStringLiteral("kesken.crdownload"), 0);
        tee(QStringLiteral("desktop.ini"), 0);
        QVERIFY(QDir(d.path()).mkdir(QStringLiteral("kansio")));
        const lataukset::Tila t = lataukset::laske(d.path(), nyt);
        QVERIFY(t.loytyy);
        QCOMPARE(t.kohteita, 4);   // desktop.ini ei kuulu
        QCOMPARE(t.kesken, 1);
        QCOMPARE(t.tanaan, 3);     // uusi.exe, kesken ja juuri luotu kansio
        QCOMPARE(lataukset::teksti(t), QStringLiteral("Downloads: 4 items · 3 new today · 1 unfinished"));
        QCOMPARE(lataukset::teksti(lataukset::laske(d.filePath(QStringLiteral("eiole")), nyt)),
                 QStringLiteral("Downloads: folder not found"));
        // Asetukset: moduuli oletuksena pois, kansio ja tila säilyvät.
        Sisalto s;
        QVERIFY(!s.latauksetPaalla);
        s.latauksetPaalla = true;
        s.latauskansio = QStringLiteral("D:/Lataukset");
        const QString polku = d.filePath(QStringLiteral("k.json"));
        QVERIFY(asetukset::kirjoita(polku, s));
        const Sisalto l = asetukset::lue(polku);
        QVERIFY(l.latauksetPaalla);
        QCOMPARE(l.latauskansio, QStringLiteral("D:/Lataukset"));
    }
};

QTEST_GUILESS_MAIN(Testit)
#include "testit.moc"
