#include "muistionakyma.h"

#include "muistio.h"

#include <QAction>
#include <QFileInfo>
#include <QFontDatabase>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QTextCursor>
#include <QVBoxLayout>

MuistioNakyma::MuistioNakyma(Muistio *muistio, QWidget *parent) : QWidget(parent), m_muistio(muistio)
{
    m_otsikko = new QLabel;
    m_otsikko->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_lista = new QListWidget;
    m_lista->setContextMenuPolicy(Qt::ActionsContextMenu);
    m_editori = new QPlainTextEdit;
    m_editori->setPlaceholderText(QStringLiteral("Ins in the list: new note"));
    m_editori->setTabChangesFocus(false);
    QFont f = m_editori->font();
    f.setPointSizeF(f.pointSizeF() * 1.05);
    m_editori->setFont(f);

    auto *jako = new QSplitter;
    jako->addWidget(m_lista);
    jako->addWidget(m_editori);
    jako->setStretchFactor(0, 1);
    jako->setStretchFactor(1, 3);
    auto *l = new QVBoxLayout(this);
    l->setContentsMargins(6, 6, 6, 6);
    l->addWidget(m_otsikko);
    l->addWidget(jako, 1);

    auto teko = [this](QWidget *k, const QString &nimi, const QKeySequence &n, auto f) {
        auto *a = new QAction(nimi, k);
        a->setShortcut(n);
        a->setShortcutContext(Qt::WidgetShortcut);
        connect(a, &QAction::triggered, this, f);
        k->addAction(a);
    };
    teko(m_lista, QStringLiteral("New note…"), QKeySequence(Qt::Key_Insert), [this] { uusi(); });
    teko(m_lista, QStringLiteral("Rename…"), QKeySequence(Qt::Key_F2), [this] { nimeaUudelleen(); });
    teko(m_lista, QStringLiteral("Delete"), QKeySequence(Qt::Key_Delete), [this] { poista(); });
    teko(m_lista, QStringLiteral("Edit"), QKeySequence(Qt::Key_Return), [this] { m_editori->setFocus(); });
    teko(m_editori, QStringLiteral("Back to list"), QKeySequence(Qt::Key_Escape), [this] { m_lista->setFocus(); });
    for (QWidget *k : {static_cast<QWidget *>(m_lista), static_cast<QWidget *>(m_editori)})
        teko(k, QStringLiteral("Sync now"), QKeySequence(Qt::CTRL | Qt::Key_S), [this] { m_muistio->synkronoi(); });

    connect(m_lista, &QListWidget::currentRowChanged, this, [this] { naytaValittu(); });
    connect(m_editori, &QPlainTextEdit::textChanged, this, [this] {
        if (!m_lataa && !m_naytetty.isEmpty())
            m_muistio->asetaTeksti(m_naytetty, m_editori->toPlainText());
    });
    connect(m_muistio, &Muistio::muuttui, this, &MuistioNakyma::paivitaLista);
    connect(m_muistio, &Muistio::tila, this, [this](const QString &t, bool v) {
        m_otsikko->setText(QStringLiteral("<b>Notes</b> · %1 · %2").arg(m_muistio->repo().toHtmlEscaped(), t.toHtmlEscaped()));
        if (v)
            emit ilmoitus(t, true);
    });
    m_otsikko->setText(QStringLiteral("<b>Notes</b> · %1").arg(m_muistio->repo().toHtmlEscaped()));
    paivitaLista();
}

QString MuistioNakyma::valittu() const
{
    const QListWidgetItem *it = m_lista->currentItem();
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void MuistioNakyma::kohdista()
{
    m_lista->setFocus();
}

void MuistioNakyma::paivitaLista()
{
    const QString ennen = valittu().isEmpty() ? m_naytetty : valittu();
    m_lista->blockSignals(true);
    m_lista->clear();
    int valinta = -1;
    for (const Muistio::Tiedosto &t : m_muistio->tiedostot()) {
        auto *it = new QListWidgetItem(QFileInfo(t.nimi).completeBaseName() + (t.muokattu ? QStringLiteral(" •") : QString()),
                                       m_lista);
        it->setData(Qt::UserRole, t.nimi);
        it->setToolTip(t.muokattu ? QStringLiteral("%1\nNot yet on GitHub").arg(t.nimi) : t.nimi);
        if (t.nimi == ennen)
            valinta = m_lista->count() - 1;
    }
    m_lista->blockSignals(false);
    if (valinta < 0 && m_lista->count())
        valinta = 0;
    m_lista->setCurrentRow(valinta);
    naytaValittu();
}

void MuistioNakyma::naytaValittu()
{
    const QString nimi = valittu();
    const Muistio::Tiedosto *t = m_muistio->tiedosto(nimi);
    if (nimi == m_naytetty && t && t->teksti == m_editori->toPlainText())
        return;
    // Älä korvaa sitä, mitä käyttäjä kirjoittaa juuri nyt (sama muistiinpano, editori kohdistettuna).
    if (nimi == m_naytetty && m_editori->hasFocus() && t && t->muokattu)
        return;
    m_lataa = true;
    m_naytetty = nimi;
    m_editori->setEnabled(t != nullptr);
    if (t) {
        const int kursori = m_editori->textCursor().position();
        m_editori->setPlainText(t->teksti);
        QTextCursor c = m_editori->textCursor();
        c.setPosition(qMin(kursori, t->teksti.size()));
        m_editori->setTextCursor(c);
    } else {
        m_editori->clear();
    }
    m_lataa = false;
}

void MuistioNakyma::uusi()
{
    bool ok = false;
    const QString nimi = QInputDialog::getText(this, QStringLiteral("New note"), QStringLiteral("Name:"),
                                               QLineEdit::Normal, QString(), &ok);
    if (!ok || nimi.trimmed().isEmpty())
        return;
    QString virhe;
    if (!m_muistio->uusi(nimi, &virhe)) {
        emit ilmoitus(virhe, true);
        return;
    }
    const QString n = Muistio::normalisoiNimi(nimi);
    for (int i = 0; i < m_lista->count(); ++i)
        if (m_lista->item(i)->data(Qt::UserRole).toString() == n)
            m_lista->setCurrentRow(i);
    m_editori->setFocus();
}

void MuistioNakyma::nimeaUudelleen()
{
    const QString vanha = valittu();
    if (vanha.isEmpty())
        return;
    bool ok = false;
    const QString nimi = QInputDialog::getText(this, QStringLiteral("Rename note"), QStringLiteral("Name:"),
                                               QLineEdit::Normal, QFileInfo(vanha).completeBaseName(), &ok);
    if (!ok || nimi.trimmed().isEmpty() || Muistio::normalisoiNimi(nimi) == vanha)
        return;
    QString virhe;
    if (!m_muistio->nimeaUudelleen(vanha, nimi, &virhe))
        emit ilmoitus(virhe, true);
}

void MuistioNakyma::poista(bool kysy)
{
    const QString nimi = valittu();
    if (nimi.isEmpty())
        return;
    if (kysy
        && QMessageBox::question(this, QStringLiteral("Delete note"),
                                 QStringLiteral("Delete \"%1\"?\nIt is removed from GitHub too (the old version stays in "
                                                "the repository history).")
                                     .arg(nimi))
               != QMessageBox::Yes)
        return;
    m_naytetty.clear();
    m_muistio->poista(nimi);
}
