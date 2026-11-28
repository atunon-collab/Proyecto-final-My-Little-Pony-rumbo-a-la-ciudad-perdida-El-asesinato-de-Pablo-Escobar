#ifndef JUEGO_H
#define JUEGO_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QKeyEvent>
#include <vector>
#include "ui_mainwindow.h"
#include "Configuracion.h"
#include "TiposAgente.h"

class Pantalla;
class Sonido;

enum Paso {
    PASO_MENU, PASO_INTRO, PASO_MEDELLIN, PASO_CAPTURA, PASO_VIAJE_SIERRA, PASO_CIUDAD_PERDIDA, PASO_FINAL
};

// Ventana del juego que corre el ciclo a 60 cuadros por segundo y cambia de pantalla
class Juego : public QMainWindow
{
    Q_OBJECT

public:
    Juego();
    ~Juego();

    QGraphicsView* getVista() const { return ui.vista; }
    Sonido* getSonido() const { return sonido; }
    const Configuracion& getConfig() const { return config; }
    void setDificultad(int dificultad) { config = configuracionPara(dificultad); }

protected:
    void keyPressEvent(QKeyEvent* evento);
    void keyReleaseEvent(QKeyEvent* evento);

private slots:
    void cicloDelJuego();

private:
    Ui::MainWindow ui;
    QLabel* estado;
    QTimer* temporizador;
    Sonido* sonido;
    Configuracion config;
    MemoriaRelojero memoria;
    int paso;
    Pantalla* actual;
    int opcionMenu;

    void irAPaso(int nuevoPaso);
    void mostrarMenu(QWidget* menu, int opcion);
    std::vector<QLabel*> opcionesMenu() const;
    void teclaMenu(int tecla);
};

#endif
