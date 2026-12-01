#include "menusesion.h"

#include "../Validaciones y Mensajes/Validaciones.h"
#include "../Validaciones y Mensajes/mensajes.h"

#include <string>
#include <exception>

using namespace std;

// Pide un entero y repite si el dato no es valido.
static int pedirOpcion(int maximo)
{
    while (true)
    {
        try
        {
            return leerEntero("\nSelecciona una opcion: ", 1, maximo);
        }
        catch (const EntradaCerrada&)
        {
            throw;
        }
        catch (const exception& e)
        {
            mensajes::showmessage(string("\n") + e.what() + "\n");
        }
    }
}

// Lee texto (puede quedar vacio; quien lo llama lo valida).
static string pedirTexto(const string& mensaje)
{
    while (true)
    {
        try
        {
            return leerTextoOpcional(mensaje, MAX_DESCRIPCION);
        }
        catch (const EntradaCerrada&)
        {
            throw;
        }
        catch (const exception& e)
        {
            mensajes::showmessage(string("\n") + e.what() + "\n");
        }
    }
}

MenuSesion::MenuSesion(UsuarioDAO& usuarios)
    : usuarios(usuarios)
{
}

unique_ptr<Usuario> MenuSesion::ejecutar()
{
    while (true)
    {
        mensajes::showmessage(
            "\n========== TO-DO LIST ==========\n"
            "\n1. Iniciar sesion\n"
            "2. Registrarse\n"
            "3. Salir del programa\n"
        );

        int opcion = pedirOpcion(3);

        unique_ptr<Usuario> usuario = nullptr;

        if (opcion == 1)
        {
            usuario = iniciarSesion();
        }
        else if (opcion == 2)
        {
            usuario = registrarse();
        }
        else
        {
            return nullptr;
        }

        if (usuario)
        {
            return usuario;
        }
    }
}

// INICIAR SESION
unique_ptr<Usuario> MenuSesion::iniciarSesion()
{
    mensajes::showmessage("\nINICIAR SESION\n\n");

    string correo = pedirTexto("Correo: ");
    string contrasena = leerContrasena("Contrasena: ");

    // Se señalan los campos vacios.
    if (correo.empty() || contrasena.empty())
    {
        if (correo.empty())
        {
            mensajes::showmessage("\nEscribe tu correo.\n");
        }

        if (contrasena.empty())
        {
            mensajes::showmessage("Escribe tu contrasena.\n");
        }

        return nullptr;
    }

    unique_ptr<Usuario> usuario = usuarios.iniciarSesion(correo, contrasena);

    if (!usuario)
    {
        mensajes::showmessage("\nCorreo o contraseña incorrectos\n");
    }

    return usuario;
}

// REGISTRARSE
unique_ptr<Usuario> MenuSesion::registrarse()
{
    mensajes::showmessage("\nREGISTRARSE\n\n");

    string nombre = pedirTexto("Nombre de usuario: ");

    if (!validarNombreUsuario(nombre))
    {
        mensajes::showmessage("\nEscribe un nombre de usuario.\n");
        return nullptr;
    }

    string correo = pedirTexto("Correo: ");

    if (!validarCorreo(correo))
    {
        mensajes::showmessage(
            "\nEscribe un correo valido (ejemplo: nombre@correo.com).\n"
        );
        return nullptr;
    }

    if (usuarios.existeCorreo(correo))
    {
        mensajes::showmessage("\nEse correo ya esta registrado.\n");
        return nullptr;
    }

    // La contrasena no se recorta: los espacios cuentan.
    string contrasena = leerContrasena(
        "Contrasena (minimo 8 caracteres): "
    );

    if (!validarContrasena(contrasena))
    {
        mensajes::showmessage(
            "\nLa contrasena debe tener al menos 8 caracteres.\n"
        );
        return nullptr;
    }

    int id = usuarios.registrar(nombre, correo, contrasena);

    if (id == -1)
    {
        mensajes::showmessage(
            "\nNo se pudo crear la cuenta. Inténtalo de nuevo\n"
        );
        return nullptr;
    }

    mensajes::showmessage("\nCuenta creada correctamente.\n");

    return make_unique<Usuario>(id, nombre, correo);
}
