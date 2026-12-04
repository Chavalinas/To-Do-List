#pragma once
// Libreria de MySQL/MariaDB (funciones mysql_...)
#include <mysql.h>
#include <string>

using namespace std;

// Maneja la conexion con la base de datos (abrir, revisar y cerrar).
// TareaDAO y UsuarioDAO usan esta misma conexion.
class BaseDAO
{
    private:
        // La conexion con MySQL (nullptr si no hay)
        MYSQL* conexion;
        // true si la conexion esta abierta
        bool conectado;
        string error;   // ultimo error de conexion (para mostrarlo)

    public:
        // Constructor: prepara la conexion (todavia no se conecta)
        BaseDAO();
        // Destructor: cierra la conexion al terminar
        ~BaseDAO();

        // Se conecta con los datos que recibe (servidor, usuario, contraseña, base y puerto)
        bool conectar(const string& host, const string& usuario, const string& passw,
                    const string& db, unsigned int puerto);
        // Cierra la conexion
        void desconectar();
        // Lee los datos del .env y se conecta con ellos
        bool conf_conexion();

        // Revisa que la conexion siga viva; si se cayo (por ejemplo,
        // MariaDB se reinicio), se vuelve a conectar con el .env.
        bool asegurarConexion();

        // Texto del ultimo error de conexion.
        string ultimoError() const;

        // Presta la conexion a los DAO (nullptr si no esta conectado)
        MYSQL* obtenerConexion() const;
};