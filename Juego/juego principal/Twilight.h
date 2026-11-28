#ifndef TWILIGHT_H
#define TWILIGHT_H

#include "Personaje.h"
#include "Configuracion.h"

// Protagonista del nivel de Medellin vista desde arriba
class Twilight : public Personaje
{
public:
    Twilight(const Configuracion& config);

    void actualizar(double dt);
    void saltar();
    bool estaEnElAire() const { return altura > 0; }
    bool puedeTeletransportarse() const;
    void teletransportar(QPointF destino);
    bool estaTeletransportando() const { return teleport > 0; }
    bool congelar(double segundos);

    double magia;
    double esperaTeleport;
    double analizando;
    double congelada;

private:
    double esperaTeleportMax;
    double teleport;
    QPointF destinoTeleport;
    double inmuneCongelar;
    double vz;
};

#endif
