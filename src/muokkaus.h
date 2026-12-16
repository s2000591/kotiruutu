#pragma once

#include "asetukset.h"

#include <QDialog>

class QLineEdit;

// Ohjelman tai linkin muokkaus (Ins / F2).
class KohdeDialogi : public QDialog
{
    Q_OBJECT
public:
    KohdeDialogi(const QString &otsikko, const Kohde &k, QWidget *parent = nullptr);
    Kohde kohde() const;

private:
    void selaa(bool kansio);
    QLineEdit *m_nimi;
    QLineEdit *m_kohde;
    QLineEdit *m_argumentit;
};

// Repon muokkaus Builds-osiossa.
class RepoDialogi : public QDialog
{
    Q_OBJECT
public:
    RepoDialogi(const QString &otsikko, const Repo &r, QWidget *parent = nullptr);
    Repo repo() const;

private:
    QLineEdit *m_nimi;
    QLineEdit *m_jono;
};
