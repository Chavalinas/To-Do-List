#pragma once
#include "../basedao.h"
#include "../../codigo/Usuarios/Usuario.h"
#include <string>
#include <memory>

// Registro e inicio de sesion en MySQL.
//
// Tabla que usa:
//   usuario(id_usuario INT AUTO_INCREMENT PRIMARY KEY,
//           nombre_usuario VARCHAR(100),
//           correo VARCHAR(150) UNIQUE,
//           contrasena_hash VARCHAR(255))   -- hash SHA-256, nunca texto plano
class UsuarioDAO
{
    private:
        // Referencia a la conexion (es la misma que usa TareaDAO)
        BaseDAO& db;

    public:
        // Constructor: recibe la conexion con la que va a trabajar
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
