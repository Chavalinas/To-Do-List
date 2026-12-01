#include "TareaConFecha.h"
#include "fecha.h"
#include "../Validaciones y Mensajes/Validaciones.h"

#include <stdexcept>

using namespace std;

TareaConFecha::TareaConFecha(
    const string& titulo,
    const string& descripcion,
    const string& fechaLimite,
    bool prioritaria
)
    : TareaConFecha(
        titulo,
        descripcion,
        fechaLimite,
        prioritaria,
        Tarea::fechaActual()
    )
{
}

// Sobrecarga del constructor: con fecha de creacion ya obtenida.
TareaConFecha::TareaConFecha(
    const string& titulo,
    const string& descripcion,
    const string& fechaLimite,
    bool prioritaria,
    const string& fechaCreacion
)
    : Tarea(titulo, descripcion, prioritaria, fechaCreacion)
{
    if (!modificarFechaLimite(fechaLimite))
    {
        throw invalid_argument(
            "Fecha limite invalida."
        );
    }
}

// Getter
string TareaConFecha::obtenerFechaLimite() const
{
    return fechaLimite;
}

// Modificador
bool TareaConFecha::modificarFechaLimite(const string& nuevaFecha)
{
    // Esta tarea siempre necesita una fecha limite.
    if (nuevaFecha.empty())
    {
        return false;
    }

    if (!validarFechaLimite(nuevaFecha))
    {
        return false;
    }

    // Se guarda siempre con el mismo formato dd/mm/aaaa.
    fechaLimite = Fecha::desdeTexto(nuevaFecha).aTexto();

    return true;
}

// Sobrecarga de <: compara las fechas limite.
bool TareaConFecha::operator<(const TareaConFecha& otra) const
{
    Fecha esta = Fecha::desdeTexto(fechaLimite);
    Fecha laOtra = Fecha::desdeTexto(otra.fechaLimite);

    if (esta == laOtra)
    {
        // Misma fecha: se usa el orden de Tarea (por ID).
        return Tarea::operator<(otra);
    }

    return esta < laOtra;
}

bool TareaConFecha::tieneFechaLimite() const
{
    return true;
}

string TareaConFecha::textoFechaLimite() const
{
    return fechaLimite;
}

// Las fechas de hoy vencen al terminar el dia.
bool TareaConFecha::estaVencida() const
{
    return Fecha::desdeTexto(fechaLimite) < Fecha::hoy();
}

string TareaConFecha::obtenerTipo() const
{
    return "Con fecha limite";
}
