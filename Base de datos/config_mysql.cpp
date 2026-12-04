#include "config_mysql.h"
#include <stdexcept>
#include <cstdlib>

// Lee los datos de conexion de las variables de entorno (.env)
Configuracion Configuracion::cargar()
{
    Configuracion config;

    // getenv regresa el valor de cada variable, o nullptr si no existe
    const char* host = getenv("DB_HOST");
    const char* usuario = getenv("DB_USER");
    const char* password = getenv("DB_PASSWORD");
    const char* basedatos = getenv("DB_NAME");
    const char* puerto = getenv("DB_PORT");

    // Si falta alguna variable no se puede conectar
    if (!host || !usuario || !password || !basedatos || !puerto)
    {
        throw runtime_error("No se han incluido todas las variables de entorno.");
    }

    // Se guardan los datos en la configuracion
    config.host = host;
    config.usuario = usuario;
    config.password = password;
    config.basedatos = basedatos;
    // El puerto viene como texto: stoi lo convierte a numero
    config.puerto = stoi(puerto);

    return config;
}