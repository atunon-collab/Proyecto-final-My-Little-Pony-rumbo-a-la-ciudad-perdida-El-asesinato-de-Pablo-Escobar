#include "NivelMedellin.h"
#include "Juego.h"
#include "Sonido.h"
#include "Constantes.h"
#include "Twilight.h"
#include "Relojero.h"
#include "Objetos.h"
#include "Orbitales.h"
#include "Proyectiles.h"
#include "Textos.h"
#include "Recursos.h"
#include "Estilo.h"
#include <QRandomGenerator>
#include <QLineF>
#include <algorithm>

const double ANCHO_MEDELLIN = 3072;
const double ALTO_MEDELLIN = 2048;

struct DatosTecho
{
    double x, y, ancho, alto;
    const char* imagen;
};

// Medidos sobre el dibujo del mapa sin contar la pared de ladrillo de abajo
static const DatosTecho TECHOS[] = {
    { 62, 64, 416, 372, "" },     { 540, 58, 334, 302, "" },    { 68, 522, 284, 373, "" },    { 452, 440, 428, 460, "" },
    { 1060, 66, 400, 428, "" },   { 1526, 60, 410, 335, "" },   { 1060, 556, 448, 344, "" },  { 1582, 494, 360, 426, "" },
    { 2122, 66, 466, 364, "" },   { 2662, 70, 368, 428, "" },   { 2132, 498, 328, 414, "" },  { 2532, 566, 504, 346, "" },
    { 62, 1126, 408, 398, "" },   { 534, 1132, 350, 338, "" },  { 60, 1602, 464, 368, "" },   { 574, 1542, 302, 404, "" },
    { 1068, 1128, 424, 340, "" }, { 1556, 1132, 386, 416, "" }, { 1060, 1574, 374, 398, "" }, { 1498, 1624, 436, 346, "" },
    { 2128, 1136, 352, 388, "" }, { 2550, 1134, 488, 336, "" }, { 2128, 1610, 502, 360, "" }, { 2696, 1544, 340, 426, "" },
    { 200, 880, 56, 262, "puente_v" },  { 1270, 885, 56, 258, "puente_v" },  { 2260, 895, 56, 256, "puente_v" },
    { 2780, 895, 56, 254, "puente_v" }, { 864, 690, 236, 56, "puente_h" },   { 1930, 660, 210, 56, "puente_h" },
    { 866, 1240, 234, 56, "puente_h" }, { 1926, 1260, 216, 56, "puente_h" }
};

NivelMedellin::NivelMedellin(Juego* juego, MemoriaRelojero* memoria)
    : Nivel(juego, ANCHO_MEDELLIN, ALTO_MEDELLIN), twilight(nullptr), relojero(nullptr), portal(nullptr), recogidas(0),
      tiempoRestante(0), entroPortal(false), granadaPendiente(0), tiempoAyuda(9), hudSegundos(-1), hudRecogidas(-1), hudPorAnalizar(-1)
{
    cargar(memoria);
}

