#include "basedao.h"
#include "config_mysql.h"
#include <iostream>
#include <exception>

using namespace std;

BaseDAO::BaseDAO()
{
    conexion = mysql_init(nullptr);
    conectado = false;
}

BaseDAO::~BaseDAO()
{
    desconectar();
}

bool BaseDAO::conectar(const string& host, 
    const string& usuario, const string& passw,
    const string& db, unsigned int puerto)
{
    if (conexion == nullptr)
    {
        conexion = mysql_init(nullptr);
    }

    if (conexion == nullptr)
    {
        error = "Fallo en la inicialización de MySQL.";
        cerr << "\nERROR: " << error << "\n";
        return false;
    }

    // utf8mb4: para que los acentos y la ñ se guarden y lean bien.
    mysql_options(conexion, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (mysql_real_connect(conexion, host.c_str(), usuario.c_str(),
    passw.c_str(), db.c_str(), puerto, nullptr, 0) == nullptr)
    {
        error = mysql_error(conexion);
        cout << "\nFallo de conexión: " << error << endl;
        return false;
    }

    conectado = true;
    error.clear();
    cout << "--> Conexión exitosa a MySQL.\n";
    return true;
}

void BaseDAO::desconectar()
{
    if (conexion != nullptr)
    {
        mysql_close(conexion);
        conexion = nullptr;
        conectado = false;
    }
}

bool BaseDAO::conf_conexion()
{
    try
    {
        Configuracion config = Configuracion::cargar();

        return conectar(config.host, config.usuario, 
            config.password, config.basedatos, config.puerto);
    }
    catch(const exception& e)
    {
        error = e.what();
        cerr << error << '\n';
        return false;
    }
}

bool BaseDAO::asegurarConexion()
{
    if (conectado && conexion != nullptr && mysql_ping(conexion) == 0)
    {
        return true;
    }

    desconectar();

    return conf_conexion();
}

string BaseDAO::ultimoError() const
{
    return error;
}

MYSQL* BaseDAO::obtenerConexion() const
{
    return conectado ? conexion : nullptr;
}