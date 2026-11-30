set_project("To-do List")
set_languages("c++20")
add_rules("mode.debug", "mode.release")

add_includedirs("include", "include/laserpants/dotenv")

-- Archivos de logica que usan los programas y las pruebas (no necesitan MySQL)
local logica = {
    "Validaciones y Mensajes/Validaciones.cpp",
    "Validaciones y Mensajes/mensajes.cpp",
    "Clases Tareas/Tarea.cpp",
    "tarea_sin_fecha.cpp",
    "tarea_con_fecha.cpp",
    "fecha.cpp",
    "Lista de tareas/Listatareas.cpp",
    "Gestor/GestorTareas.cpp",
    "Exportar/Exportador.cpp",
    "Usuarios/Usuario.cpp"
}

-- Archivos de la base de datos (necesitan MySQL / MariaDB instalado)
local basedatos = {
    "BaseMySQL/basedao.cpp",
    "BaseMySQL/config_mysql.cpp",
    "BaseMySQL/TareaDAO/tareadao.cpp",
    "BaseMySQL/UsuarioDAO/usuariodao.cpp",
    "menu/menusesion.cpp"
}

-- Programa principal con base de datos: xmake run todo
target("todo")
    set_kind("binary")
    set_default(true)
    add_files("To-do list.cpp", "menu/Menu.cpp")
    add_files(table.unpack(logica))
    add_files(table.unpack(basedatos))
    -- Linux con MariaDB: los .h estan en /usr/include/mysql y la libreria es "mariadb".
    -- (En Windows hay que apuntar a la carpeta del MySQL Connector/C.)
    add_includedirs("/usr/include/mysql")
    add_syslinks("mariadb")

-- Programa de consola SIN base de datos (tareas en memoria): xmake run todo_sin_bd
target("todo_sin_bd")
    set_kind("binary")
    set_default(false)
    add_files("menu/main_sin_bd.cpp", "menu/Menu.cpp")
    add_files(table.unpack(logica))

-- Pruebas, con su propio main: xmake run pruebas
target("pruebas")
    set_kind("binary")
    set_default(false)
    add_files("Validaciones y Mensajes/Pruebas.cpp")
    add_files(table.unpack(logica))