void NivelMedellin::cargar(MemoriaRelojero* memoria)
{
    tiempoRestante = config.tiempoPortal;
    juego->getSonido()->musica("medellin");
    QGraphicsPixmapItem* ciudad = escena->addPixmap(cargarImagen(":/fondos/medellin_mapa.png"));
    ciudad->setZValue(-50);

    for (const DatosTecho& d : TECHOS) {
        Techo* techo = new Techo(d.x, d.y, d.ancho, d.alto, d.imagen);
        agregarEntidad(techo);
        techos.push_back(techo);
    }

    bool sustentacion = config.dificultad == SUSTENTACION;
    std::vector<QPointF> posicionesPruebas = { QPointF(720, 1300), QPointF(1720, 1820), QPointF(1745, 240), QPointF(2850, 1780) };
    if (sustentacion) {
        // Todas quedan en el tejado donde empieza Twilight
        posicionesPruebas = { QPointF(130, 1170), QPointF(390, 1170), QPointF(130, 1460), QPointF(390, 1460) };
    }
    for (int i = 0; i < 4; i++) {
        Prueba* prueba = new Prueba(i, imagenPrueba(i), posicionesPruebas[i]);
        agregarEntidad(prueba);
        pruebas.push_back(prueba);
        recogida.push_back(false);
    }

    // En la sustentacion el portal queda justo despues del puente
    portal = new Portal(sustentacion ? QPointF(1290, 1268) : QPointF(2840, 280));
    agregarEntidad(portal);

    for (int i = 0; i < 4; i++) {
        int cantidad = config.anomaliasPorPrueba;
        if (config.dificultad == FACIL && i == 3) {
            cantidad = 1;
        }
        for (int k = 0; k < cantidad; k++) {
            crearAnomalia(i);
        }
    }

    twilight = new Twilight(config);
    twilight->setPos(260, 1330);
    twilight->setZValue(30);
    agregarEntidad(twilight);
    ultimoSeguro = twilight->pos();

    relojero = new Relojero(memoria, config);
    relojero->setPos(1300, 760);
    relojero->setZValue(29);
    agregarEntidad(relojero);

    crearCorazones(3, false);
    barraMagia = barraConIcono("icono_magia", 66, QColor(160, 110, 255));
    iconoHud("icono_tiempo", 540, 12, 46);
    textoTiempo = textoHud("", fuenteTexto(46), Qt::white, 594, 10);
    textoPruebas = crearPlacaDerecha("icono_pruebas");
    textoAnalizar = textoHud("", fuenteTexto(21), CREMA, 935, 80);
    textoAyuda = textoHud("WASD moverse   Espacio saltar   E teletransporte   Q analizar   Esc pausa",
                          fuenteTexto(21), QColor(255, 245, 210), 215, 680);
    // Placa oscura detras de la ayuda que se oculta con el texto
    QGraphicsPixmapItem* placaAyuda = new QGraphicsPixmapItem(cargarImagen(":/fondos/ui_mensaje.png", 900, 40), textoAyuda);
    placaAyuda->setFlag(QGraphicsItem::ItemStacksBehindParent);
    placaAyuda->setPos(textoAyuda->boundingRect().center() - QPointF(450, 20));
    mostrarMensaje("¡Reúne las 4 pruebas y entra al portal antes de que se cierre!", 4);
    moverCamara(twilight->pos());
}

void NivelMedellin::crearAnomalia(int indicePrueba)
{
    QPointF centro = pruebas[indicePrueba]->pos() + QPointF(0, -20);
    double sentido = QRandomGenerator::global()->bounded(2) == 0 ? 1 : -1;
    double omega = azar(1.6, 2.6) * config.velocidadAnomalias * sentido;
    AnomaliaTemporal* anomalia = new AnomaliaTemporal(centro, azar(60, 100), omega, azar(0, 360), 40);
    agregarEntidad(anomalia);
    AnomaliaDePrueba registro;
    registro.anomalia = anomalia;
    registro.prueba = indicePrueba;
    anomalias.push_back(registro);
}

void NivelMedellin::teclaPresionada(int tecla)
{
    Nivel::teclaPresionada(tecla);
    if (!enCurso()) {
        return;
    }
    if (tecla == Qt::Key_Space) {
        if (!twilight->estaEnElAire() && twilight->congelada <= 0) {
            twilight->saltar();
        }
    } else if (tecla == Qt::Key_E) {
        if (twilight->puedeTeletransportarse()) {
            QPointF direccion(0, 0);
            if (estaPresionada(Qt::Key_A)) direccion.rx() -= 1;
            if (estaPresionada(Qt::Key_D)) direccion.rx() += 1;
            if (estaPresionada(Qt::Key_W)) direccion.ry() -= 1;
            if (estaPresionada(Qt::Key_S)) direccion.ry() += 1;
            if (direccion == QPointF(0, 0)) {
                direccion = QPointF(twilight->miraDerecha() ? 1 : -1, 0);
            }
            teletransportar(direccion / QLineF(QPointF(), direccion).length());
        }
    } else if (tecla == Qt::Key_Q) {
        if (porAnalizar.empty()) {
            mostrarMensaje("No hay pruebas por analizar", 1.5);
        } else if (!twilight->estaEnElAire() && twilight->analizando <= 0) {
            twilight->analizando = 1.5;
            mostrarMensaje("Analizando " + nombrePrueba(porAnalizar.front()) + "... (no te muevas)", 1.5);
        }
    }
}

