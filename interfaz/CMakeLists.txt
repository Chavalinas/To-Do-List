cmake_minimum_required(VERSION 3.19)
project(interfaz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Svg)

qt_standard_project_setup()
set(CMAKE_AUTORCC ON)

qt_add_executable(interfaz
    WIN32 MACOSX_BUNDLE
    main.cpp
    pantallasesion.h
    pantallasesion.cpp
    pantallasesion.ui
    pantallaregistro.h
    pantallaregistro.cpp
    pantallaregistro.ui
    ventanaprincipal.h
    ventanaprincipal.cpp
    ventanaprincipal.ui
    paneltarea.h
    paneltarea.cpp
    paneltarea.ui
    panelpapelera.h
    panelpapelera.cpp
    panelpapelera.ui
    panelcuenta.h
    panelcuenta.cpp
    panelcuenta.ui
    panelexportar.h
    panelexportar.cpp
    panelexportar.ui
    tarjetatarea.h
    tarjetatarea.cpp
    etiquetarecortada.h
    etiquetarecortada.cpp
    recursos.qrc

    # Logica del To-Do List (la misma que usa la consola)
    "../Clases Tareas/Tarea.cpp"
    ../tarea_sin_fecha.cpp
    ../tarea_con_fecha.cpp
    ../fecha.cpp
    "../Lista de tareas/Listatareas.cpp"
    ../Gestor/GestorTareas.cpp
    ../Usuarios/Usuario.cpp
    ../Exportar/Exportador.cpp

    # Base de datos (MariaDB / MySQL)
    ../BaseMySQL/basedao.cpp
    ../BaseMySQL/config_mysql.cpp
    ../BaseMySQL/TareaDAO/tareadao.cpp
    ../BaseMySQL/UsuarioDAO/usuariodao.cpp
    "../Validaciones y Mensajes/Validaciones.cpp"
    "../Validaciones y Mensajes/mensajes.cpp"
)

# Para poder incluir "Gestor/GestorTareas.h", "Clases Tareas/Tarea.h", etc.
# "." para los widgets propios que usan los .ui (por ejemplo, EtiquetaRecortada).
target_include_directories(interfaz PRIVATE .. . ../include/laserpants/dotenv)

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
