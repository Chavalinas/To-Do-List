#ifndef VALIDACIONES_H
#define VALIDACIONES_H

#include <string>
#include <stdexcept>

// Limites de texto (iguales en consola e interfaz).
const std::size_t MAX_TITULO = 100;
const std::size_t MAX_DESCRIPCION = 1000;
const std::size_t MIN_CONTRASENA = 8;

// Permite distinguir el cierre de entrada de un dato incorrecto
class EntradaCerrada : public std::runtime_error
{
public:
    EntradaCerrada()
        : std::runtime_error(
            "Entrada cerrada. Saliendo del programa."
        )
    {
    }
};

// ---------- Lectura desde consola ----------

// Pide un entero entre minimo y maximo
int leerEntero(
    const std::string& mensaje,
    int minimo,
    int maximo
);

// Pide texto obligatorio
std::string leerTextoNoVacio(
    const std::string& mensaje,
    std::size_t maxLargo = MAX_TITULO
);

// Permite dejar el texto vacio con Enter
std::string leerTextoOpcional(
    const std::string& mensaje,
    std::size_t maxLargo = MAX_DESCRIPCION
);

// Lee la linea tal cual: NO quita espacios (para contrasenas)
std::string leerContrasena(
    const std::string& mensaje
);

// Acepta s/si y n/no, sin distinguir mayusculas
bool confirmar(
    const std::string& mensaje
);

// ---------- Utilidades de texto ----------

// Quita espacios al inicio y al final
std::string recortarEspacios(const std::string& texto);

// Cuenta caracteres reales (una letra con acento cuenta como 1)
std::size_t contarCaracteres(const std::string& texto);

// ---------- Validaciones de tareas ----------

// Permite fecha vacia o dia/mes/anio.
// Se permiten fechas atrasadas (solo se revisa que la fecha exista)
bool validarFechaLimite(
    const std::string& nuevaFecha
);

// Lanza invalid_argument("La tarea necesita un titulo") si esta vacio
// o tiene solo espacios, o si pasa de MAX_TITULO caracteres
void validarTitulo(const std::string& titulo);

// Lanza invalid_argument si pasa de MAX_DESCRIPCION caracteres
void validarDescripcion(const std::string& descripcion);

// ---------- Validaciones de usuarios ----------

// No vacio ni solo espacios
bool validarNombreUsuario(const std::string& nombre);

// Formato basico de correo: usuario@dominio.ext
bool validarCorreo(const std::string& correo);

// Al menos MIN_CONTRASENA caracteres (los espacios cuentan)
bool validarContrasena(const std::string& contrasena);

#endif
