#pragma once

#include <string>

// Datos de la cuenta que inicio sesion.
// La contrasena NUNCA se guarda en este objeto: solo se usa
// al registrarse o iniciar sesion y se guarda cifrada en la base.
class Usuario
{
private:
    int id;
    std::string nombre;
    std::string correo;

public:
    // Lanza invalid_argument si el nombre esta vacio
    // o el correo no tiene un formato valido.
    Usuario(
        int id,
        const std::string& nombre,
        const std::string& correo
    );

    int obtenerId() const;
    std::string obtenerNombre() const;
    std::string obtenerCorreo() const;
};
