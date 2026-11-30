#include "Usuario.h"
#include "../Validaciones y Mensajes/Validaciones.h"

#include <stdexcept>

using namespace std;

Usuario::Usuario(
    int id,
    const string& nombre,
    const string& correo
)
{
    if (!validarNombreUsuario(nombre))
    {
        throw invalid_argument("Escribe un nombre de usuario");
    }

    if (!validarCorreo(correo))
    {
        throw invalid_argument("Escribe un correo valido");
    }

    this->id = id;
    this->nombre = recortarEspacios(nombre);
    this->correo = recortarEspacios(correo);
}

int Usuario::obtenerId() const
{
    return id;
}

string Usuario::obtenerNombre() const
{
    return nombre;
}

string Usuario::obtenerCorreo() const
{
    return correo;
}
