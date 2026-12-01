cmake_minimum_required(VERSION 3.19)
project(interfaz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(interfaz
    WIN32 MACOSX_BUNDLE
    "principal/main.cpp"
    "inicio de sesion/pantallasesion.h"
    "inicio de sesion/pantallasesion.cpp"
    "inicio de sesion/pantallasesion.ui"
    "inicio de sesion/pantallaregistro.h"
    "inicio de sesion/pantallaregistro.cpp"
    "inicio de sesion/pantallaregistro.ui"
    "principal/ventanaprincipal.h"
    "principal/ventanaprincipal.cpp"
    "principal/ventanaprincipal.ui"
    "añadir tarea/paneltarea.h"
    "añadir tarea/paneltarea.cpp"
    "añadir tarea/paneltarea.ui"
    "extras/panelpapelera.h"
    "extras/panelpapelera.cpp"
    "extras/panelpapelera.ui"
    "extras/panelcuenta.h"
    "extras/panelcuenta.cpp"
    "extras/panelcuenta.ui"
    "extras/panelexportar.h"
    "extras/panelexportar.cpp"
    "extras/panelexportar.ui"
    "principal/tarjetatarea.h"
    "principal/tarjetatarea.cpp"
    "principal/etiquetarecortada.h"
    "principal/etiquetarecortada.cpp"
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
# "." para los widgets propios que usan los .ui (por ejemplo, EtiquetaRecortada).
target_include_directories(interfaz PRIVATE ../codigo .. .
    "inicio de sesion" principal "añadir tarea" extras
    ../include/laserpants/dotenv)

# ---------- Libreria de MariaDB / MySQL (mysql.h) ----------
# Linux: viene en el paquete "mariadb-libs" (Arch) o "libmariadb-dev" (Ubuntu).
# Windows: instalar MySQL Connector/C o MariaDB Connector/C y pasar
#          -DMYSQL_INCLUDE_DIR=... -DMYSQL_LIBRARY=... a CMake si no lo encuentra.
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