void NivelMedellin::teletransportar(QPointF direccion)
{
    QPointF destino = twilight->pos() + direccion * 160;
    destino.setX(qBound(20.0, destino.x(), ANCHO_MEDELLIN - 20));
    destino.setY(qBound(40.0, destino.y(), ALTO_MEDELLIN - 20));
    twilight->teletransportar(destino);
}

bool NivelMedellin::sobreTecho(Entidad* entidad) const
{
    for (Techo* techo : techos) {
        if (entidad->colisionaCon(techo)) {
            return true;
        }
    }
    return false;
}

void NivelMedellin::moverTwilight(double dt)
{
    QPointF direccion(0, 0);
    if (estaPresionada(Qt::Key_A)) direccion.rx() -= 1;
    if (estaPresionada(Qt::Key_D)) direccion.rx() += 1;
    if (estaPresionada(Qt::Key_W)) direccion.ry() -= 1;
    if (estaPresionada(Qt::Key_S)) direccion.ry() += 1;
    if (direccion.x() != 0 && direccion.y() != 0) {
        direccion *= 0.7071;
    }

    if (twilight->congelada > 0 || twilight->estaTeletransportando()) {
        twilight->setVelocidad(QPointF(0, 0));
        return;
    }
    if (twilight->analizando > 0) {
        if (direccion != QPointF(0, 0)) {
            twilight->analizando = 0;
            mostrarMensaje("Análisis interrumpido", 1.2);
        } else {
            twilight->analizando -= dt;
            if (twilight->analizando <= 0) {
                terminarAnalisis();
            }
            twilight->setVelocidad(QPointF(0, 0));
            return;
        }
    }
    QPointF velocidad = direccion * twilight->getRapidez();
    twilight->setVelocidad(velocidad);
    twilight->setPos(twilight->pos() + velocidad * dt);

    if (twilight->estaEnElAire()) {
        return;
    }
    if (!sobreTecho(twilight)) {
        twilight->setVida(twilight->getVida() - 1);
        twilight->hacerInvulnerable(1.5);
        twilight->setPos(ultimoSeguro);
        twilight->setVelocidad(QPointF(0, 0));
        twilight->congelada = 0.6;
        juego->getSonido()->efecto("golpe");
        mostrarMensaje("¡Twilight cayó a la calle!", 1.8);
        return;
    }
    for (Techo* techo : techos) {
        if (techo->getRect().adjusted(45, 45, -45, -15).contains(twilight->pos())) {
            ultimoSeguro = twilight->pos();
            break;
        }
    }
}

void NivelMedellin::terminarAnalisis()
{
    int indice = porAnalizar.front();
    porAnalizar.erase(porAnalizar.begin());
    tiempoRestante = qMin(tiempoRestante + 6, config.tiempoPortal);
    juego->getSonido()->efecto("recoger");
    mostrarMensaje(analisisPrueba(indice) + " (+6 s)", 4);
}

