cmake_minimum_required(VERSION 3.19)
project(CiudadPerdida LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)
qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

# El codigo esta en esta carpeta y CONFIGURE_DEPENDS ve los archivos nuevos o borrados
file(GLOB FUENTES CONFIGURE_DEPENDS *.cpp *.h *.ui *.qrc)
qt_add_executable(CiudadPerdida WIN32 ${FUENTES})
target_link_libraries(CiudadPerdida PRIVATE Qt6::Widgets Qt6::Multimedia)

# Imagenes y sonidos de la carpeta recursos dentro del ejecutable
file(GLOB_RECURSE RECURSOS CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
    ../recursos/sprites/*.png ../recursos/fondos/*.png ../recursos/objetos/*.png
    ../recursos/sonidos/*.wav ../recursos/sonidos/*.mp3 ../recursos/sonidos/*.ogg ../recursos/fuentes/*.ttf)
# Las imagenes del menu van en menu.qrc para que el disenador de mainwindow.ui las muestre
list(REMOVE_ITEM RECURSOS ../recursos/fondos/titulo.png ../recursos/fondos/ui_mensaje.png ../recursos/fondos/ui_menu_chico.png
    ../recursos/fondos/ui_menu.png ../recursos/fondos/ui_controles.png ../recursos/objetos/titulo_marco.png ../recursos/objetos/icono_flecha.png)
qt_add_resources(CiudadPerdida "recursos" PREFIX "/" BASE "../recursos" BIG_RESOURCES FILES ${RECURSOS})
