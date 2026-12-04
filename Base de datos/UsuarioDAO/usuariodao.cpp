#include "usuariodao.h"
#include "../../codigo/Validaciones y Mensajes/Validaciones.h"

#include <iostream>
#include <vector>

using namespace std;

// ----------------- FUNCIONES AUXILIARES ----------------- //

// Escapa el texto para meterlo de forma segura en una consulta
// (evita inyeccion SQL con comillas en el correo, por ejemplo).
static string escapar(MYSQL* conexion, const string& texto)
{
    vector<char> buffer(texto.size() * 2 + 1);

    unsigned long largo = mysql_real_escape_string(
        conexion,
        buffer.data(),
        texto.c_str(),
        static_cast<unsigned long>(texto.size())
    );

    return string(buffer.data(), largo);
}

// ----------------- CONSTRUCTOR ----------------- //

// Solo guarda la referencia a la conexion
UsuarioDAO::UsuarioDAO(BaseDAO& conexion) : db(conexion)
{}

// ----------------- EXISTE CORREO ----------------- //

// Revisa si ya hay una cuenta con ese correo (para no repetirlo)
bool UsuarioDAO::existeCorreo(const string& correo)
{
    // Sin conexion no se puede consultar
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return false;

    // Busca el correo (sin espacios y escapado)
    string consulta =
        "SELECT id_usuario FROM usuario WHERE correo = '" +
        escapar(conexion, recortarEspacios(correo)) + "'";

    if (mysql_query(conexion, consulta.c_str()) != 0)
    {
        cerr << "Error al buscar correo: "
             << mysql_error(conexion) << endl;
        return false;
    }

    MYSQL_RES* resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
        return false;

    // Si hay al menos una fila, el correo ya existe
    bool existe = mysql_num_rows(resultado) > 0;

    mysql_free_result(resultado);

    return existe;
}

// ----------------- REGISTRAR ----------------- //

// Guarda una cuenta nueva y regresa su ID (o -1 si fallo)
int UsuarioDAO::registrar(
    const string& nombre,
    const string& correo,
    const string& contrasena)
{
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return -1;

    // La contrasena se guarda como hash SHA-256 (64 caracteres),
    // nunca como texto plano. No se le quitan espacios.
    string consulta =
        "INSERT INTO usuario (nombre_usuario, correo, contrasena_hash) VALUES ('" +
        escapar(conexion, recortarEspacios(nombre)) + "', '" +
        escapar(conexion, recortarEspacios(correo)) + "', SHA2('" +
        escapar(conexion, contrasena) + "', 256))";

    if (mysql_query(conexion, consulta.c_str()) != 0)
    {
        cerr << "Error al registrar usuario: "
             << mysql_error(conexion) << endl;
        return -1;
    }

    // mysql_insert_id da el ID que genero AUTO_INCREMENT
    return static_cast<int>(mysql_insert_id(conexion));
}

// ----------------- INICIAR SESION ----------------- //

// Busca la cuenta con ese correo y contraseña.
// Regresa el usuario, o nullptr si no coinciden.
unique_ptr<Usuario> UsuarioDAO::iniciarSesion(
    const string& correo,
    const string& contrasena)
{
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return nullptr;

    // Se compara el hash de lo que escribio con el hash guardado.
    string consulta =
        "SELECT id_usuario, nombre_usuario, correo FROM usuario "
        "WHERE correo = '" + escapar(conexion, recortarEspacios(correo)) +
        "' AND contrasena_hash = SHA2('" + escapar(conexion, contrasena) +
        "', 256)";

    if (mysql_query(conexion, consulta.c_str()) != 0)
    {
        cerr << "Error al iniciar sesion: "
             << mysql_error(conexion) << endl;
        return nullptr;
    }

    MYSQL_RES* resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
        return nullptr;

    // Si no hay fila, el correo o la contraseña estan mal
    MYSQL_ROW fila = mysql_fetch_row(resultado);

    unique_ptr<Usuario> usuario = nullptr;

    if (fila != nullptr)
    {
        try
        {
            // Crea el usuario con el ID, el nombre y el correo de la base
            usuario = make_unique<Usuario>(
                atoi(fila[0]),
                fila[1] ? fila[1] : "",
                fila[2] ? fila[2] : ""
            );
        }
        catch (const exception& e)
        {
            cerr << "Error al leer usuario: " << e.what() << endl;
        }
    }

    mysql_free_result(resultado);

    return usuario;
}
