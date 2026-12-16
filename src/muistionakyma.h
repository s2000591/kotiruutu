#pragma once

#include <QWidget>

class Muistio;
class QLabel;
class QListWidget;
class QPlainTextEdit;

// Notes-välilehti: muistiinpanot vasemmalla, teksti oikealla. Tallentuu kirjoittaessa
// (paikallisesti heti, GitHubiin muutaman sekunnin päästä).
class MuistioNakyma : public QWidget
{
    Q_OBJECT
public:
    explicit MuistioNakyma(Muistio *muistio, QWidget *parent = nullptr);
    QListWidget *lista() const { return m_lista; }
    QPlainTextEdit *editori() const { return m_editori; }
    QString valittu() const;
    void kohdista();  // Ctrl+4

    void uusi();
    void nimeaUudelleen();
    void poista(bool kysy = true);

signals:
    void ilmoitus(const QString &teksti, bool virhe);

private:
    void paivitaLista();
    void naytaValittu();

    Muistio *m_muistio;
    QLabel *m_otsikko;
    QListWidget *m_lista;
    QPlainTextEdit *m_editori;
    QString m_naytetty;  // nimi, jonka teksti on editorissa
    bool m_lataa = false;
};