void NivelMedellin::revisarColisiones(double dt)
{
    bool enElPiso = twilight->getAltura() < 25;

    for (Prueba* prueba : pruebas) {
        int i = prueba->getIndice();
        if (!recogida[i] && enElPiso && twilight->colisionaCon(prueba)) {
            recogida[i] = true;
            recogidas++;
            porAnalizar.push_back(i);
            prueba->setVisible(false);
            juego->getSonido()->efecto("recoger");
            mostrarMensaje("Prueba recogida: " + nombrePrueba(i) + "  (Q para analizarla)", 3);
            for (AnomaliaDePrueba& registro : anomalias) {
                if (registro.prueba == i) {
                    registro.anomalia->desactivar();
                    registro.anomalia->setVisible(false);
                }
            }
            if (recogidas == 4) {
                portal->setListo(true);
                mostrarMensaje(config.dificultad == SUSTENTACION ? "¡Tienes las 4 pruebas! Salta al tejado y cruza el puente" : "¡Tienes las 4 pruebas! Corre al portal (arriba a la derecha)", 4);
            }
        }
    }

    // Se borran las anomalias de las pruebas que ya se recogieron
    auto fin = std::remove_if(anomalias.begin(), anomalias.end(), [](const AnomaliaDePrueba& registro) {
        if (registro.anomalia->estaActiva()) {
            return false;
        }
        delete registro.anomalia;
        return true;
    });
    anomalias.erase(fin, anomalias.end());

    for (AnomaliaDePrueba& registro : anomalias) {
        AnomaliaTemporal* anomalia = registro.anomalia;
        if (anomalia->estaActiva() && anomalia->espera <= 0 && enElPiso && twilight->colisionaCon(anomalia)) {
            twilight->setPos(twilight->pos() + anomalia->empujeTangente() * 70);
            anomalia->espera = 1.0;
            crearEfecto("efecto_golpe", twilight->pos() + QPointF(0, -40), 55, 0.3, 1.5);
            golpesAlJugador++;
            juego->getSonido()->efecto("golpe");
        }
    }

    for (Proyectil* granada : granadas) {
        granada->actualizar(dt);
        if (granada->estaActiva() && twilight->getAltura() < 30 && twilight->colisionaCon(granada)) {
            granada->desactivar();
            crearEfecto("efecto_explosion", granada->pos(), 130, 0.45, 1.4);
            if (twilight->congelar(config.congelamiento)) {
                twilight->analizando = 0;
                golpesAlJugador++;
                juego->getSonido()->efecto("golpe");
            }
        }
    }
    borrarInactivas(granadas);

    if (recogidas == 4 && twilight->colisionaCon(portal)) {
        entroPortal = true;
    }
}

bool NivelMedellin::posicionValidaRelojero(QPointF posicion) const
{
    for (Techo* techo : techos) {
        if (techo->getRect().adjusted(15, 15, -15, -15).contains(posicion)) {
            return true;
        }
    }
    return false;
}

void NivelMedellin::lanzarGranada(QPointF objetivo)
{
    QPointF error(azar(-config.errorPunteria, config.errorPunteria), azar(-config.errorPunteria, config.errorPunteria));
    Proyectil* granada = new Proyectil("cronogranada", 34, relojero->pos() + QPointF(0, -30), objetivo + error, config.rapidezProyectil);
    agregarEntidad(granada);
    granadas.push_back(granada);
}

void NivelMedellin::actualizarRelojero(double dt)
{
    QPointF paso = relojero->pasoHuida(dt);
    if (paso != QPointF(0, 0) && posicionValidaRelojero(relojero->pos() + paso)) {
        relojero->mover(paso, dt);
    } else {
        relojero->setVelocidad(QPointF(0, 0));
    }
    relojero->actualizar(dt);
    if (relojero->debeEscapar(twilight->pos())) {
        teletransportarRelojero();
    }

    if (granadaPendiente > 0) {
        granadaPendiente -= dt;
        if (granadaPendiente <= 0) {
            lanzarGranada(objetivoPendiente);
        }
    }

    DatosNivel datos;
    datos.posJugador = twilight->pos();
    datos.jugadorEnAire = twilight->estaEnElAire();
    datos.relojeroEnBorde = relojero->x() < 90 || relojero->x() > anchoMundo - 90 || relojero->y() < 90 || relojero->y() > altoMundo - 90;
    datos.golpesAlJugador = golpesAlJugador;
    datos.golpesAlRelojero = golpesAlRelojero;
    datos.progresoJugador = recogidas;
    for (int i = 0; i < NUM_ACCIONES; i++) {
        datos.disponible[i] = true;
    }
    datos.disponible[OBSTACULO] = false;
    for (int i = 0; i < 4; i++) {
        int cantidad = 0;
        for (const AnomaliaDePrueba& registro : anomalias) {
            if (registro.prueba == i && registro.anomalia->estaActiva()) {
                cantidad++;
            }
        }
        if (!recogida[i] && cantidad < config.anomaliasPorPrueba + 2) {
            datos.disponible[OBSTACULO] = true;
        }
    }
    if (relojero->pensar(dt, datos)) {
        ejecutarAccion(relojero->getAccion());
    }
}

