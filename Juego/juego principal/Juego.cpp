#include "Juego.h"
#include <QLayout>
#include "Constantes.h"
#include "Pantalla.h"
#include "Escena.h"
#include "Textos.h"
#include "NivelMedellin.h"
#include "NivelCiudadPerdida.h"
#include "Sonido.h"
#include "Recursos.h"

Juego::Juego()
    : memoria(), paso(PASO_MENU), actual(nullptr), opcionMenu(0)
{
    // El menu principal la vista y las dos barras vienen de mainwindow.ui
    ui.setupUi(this);
    // La ventana queda del tamano justo para la vista de 1280x720 con las dos barras
    layout()->setSizeConstraint(QLayout::SetFixedSize);
    // Un QLabel porque los mensajes normales se borran al pasar el raton por el menu
    estado = new QLabel(this);
    ui.barraEstado->addWidget(estado);
    connect(ui.accionMenu, &QAction::triggered, this, [this]() { irAPaso(PASO_MENU); });

    // La tabla Q empieza en ceros
    memoria.epsilon = 0.3;

    sonido = new Sonido();
    setDificultad(MEDIO);
    temporizador = new QTimer(this);
    connect(temporizador, &QTimer::timeout, this, &Juego::cicloDelJuego);
    temporizador->start(16);
    irAPaso(PASO_MENU);
}

Juego::~Juego()
{
    delete actual;
    delete sonido;
    liberarImagenes();
}

void Juego::irAPaso(int nuevoPaso)
{
    delete actual;
    actual = nullptr;
    paso = nuevoPaso;
    // El nivel de Medellin cambia la vista asi que se deja como al inicio
    ui.vista->resetTransform();
    ui.vista->setSceneRect(0, 0, ANCHO_PANTALLA, ALTO_PANTALLA);
    switch (paso) {
    case PASO_MENU:
        sonido->musica("medellin");
        ui.paginas->setCurrentWidget(ui.paginaMenu);
        mostrarMenu(ui.menuPrincipal, 0);
        break;
    case PASO_INTRO:
        actual = new Escena(this, escenaIntro());
        break;
    case PASO_MEDELLIN:
        actual = new NivelMedellin(this, &memoria);
        break;
    case PASO_CAPTURA:
        actual = new Escena(this, escenaCaptura());
        break;
    case PASO_VIAJE_SIERRA:
        actual = new Escena(this, escenaViajeSierra());
        break;
    case PASO_CIUDAD_PERDIDA:
        actual = new NivelCiudadPerdida(this, &memoria);
        break;
    case PASO_FINAL:
        actual = new Escena(this, escenaFinal());
        break;
    }
    if (actual != nullptr) {
        ui.vista->setScene(actual->getEscena());
        ui.paginas->setCurrentWidget(ui.vista);
    }
    const char* nombres[] = { "Menú", "Introducción", "Nivel 1: Medellín", "Captura de Escobar",
                              "Viaje a la Sierra Nevada", "Nivel 2: Ciudad Perdida", "Final" };
    estado->setText(nombres[paso]);
}

void Juego::mostrarMenu(QWidget* menu, int opcion)
{
    ui.menus->setCurrentWidget(menu);
    opcionMenu = opcion;
    bool controles = menu == ui.menuControles;
    ui.subtitulo->setVisible(!controles);
    ui.cursor->setVisible(!controles);
    // Con la tecla 0 solo se acomoda la flecha
    teclaMenu(0);
}

std::vector<QLabel*> Juego::opcionesMenu() const
{
    if (ui.menus->currentWidget() == ui.menuPrincipal) {
        return { ui.opcionNueva, ui.opcionControles, ui.opcionSalir };
    }
    if (ui.menus->currentWidget() == ui.menuDificultad) {
        return { ui.opcionFacil, ui.opcionMedio, ui.opcionDiscordia, ui.opcionSustentacion };
    }
    return {};
}

void Juego::teclaMenu(int tecla)
{
    std::vector<QLabel*> opciones = opcionesMenu();
    int cantidad = int(opciones.size());
    if (cantidad == 0) {
        if (tecla == Qt::Key_Escape) {
            mostrarMenu(ui.menuPrincipal, 0);
        }
        return;
    }
    if (tecla == Qt::Key_W) {
        opcionMenu = (opcionMenu + cantidad - 1) % cantidad;
    } else if (tecla == Qt::Key_S) {
        opcionMenu = (opcionMenu + 1) % cantidad;
    } else if (tecla == Qt::Key_Escape && ui.menus->currentWidget() == ui.menuDificultad) {
        mostrarMenu(ui.menuPrincipal, 0);
        return;
    } else if (tecla == Qt::Key_Return) {
        if (ui.menus->currentWidget() == ui.menuDificultad) {
            setDificultad(opcionMenu);
            irAPaso(PASO_INTRO);
        } else if (opcionMenu == 0) {
            mostrarMenu(ui.menuDificultad, 1);
        } else if (opcionMenu == 1) {
            mostrarMenu(ui.menuControles, 0);
        } else {
            close();
        }
        return;
    }
    // La flecha queda a la izquierda del texto centrado de la opcion elegida
    QLabel* elegida = opciones[opcionMenu];
    // Antes de mostrarse la etiqueta aun no tiene la letra de su estilo
    elegida->ensurePolished();
    int anchoTexto = elegida->fontMetrics().horizontalAdvance(elegida->text());
    ui.cursor->move((ANCHO_PANTALLA - anchoTexto) / 2 - 59, elegida->y() - 6);
}

void Juego::keyPressEvent(QKeyEvent* evento)
{
    if (evento->isAutoRepeat()) {
        return;
    }
    if (actual == nullptr) {
        teclaMenu(evento->key());
    } else {
        actual->teclaPresionada(evento->key());
    }
}

void Juego::keyReleaseEvent(QKeyEvent* evento)
{
    if (actual != nullptr && !evento->isAutoRepeat()) {
        actual->teclaSoltada(evento->key());
    }
}

void Juego::cicloDelJuego()
{
    if (actual == nullptr) {
        return;
    }
    actual->actualizar(DT);
    if (!actual->estaTerminada()) {
        return;
    }
    int resultado = actual->getResultado();
    if (resultado == RES_MENU || paso == PASO_FINAL) {
        irAPaso(PASO_MENU);
    } else if (resultado == RES_REINTENTAR) {
        irAPaso(paso);
    } else {
        irAPaso(paso + 1);
    }
}
