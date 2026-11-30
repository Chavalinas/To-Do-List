#include "TareaSinFecha.h"

using namespace std;

TareaSinFecha::TareaSinFecha(
    const string& titulo,
    const string& descripcion,
    bool prioritaria
)
    : Tarea(titulo, descripcion, prioritaria)
{
}

// Sobrecarga del constructor: con fecha de creacion ya obtenida.
TareaSinFecha::TareaSinFecha(
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaCreacion
)
    : Tarea(titulo, descripcion, prioritaria, fechaCreacion)
{
}

bool TareaSinFecha::tieneFechaLimite() const
{
    return false;
}

string TareaSinFecha::textoFechaLimite() const
{
    return "Sin fecha limite";
}

// Sin fecha limite, nunca se vence.
bool TareaSinFecha::estaVencida() const
{
    return false;
}

string TareaSinFecha::obtenerTipo() const
{
    return "Sin fecha limite";
}
