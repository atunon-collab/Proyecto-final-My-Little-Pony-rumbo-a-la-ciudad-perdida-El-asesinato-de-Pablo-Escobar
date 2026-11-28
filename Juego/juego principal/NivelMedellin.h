#ifndef NIVELMEDELLIN_H
#define NIVELMEDELLIN_H

#include "Nivel.h"
#include "TiposAgente.h"
#include <vector>

class Twilight;
class Relojero;
class Techo;
class Prueba;
class Portal;
class AnomaliaTemporal;
class Proyectil;

struct AnomaliaDePrueba
{
    AnomaliaTemporal* anomalia;
    int prueba;
};

// Nivel 1 en los tejados de Medellin
class NivelMedellin : public Nivel
{
public:
    NivelMedellin(Juego* juego, MemoriaRelojero* memoria);

    void actualizar(double dt);
    void teclaPresionada(int tecla);

private:
    Twilight* twilight;
    Relojero* relojero;
    Portal* portal;
    std::vector<Techo*> techos;
    std::vector<Prueba*> pruebas;
    std::vector<Proyectil*> granadas;
    std::vector<AnomaliaDePrueba> anomalias;
    std::vector<bool> recogida;
    std::vector<int> porAnalizar;
    int recogidas;
    double tiempoRestante;
    QPointF ultimoSeguro;
    bool entroPortal;
    double granadaPendiente;
    QPointF objetivoPendiente;
    double tiempoAyuda;
    int hudSegundos;
    int hudRecogidas;
    int hudPorAnalizar;

    QGraphicsTextItem* textoTiempo;
    QGraphicsTextItem* textoPruebas;
    QGraphicsTextItem* textoAyuda;
    QGraphicsTextItem* textoAnalizar;
    QGraphicsRectItem* barraMagia;

    void cargar(MemoriaRelojero* memoria);
    void moverTwilight(double dt);
    void teletransportar(QPointF direccion);
    void revisarColisiones(double dt);
    void terminarAnalisis();
    bool sobreTecho(Entidad* entidad) const;
    bool posicionValidaRelojero(QPointF posicion) const;
    void crearAnomalia(int indicePrueba);
    void lanzarGranada(QPointF objetivo);
    void actualizarRelojero(double dt);
    void ejecutarAccion(Accion accion);
    void teletransportarRelojero();
    void actualizarHud();
};

#endif