void NivelMedellin::ejecutarAccion(Accion accion)
{
    if (accion == HUIR) {
        relojero->huirDe(twilight->pos(), 1.5);
    } else if (accion == PROYECTIL) {
        relojero->lanzarHechizo();
        lanzarGranada(twilight->pos());
        if (config.proyectilDoble) {
            granadaPendiente = 0.35;
            objetivoPendiente = twilight->pos() + QPointF(azar(-70, 70), azar(-70, 70));
        }
        relojero->activarEspera(PROYECTIL, config.esperaProyectil);
    } else if (accion == OBSTACULO) {
        int mejor = -1;
        double mejorDistancia = 1e9;
        for (int i = 0; i < 4; i++) {
            double d = QLineF(twilight->pos(), pruebas[i]->pos()).length();
            if (!recogida[i] && d < mejorDistancia) {
                mejorDistancia = d;
                mejor = i;
            }
        }
        if (mejor >= 0) {
            relojero->lanzarHechizo();
            crearAnomalia(mejor);
        }
        relojero->activarEspera(OBSTACULO, 6.0);
    } else if (accion == TELETRANSPORTE) {
        teletransportarRelojero();
        relojero->activarEspera(TELETRANSPORTE, 4.0);
    }
}

void NivelMedellin::teletransportarRelojero()
{
    int cantidadTechos = int(sizeof(TECHOS) / sizeof(TECHOS[0]));
    for (int intento = 0; intento < 60; intento++) {
        const DatosTecho& d = TECHOS[QRandomGenerator::global()->bounded(cantidadTechos)];
        QPointF destino(azar(d.x + 30, d.x + d.ancho - 30), azar(d.y + 40, d.y + d.alto - 20));
        double distancia = QLineF(twilight->pos(), destino).length();
        if (distancia > 350 && distancia < 700 && posicionValidaRelojero(destino)) {
            relojero->teletransportar(destino);
            return;
        }
    }
}

void NivelMedellin::actualizar(double dt)
{
    if (empezarCuadro(dt)) {
        tiempoRestante -= dt;
        if (tiempoAyuda > 0) {
            tiempoAyuda -= dt;
            textoAyuda->setVisible(tiempoAyuda > 0);
        }
        moverTwilight(dt);
        twilight->actualizar(dt);
        for (AnomaliaDePrueba& registro : anomalias) {
            registro.anomalia->actualizar(dt);
        }
        revisarColisiones(dt);
        actualizarRelojero(dt);
        moverCamara(twilight->pos() + QPointF(0, -40));
        actualizarHud();

        if (entroPortal) {
            ganar();
        } else if (tiempoRestante <= 0) {
            perder("¡El portal se cerró!");
        } else if (!twilight->estaVivo()) {
            perder("¡Twilight se quedó sin corazones!");
        }
    }
    terminarCuadro(dt);
}

void NivelMedellin::actualizarHud()
{
    mostrarCorazones(twilight->getVida());
    barraMagia->setRect(0, 0, 230 * twilight->magia / 100.0, 12);
    // Los textos solo se cambian cuando cambia el numero
    int segundos = qMax(0, int(tiempoRestante));
    if (segundos != hudSegundos) {
        hudSegundos = segundos;
        textoTiempo->setPlainText(QString::number(segundos / 60) + ":" + QString("%1").arg(segundos % 60, 2, 10, QChar('0')));
        // En partidas cortas el rojo sale solo en el ultimo cuarto del tiempo
        textoTiempo->setDefaultTextColor(tiempoRestante < qMin(25.0, config.tiempoPortal / 4) ? QColor(255, 80, 80) : QColor(Qt::white));
    }
    if (recogidas != hudRecogidas) {
        hudRecogidas = recogidas;
        textoPruebas->setPlainText("Pruebas " + QString::number(recogidas) + "/4");
    }
    int pendientes = int(porAnalizar.size());
    if (pendientes != hudPorAnalizar) {
        hudPorAnalizar = pendientes;
        textoAnalizar->setPlainText(pendientes == 0 ? "" : "Q: " + QString::number(pendientes) + " por analizar");
    }
}
