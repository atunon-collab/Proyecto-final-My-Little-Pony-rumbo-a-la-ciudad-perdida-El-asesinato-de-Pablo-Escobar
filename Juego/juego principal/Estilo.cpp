#include "Estilo.h"
#include "ErrorJuego.h"
#include <QFontDatabase>

static QString familia = "Verdana";

void cargarFuente()
{
    int id = QFontDatabase::addApplicationFont(":/fuentes/PixelifySans.ttf");
    if (id < 0) {
        throw ErrorJuego("No se pudo cargar la fuente del juego");
    }
    familia = QFontDatabase::applicationFontFamilies(id).at(0);
}

QFont fuenteTexto(int pixeles)
{
    QFont fuente(familia);
    fuente.setPixelSize(pixeles);
    fuente.setWeight(QFont::DemiBold);
    // Sin ligaduras porque en esta fuente fi parece una A
    fuente.setStyleStrategy(QFont::PreferNoShaping);
    return fuente;
}
