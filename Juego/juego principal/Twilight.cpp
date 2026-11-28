#include "Twilight.h"
#include <algorithm>

const double GRAVEDAD_SALTO = 1500;
const double VELOCIDAD_SALTO = 520;
// Twilight se deshace en luz en 10 cuadros y vuelve a aparecer en 8
const double TIEMPO_DESAPARECER = 10 * DURACION_CUADRO;
const double TIEMPO_APARECER = 8 * DURACION_CUADRO;

Twilight::Twilight(const Configuracion& config)
    : Personaje(3, 210), magia(100), esperaTeleport(0), analizando(0), congelada(0),
      esperaTeleportMax(config.esperaTeleport), teleport(0), inmuneCongelar(0), vz(0)
{
    agregarAnimacion("quieta", "twilight_quieta");
    agregarAnimacion("trote", "twilight_trote");
    agregarAnimacion("galope", "twilight_galope");
    agregarAnimacion("teleport", "twilight_teleport", false);
    agregarAnimacion("magia", "twilight_magia");
    agregarAnimacion("leer", "twilight_leer");
    // De la tira de 60 cuadros solo sirven los 10 ultimos donde se ve el destello
    Animacion& desaparecer = animaciones["teleport"];
    desaparecer.derecha.erase(desaparecer.derecha.begin(), desaparecer.derecha.end() - 10);
    desaparecer.izquierda.erase(desaparecer.izquierda.begin(), desaparecer.izquierda.end() - 10);
    // Para aparecer se pasan al reves los primeros 8 porque los ultimos casi no se ven
    Animacion aparecer = desaparecer;
    aparecer.derecha.resize(8);
    aparecer.izquierda.resize(8);
    std::reverse(aparecer.derecha.begin(), aparecer.derecha.end());
    std::reverse(aparecer.izquierda.begin(), aparecer.izquierda.end());
    animaciones["aparecer"] = aparecer;
    definirCaja(34, 18, true);
}

void Twilight::saltar()
{
    if (altura <= 0 && congelada <= 0) {
        vz = VELOCIDAD_SALTO;
        analizando = 0;
    }
}

void Twilight::actualizar(double dt)
{
    actualizarParpadeo(dt);
    if (esperaTeleport > 0) {
        esperaTeleport -= dt;
    }
    if (teleport > 0) {
        // Cambia de lugar justo cuando ya no se ve
        if (teleport > TIEMPO_APARECER && teleport - dt <= TIEMPO_APARECER) {
            setPos(destinoTeleport);
        }
        teleport -= dt;
    }
    if (congelada > 0) {
        congelada -= dt;
    }
    if (inmuneCongelar > 0) {
        inmuneCongelar -= dt;
    }
    magia += 3 * dt;
    if (magia > 100) {
        magia = 100;
    }

    if (altura > 0 || vz > 0) {
        // vz = vz - g*dt  z = z + vz*dt
        vz -= GRAVEDAD_SALTO * dt;
        double z = altura + vz * dt;
        if (z <= 0) {
            z = 0;
            vz = 0;
        }
        setAltura(z);
    }

    if (teleport > TIEMPO_APARECER) {
        ponerAnimacion("teleport");
    } else if (teleport > 0) {
        ponerAnimacion("aparecer");
    } else if (analizando > 0) {
        ponerAnimacion("leer");
    } else if (congelada > 0) {
        ponerAnimacion("magia");
    } else if (altura > 0) {
        ponerAnimacion("galope");
    } else if (velocidad.x() != 0 || velocidad.y() != 0) {
        ponerAnimacion("trote");
    } else {
        ponerAnimacion("quieta");
    }
    mirarSegunVelocidad();
    avanzarAnimacion(dt);
    if (congelada > 0) {
        setOpacity(0.6);
    }
}

bool Twilight::puedeTeletransportarse() const
{
    return esperaTeleport <= 0 && magia >= 25 && congelada <= 0 && altura <= 0 && teleport <= 0;
}

void Twilight::teletransportar(QPointF destino)
{
    magia -= 25;
    esperaTeleport = esperaTeleportMax;
    destinoTeleport = destino;
    teleport = TIEMPO_DESAPARECER + TIEMPO_APARECER;
}

bool Twilight::congelar(double segundos)
{
    if (inmuneCongelar > 0) {
        return false;
    }
    congelada = segundos;
    inmuneCongelar = segundos + 1.5;
    return true;
}
