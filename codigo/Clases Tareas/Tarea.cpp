#include "Tarea.h"
#include "fecha.h"
#include "../Validaciones y Mensajes/mensajes.h"
#include "../Validaciones y Mensajes/Validaciones.h"

#include <sstream>
#include <stdexcept>

using namespace std;

// Cambia los numeros a estados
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

// fecha actual
string Tarea::fechaActual()
{
    return Fecha::hoy().aTexto();
}

// contenido de una tarea (constructor, datos que llegan de la tarea de un usuario)
Tarea::Tarea(
    const string& titulo,
    const string& descripcion,
    bool prioritaria
)
    : Tarea(titulo, descripcion, prioritaria, fechaActual())
{
}

// constructor (los datos que se guardan de la tarea de un usuario)
Tarea::Tarea(
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaCreacion
)
{
    validarTitulo(titulo);
    validarDescripcion(descripcion);

    // atributos ()
    this->titulo = recortarEspacios(titulo);
    this->descripcion = descripcion;
    this->prioritaria = prioritaria;
    this->fechaCreacion = fechaCreacion;
    this->estado = Estado::PENDIENTE;
    this->enPapelera = false;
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

// funcion INTERFAZ
bool Tarea::seVeVencida() const
{
    return estaVencida() && estado != Estado::COMPLETADO;
}

// UNA TAREA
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
