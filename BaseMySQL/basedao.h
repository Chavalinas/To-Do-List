#pragma once
#include <mysql.h>
#include <string>

using namespace std;

class BaseDAO
{
    private:
        MYSQL* conexion;
        bool conectado;
        string error;   // ultimo error de conexion (para mostrarlo)

    public:
        BaseDAO();
        ~BaseDAO();

        bool conectar(const string& host, const string& usuario, const string& passw,
                    const string& db, unsigned int puerto);
        void desconectar();
        bool conf_conexion();

        // Revisa que la conexion siga viva; si se cayo (por ejemplo,
        // MariaDB se reinicio), se vuelve a conectar con el .env.
        bool asegurarConexion();

        // Texto del ultimo error de conexion.
        string ultimoError() const;

        MYSQL* obtenerConexion() const;
};