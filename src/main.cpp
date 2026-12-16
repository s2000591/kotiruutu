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
    // Sama selkeä vaalea ulkoasu kuin Ullakossa, kunnes teemat tulevat.
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QApplication::setPalette(QApplication::style()->standardPalette());

    Paaikkuna w;
    w.show();
    return app.exec();
}
