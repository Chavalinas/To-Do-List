#include "GestorTareas.h"

#include <memory>
#include <utility>
#include <vector>

using namespace std;

// Constructor 
GestorTareas::GestorTareas(
    RepositorioTareas* repositorio,
    int idUsuario
)
{
    
    this->repositorio = repositorio;
    this->idUsuario = idUsuario;
}

bool GestorTareas::tieneBaseDeDatos() const
{
    return repositorio != nullptr;
}

const ListaTareas& GestorTareas::obtenerLista() const
{
    return lista;
}

// INICIAR SESION
void GestorTareas::iniciarSesion(RepositorioTareas* repositorio, int idUsuario)
{
    lista.limpiar();
    this->repositorio = repositorio;
    this->idUsuario = idUsuario;
}

// CARGAR TAREAS DE LA BASE
bool GestorTareas::cargar()
{
    lista.limpiar();

    if (!repositorio)
    {
        return true;
    }

    vector<unique_ptr<Tarea>> tablero = repositorio->obtenerTareas(idUsuario);

    for (size_t i = 0; i < tablero.size(); i++)
    {
        lista.agregarTarea(move(tablero[i]));
    }

    vector<unique_ptr<Tarea>> papelera = repositorio->obtenerPapelera(idUsuario);

    for (size_t i = 0; i < papelera.size(); i++)
    {
        papelera[i]->mandarAPapelera();
        lista.agregarTarea(move(papelera[i]));
    }

    return true;
}

// CREAR
int GestorTareas::crear(
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaLimite
)
{
    // Lanza invalid_argument si algun dato no es valido.
    unique_ptr<Tarea> nueva = ListaTareas::crearTarea(
        titulo,
        descripcion,
        prioritaria,
        fechaLimite
    );

    if (repositorio)
    {
        int id = repositorio->insertar(*nueva, idUsuario);

        if (id == -1)
        {
            return -1;
        }

        // El ID lo decide la base de datos.
        nueva->asignarId(id);
    }

    return lista.agregarTarea(move(nueva));
}

// EDITAR
bool GestorTareas::editar(
    int id,
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaLimite
)
{
    // Copia con los datos nuevos; la original no cambia todavia.
    unique_ptr<Tarea> editada = lista.crearVersionEditada(
        id,
        titulo,
        descripcion,
        prioritaria,
        fechaLimite
    );

    if (!editada)
    {
        return false;
    }

    if (repositorio && !repositorio->actualizarTarea(*editada, idUsuario))
    {
        return false;
    }

    return lista.reemplazarTarea(move(editada));
}

// MOVER DE COLUMNA
bool GestorTareas::mover(int id, Estado nuevoEstado)
{
    Tarea* tarea = lista.buscarTarea(id);

    if (!tarea || tarea->estaEnPapelera())
    {
        return false;
    }

    // Soltarla en su misma columna no cambia nada.
    if (tarea->obtenerEstado() == nuevoEstado)
    {
        return true;
    }

    Estado anterior = tarea->obtenerEstado();

    lista.cambiarEstado(id, nuevoEstado);

    if (repositorio && !repositorio->actualizarTarea(*tarea, idUsuario))
    {
        // Si la base fallo, se regresa a como estaba.
        lista.cambiarEstado(id, anterior);
        return false;
    }

    return true;
}

// PAPELERA
bool GestorTareas::mandarAPapelera(int id)
{
    Tarea* tarea = lista.buscarTarea(id);

    if (!tarea || tarea->estaEnPapelera())
    {
        return false;
    }

    if (repositorio && !repositorio->moverAPapelera(id, idUsuario))
    {
        return false;
    }

    return lista.moverAPapelera(id);
}

bool GestorTareas::recuperar(int id)
{
    Tarea* tarea = lista.buscarTarea(id);

    if (!tarea || !tarea->estaEnPapelera())
    {
        return false;
    }

    if (repositorio && !repositorio->recuperar(id, idUsuario))
    {
        return false;
    }

    return lista.recuperar(id);
}

bool GestorTareas::eliminarPermanente(int id)
{
    Tarea* tarea = lista.buscarTarea(id);

    if (!tarea || !tarea->estaEnPapelera())
    {
        return false;
    }

    if (repositorio && !repositorio->eliminarTarea(id, idUsuario))
    {
        return false;
    }

    return lista.eliminarPermanente(id);
}

// CERRAR SESION
void GestorTareas::cerrarSesion()
{
    lista.limpiar();
    repositorio = nullptr;
    idUsuario = 0;
}
