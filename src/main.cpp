#include "paaikkuna.h"
#include "versio.h"

#include <QApplication>
#include <QStyle>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Attic Workshop"));
    QApplication::setApplicationName(QStringLiteral("Kotiruutu"));
    QApplication::setApplicationVersion(QStringLiteral(KOTIRUUTU_VERSIO));
    // Fusion kaikkialla; paletti tulee teemasta (Paaikkuna lukee asetukset ja kutsuu teemat::kayta).
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    Paaikkuna w;
    w.show();
    return app.exec();
}
