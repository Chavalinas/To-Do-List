#include "Tarea.h"
#include "../fecha.h"
#include "../Validaciones y Mensajes/mensajes.h"
#include "../Validaciones y Mensajes/Validaciones.h"

#include <sstream>
#include <stdexcept>

using namespace std;

Estado estadoDesdeEntero(int valor)
{
    if (valor == 0)
    {
        return Estado::PENDIENTE;
    }

    if (valor == 1)
    {
        return Estado::EN_PROCESO;
    }

    if (valor == 2)
    {
        return Estado::COMPLETADO;
    }

    throw invalid_argument("Estado invalido.");
}

// Funcion para obtener la fecha actual automaticamente.
string Tarea::fechaActual()
{
    return Fecha::hoy().aTexto();
}

Tarea::Tarea(
    const string& titulo,
    const string& descripcion,
    bool prioritaria
)
    : Tarea(titulo, descripcion, prioritaria, fechaActual())
{
}

Tarea::Tarea(
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaCreacion
)
{
    // Lanzan invalid_argument si el titulo o la descripcion no son validos.
    validarTitulo(titulo);
    validarDescripcion(descripcion);

    // El titulo se guarda sin espacios al inicio ni al final.
    this->titulo = recortarEspacios(titulo);
    this->descripcion = descripcion;
    this->prioritaria = prioritaria;
    this->fechaCreacion = fechaCreacion;

    // Toda tarea nueva empieza como pendiente y fuera de la papelera.
    this->estado = Estado::PENDIENTE;
    this->enPapelera = false;

    // El ID lo asigna ListaTareas (o la base de datos).
    this->id = 0;
}

// Getters
string Tarea::obtenerTitulo() const
{
    return titulo;
}

string Tarea::obtenerDescripcion() const
{
    return descripcion;
}

Estado Tarea::obtenerEstado() const
{
    return estado;
}

string Tarea::obtenerFechaCreacion() const
{
    return fechaCreacion;
}

int Tarea::obtenerId() const
{
    return id;
}

bool Tarea::esPrioritaria() const
{
    return prioritaria;
}

bool Tarea::estaEnPapelera() const
{
    return enPapelera;
}

// Modificadores
// Si el nuevo titulo no es valido, lanza invalid_argument
// y se conserva el titulo anterior.
void Tarea::modificarTitulo(const string& nuevoTitulo)
{
    validarTitulo(nuevoTitulo);

    titulo = recortarEspacios(nuevoTitulo);
}

void Tarea::modificarDescripcion(const string& nuevaDescripcion)
{
    validarDescripcion(nuevaDescripcion);

    descripcion = nuevaDescripcion;
}

void Tarea::modificarEstado(Estado nuevoEstado)
{
    estado = nuevoEstado;
}

void Tarea::modificarPrioridad(bool nuevaPrioridad)
{
    prioritaria = nuevaPrioridad;
}

// El ID se asigna una sola vez.
void Tarea::asignarId(int nuevoId)
{
    if (id == 0)
    {
        id = nuevoId;
    }
}

// Papelera: el estado no se toca, para poder regresarla a su columna.
void Tarea::mandarAPapelera()
{
    enPapelera = true;
}

void Tarea::sacarDePapelera()
{
    enPapelera = false;
}

// Compara por ID para ordenar con std::sort.
bool Tarea::operator<(const Tarea& otra) const
{
    return id < otra.id;
}

bool Tarea::seVeVencida() const
{
    return estaVencida() && estado != Estado::COMPLETADO;
}

// Muestra los datos de cualquier tarea.
// textoFechaLimite() y obtenerTipo() son virtuales:
// cada hija entrega su propia version.
void Tarea::mostrar() const
{
    string textoDescripcion = descripcion;

    if (textoDescripcion.empty())
    {
        textoDescripcion = "Sin descripcion";
    }

    ostringstream oss;

    oss << "\nID: " << id
        << "\nTipo: " << obtenerTipo()
        << "\nTitulo: " << titulo
        << "\nDescripcion: " << textoDescripcion
        << "\nEstado: " << estadoATexto(estado)
        << "\nPrioridad: " << prioridadATexto(prioritaria)
        << "\nFecha de creacion: " << fechaCreacion
        << "\nFecha limite: " << textoFechaLimite();

    if (seVeVencida())
    {
        oss << " (vencida)";
    }

    oss << "\n";

    mensajes::showmessage(oss.str());
}
