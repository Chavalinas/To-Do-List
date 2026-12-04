#include "basedao.h"
#include "config_mysql.h"
#include <iostream>
#include <exception>

using namespace std;

// Constructor: prepara la conexion, pero todavia no se conecta
BaseDAO::BaseDAO()
{
    conexion = mysql_init(nullptr);
    conectado = false;
}

// Destructor: al destruirse el objeto se cierra la conexion
BaseDAO::~BaseDAO()
{
    desconectar();
}

// Abre la conexion con los datos que recibe
bool BaseDAO::conectar(const string& host, 
    const string& usuario, const string& passw,
    const string& db, unsigned int puerto)
{
    // Si la conexion se cerro antes, se vuelve a preparar
    if (conexion == nullptr)
    {
        conexion = mysql_init(nullptr);
    }

    // No se pudo preparar la conexion
    if (conexion == nullptr)
    {
        error = "Fallo en la inicialización de MySQL.";
        cerr << "\nERROR: " << error << "\n";
        return false;
    }

    // utf8mb4: para que los acentos y la ñ se guarden y lean bien.
    mysql_options(conexion, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    // Intenta conectarse al servidor; si falla, guarda el error
    if (mysql_real_connect(conexion, host.c_str(), usuario.c_str(),
    passw.c_str(), db.c_str(), puerto, nullptr, 0) == nullptr)
    {
        error = mysql_error(conexion);
        cout << "\nFallo de conexión: " << error << endl;
        return false;
    }

    // Conexion lista
    conectado = true;
    error.clear();
    cout << "--> Conexión exitosa a MySQL.\n";
    return true;
}

// Cierra la conexion (si estaba abierta)
void BaseDAO::desconectar()
{
    if (conexion != nullptr)
    {
        mysql_close(conexion);
        conexion = nullptr;
        conectado = false;
    }
}

// Lee los datos del .env (DB_HOST, DB_USER...) y se conecta con ellos.
// Si falta algun dato, guarda el error y regresa false.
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

// Revisa que la conexion siga viva; si no, se vuelve a conectar
bool BaseDAO::asegurarConexion()
{
    // mysql_ping pregunta al servidor si sigue respondiendo
    if (conectado && conexion != nullptr && mysql_ping(conexion) == 0)
    {
        return true;
    }

    desconectar();

    return conf_conexion();
}

// Getter: texto del ultimo error (se muestra en el aviso de la interfaz)
string BaseDAO::ultimoError() const
{
    return error;
}

// Getter: presta la conexion solo si esta conectada
MYSQL* BaseDAO::obtenerConexion() const
{
    return conectado ? conexion : nullptr;
}