#pragma once

#include <memory>

#include "../../Base de datos/UsuarioDAO/usuariodao.h"
#include "../Usuarios/Usuario.h"

// Pantalla de inicio en consola: iniciar sesion o registrarse.
// Sin sesion iniciada no se puede entrar al tablero.
class MenuSesion
{
private:
    UsuarioDAO& usuarios;

    std::unique_ptr<Usuario> iniciarSesion();
    std::unique_ptr<Usuario> registrarse();

public:
    explicit MenuSesion(UsuarioDAO& usuarios);

    // Regresa el usuario que inicio sesion,
    // o nullptr si eligio salir del programa.
    std::unique_ptr<Usuario> ejecutar();
};
