#pragma once
#include "../basedao.h"
#include "../../codigo/Usuarios/Usuario.h"
#include <string>
#include <memory>

// Registro e inicio de sesion en MySQL.
//
// Tabla que usa (ajustar los nombres si la base usa otros):
//   usuario(id_usuario INT AUTO_INCREMENT PRIMARY KEY,
//           nombre VARCHAR(100),
//           correo VARCHAR(255) UNIQUE,
//           contrasena CHAR(64))      -- hash SHA-256, nunca texto plano
class UsuarioDAO
{
    private:
        BaseDAO& db;

    public:
        UsuarioDAO(BaseDAO& conexion);

        // true si ya hay una cuenta con ese correo.
        bool existeCorreo(const std::string& correo);

        // Regresa el ID del usuario nuevo, o -1 si fallo.
        int registrar(const std::string& nombre,
                      const std::string& correo,
                      const std::string& contrasena);

        // Regresa el usuario si el correo y la contrasena coinciden,
        // o nullptr si no ("Correo o contrasena incorrectos").
        std::unique_ptr<Usuario> iniciarSesion(const std::string& correo,
                                               const std::string& contrasena);
};
