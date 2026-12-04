#pragma once
#include <string>

using namespace std;

// Datos de conexion que se leen del archivo .env
struct Configuracion
{
    // Servidor (por ejemplo, localhost o el de filess.io)
    string host;
    // Usuario de la base de datos
    string usuario;
    // Contraseña de la base de datos
    string password;
    // Nombre de la base de datos
    string basedatos;
    // Puerto (normalmente 3306)
    unsigned int puerto;

    // Lee las variables del .env y regresa la configuracion
    static Configuracion cargar();
};