#include "muokkaus.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

KohdeDialogi::KohdeDialogi(const QString &otsikko, const Kohde &k, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(otsikko);
    m_nimi = new QLineEdit(k.nimi);
    m_kohde = new QLineEdit(k.kohde);
    m_kohde->setPlaceholderText(QStringLiteral("C:\\path\\program.exe, a folder, ms-settings:…, appwiz.cpl"));
    m_kohde->setMinimumWidth(420);
    m_argumentit = new QLineEdit(k.argumentit);
    m_argumentit->setPlaceholderText(QStringLiteral("optional"));

    auto *tiedosto = new QPushButton(QStringLiteral("&File…"));
    auto *kansio = new QPushButton(QStringLiteral("F&older…"));
    connect(tiedosto, &QPushButton::clicked, this, [this] { selaa(false); });
    connect(kansio, &QPushButton::clicked, this, [this] { selaa(true); });
    auto *kohdeRivi = new QHBoxLayout;
    kohdeRivi->addWidget(m_kohde, 1);
    kohdeRivi->addWidget(tiedosto);
    kohdeRivi->addWidget(kansio);

    auto *lomake = new QFormLayout;
    lomake->addRow(QStringLiteral("&Name:"), m_nimi);
    lomake->addRow(QStringLiteral("&Target:"), kohdeRivi);
    lomake->addRow(QStringLiteral("&Arguments:"), m_argumentit);
    auto *vihje = new QLabel(QStringLiteral("Environment variables like %USERPROFILE% are expanded when opened."));
    vihje->setEnabled(false);

    auto *napit = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(napit, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *ok = napit->button(QDialogButtonBox::Ok);
    auto paivita = [this, ok] { ok->setEnabled(!m_kohde->text().trimmed().isEmpty()); };
    connect(m_kohde, &QLineEdit::textChanged, this, paivita);
    paivita();

    auto *l = new QVBoxLayout(this);
    l->addLayout(lomake);
    l->addWidget(vihje);
    l->addWidget(napit);
    (k.kohde.isEmpty() ? m_kohde : m_nimi)->setFocus();
}

void KohdeDialogi::selaa(bool kansio)
{
    const QString alku = QFileInfo(asetukset::laajennaYmparisto(m_kohde->text())).absolutePath();
    const QString valinta = kansio ? QFileDialog::getExistingDirectory(this, QStringLiteral("Choose folder"), alku)
                                   : QFileDialog::getOpenFileName(this, QStringLiteral("Choose file"), alku);
    if (valinta.isEmpty())
        return;
    m_kohde->setText(QDir::toNativeSeparators(valinta));
    if (m_nimi->text().trimmed().isEmpty())
        m_nimi->setText(kansio ? QFileInfo(valinta).fileName() : QFileInfo(valinta).completeBaseName());
}

Kohde KohdeDialogi::kohde() const
{
    Kohde k{m_nimi->text().trimmed(), m_kohde->text().trimmed(), m_argumentit->text().trimmed()};
    if (k.nimi.isEmpty()) {
        const QFileInfo fi(k.kohde);
        k.nimi = fi.completeBaseName().isEmpty() ? k.kohde : fi.completeBaseName();
    }
    return k;
}

RepoDialogi::RepoDialogi(const QString &otsikko, const Repo &r, QWidget *parent) : QDialog(parent)
{
    setWindowTitle(otsikko);
    m_nimi = new QLineEdit(r.nimi);
    m_nimi->setPlaceholderText(QStringLiteral("owner/name"));
    m_nimi->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+")), m_nimi));
    m_nimi->setMinimumWidth(320);
    m_jono = new QLineEdit(r.jono);
    m_jono->setPlaceholderText(QStringLiteral("docs/PALAUTE.md (optional)"));

    auto *lomake = new QFormLayout;
    lomake->addRow(QStringLiteral("&Repository:"), m_nimi);
    lomake->addRow(QStringLiteral("&Queue file:"), m_jono);

    auto *napit = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(napit, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(napit, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *ok = napit->button(QDialogButtonBox::Ok);
    auto paivita = [this, ok] { ok->setEnabled(m_nimi->hasAcceptableInput()); };
    connect(m_nimi, &QLineEdit::textChanged, this, paivita);
    paivita();

    auto *l = new QVBoxLayout(this);
    l->addLayout(lomake);
    l->addWidget(napit);
}

Repo RepoDialogi::repo() const
{
    QString jono = m_jono->text().trimmed();
    jono.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (jono.startsWith(QLatin1Char('/')))
        jono.remove(0, 1);
    return {m_nimi->text().trimmed(), jono};
}
