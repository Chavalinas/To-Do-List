cmake_minimum_required(VERSION 3.19)
project(interfaz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(interfaz
    WIN32 MACOSX_BUNDLE

    # Main: arranque, conexion a la base y herramientas compartidas
    Main/main.cpp
    Main/herramientas.h
    Main/herramientas.cpp

    # Pantalla principal (tablero y tarjetas)
    "Pantalla principal/pantallaprincipal.h"
    "Pantalla principal/pantallaprincipal.cpp"
    "Pantalla principal/pantallaprincipal.ui"

    # Añadir tarea (tambien sirve para editar)
    "Añadir tarea/panelanadirtarea.h"
    "Añadir tarea/panelanadirtarea.cpp"
    "Añadir tarea/panelanadirtarea.ui"

    # Inicio y registro de sesion
    "Inicio y registro de sesion/sesion.h"
    "Inicio y registro de sesion/sesion.cpp"
    "Inicio y registro de sesion/pantallainiciarsesion.ui"
    "Inicio y registro de sesion/pantallaregistrarse.ui"

    # Papelera
    Papelera/panelpapelera.h
    Papelera/panelpapelera.cpp
    Papelera/panelpapelera.ui

    # Exportacion
    Exportacion/panelexportar.h
    Exportacion/panelexportar.cpp
    Exportacion/panelexportar.ui

    # Mi cuenta (cerrar sesion)
    "Mi cuenta/panelmicuenta.h"
    "Mi cuenta/panelmicuenta.cpp"
    "Mi cuenta/panelmicuenta.ui"

    # Imagenes y letras
    recursos.qrc

    # Logica del To-Do List (la misma que usa la consola)
    "../codigo/Clases Tareas/Tarea.cpp"
    "../codigo/Clases Tareas/tarea_sin_fecha.cpp"
    "../codigo/Clases Tareas/tarea_con_fecha.cpp"
    "../codigo/Clases Tareas/fecha.cpp"
    "../codigo/Lista de tareas/Listatareas.cpp"
    ../codigo/Gestor/GestorTareas.cpp
    ../codigo/Usuarios/Usuario.cpp
    ../codigo/Exportar/Exportador.cpp

    # Base de datos (MariaDB / MySQL)
    "../Base de datos/basedao.cpp"
    "../Base de datos/config_mysql.cpp"
    "../Base de datos/TareaDAO/tareadao.cpp"
    "../Base de datos/UsuarioDAO/usuariodao.cpp"
    "../codigo/Validaciones y Mensajes/Validaciones.cpp"
    "../codigo/Validaciones y Mensajes/mensajes.cpp"
)

# Para poder incluir "Gestor/GestorTareas.h", "Clases Tareas/Tarea.h", etc.
# y los archivos de cada carpeta de la interfaz (por ejemplo "herramientas.h",
# que tambien usa panelmicuenta.ui para EtiquetaRecortada).
target_include_directories(interfaz PRIVATE ../codigo .. .
    Main "Pantalla principal" "Añadir tarea" "Inicio y registro de sesion"
    Papelera Exportacion "Mi cuenta"
    ../include/laserpants/dotenv)

# --- Libreria de MariaDB / MySQL (mysql.h) ---
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(MARIADB QUIET IMPORTED_TARGET libmariadb)
endif()

if(TARGET PkgConfig::MARIADB)
    target_link_libraries(interfaz PRIVATE PkgConfig::MARIADB)
else()
    find_path(MYSQL_INCLUDE_DIR mysql.h PATH_SUFFIXES mysql mariadb)
    find_library(MYSQL_LIBRARY NAMES mariadb libmariadb mysqlclient libmysql)

    if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_LIBRARY)
        message(FATAL_ERROR
            "No se encontro la libreria de MariaDB/MySQL (mysql.h). "
            "Instala mariadb-libs (o MySQL Connector/C) o indica "
            "-DMYSQL_INCLUDE_DIR y -DMYSQL_LIBRARY.")
    endif()

    target_include_directories(interfaz PRIVATE ${MYSQL_INCLUDE_DIR})
    target_link_libraries(interfaz PRIVATE ${MYSQL_LIBRARY})
endif()

target_link_libraries(interfaz
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Svg
)
