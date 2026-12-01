#include "Listatareas.h"
#include "../Clases Tareas/TareaSinFecha.h"
#include "../Clases Tareas/TareaConFecha.h"

#include <stdexcept>
#include <utility>
#include <algorithm>

using namespace std;

// CONSTRUCTOR
ListaTareas::ListaTareas()
{
    siguienteId = 1;
}

// CREAR TAREA DEL TIPO CORRECTO
// La fecha limite decide que clase hija se crea.
unique_ptr<Tarea> ListaTareas::crearTarea(
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaLimite
)
{
    if (fechaLimite.empty())
    {
        return make_unique<TareaSinFecha>(
            titulo,
            descripcion,
            prioritaria
        );
    }

    return make_unique<TareaConFecha>(
        titulo,
        descripcion,
        fechaLimite,
        prioritaria
    );
}

// BUSCAR POSICION EN EL VECTOR
int ListaTareas::buscarPosicion(int id) const
{
    for (size_t i = 0; i < tareas.size(); i++)
    {
        if (tareas[i]->obtenerId() == id)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

// AÑADIR TAREA
int ListaTareas::agregarTarea(unique_ptr<Tarea> tarea)
{
    if (!tarea)
    {
        throw invalid_argument(
            "No se puede agregar una tarea nula."
        );
    }

    // Si no trae ID, se le asigna el siguiente.
    if (tarea->obtenerId() == 0)
    {
        tarea->asignarId(siguienteId);
    }

    int id = tarea->obtenerId();

    if (buscarPosicion(id) != -1)
    {
        throw invalid_argument(
            "Ya existe una tarea con ese ID."
        );
    }

    // El siguiente ID siempre queda despues del mas grande,
    // asi nunca se repite un ID (aunque venga de la base de datos).
    if (id >= siguienteId)
    {
        siguienteId = id + 1;
    }

    tareas.push_back(move(tarea));

    return id;
}

// BUSCAR TAREA
Tarea* ListaTareas::buscarTarea(int id) const
{
    int posicion = buscarPosicion(id);

    if (posicion == -1)
    {
        return nullptr;
    }

    return tareas[posicion].get();
}

bool ListaTareas::existeTarea(int id) const
{
    return buscarPosicion(id) != -1;
}

int ListaTareas::obtenerUltimoId() const
{
    return siguienteId - 1;
}

// EDITAR TAREA
// Se crea un objeto nuevo con los datos nuevos (los constructores validan).
// Si algo falla, la tarea original queda igual.
unique_ptr<Tarea> ListaTareas::crearVersionEditada(
    int id,
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaLimite
) const
{
    Tarea* original = buscarTarea(id);

    if (!original)
    {
        return nullptr;
    }

    unique_ptr<Tarea> editada;

    // Se conserva la fecha de creacion original.
    if (fechaLimite.empty())
    {
        editada = make_unique<TareaSinFecha>(
            titulo,
            descripcion,
            prioritaria,
            original->obtenerFechaCreacion()
        );
    }
    else
    {
        editada = make_unique<TareaConFecha>(
            titulo,
            descripcion,
            fechaLimite,
            prioritaria,
            original->obtenerFechaCreacion()
        );
    }

    // Se conservan ID, estado y papelera.
    editada->asignarId(original->obtenerId());
    editada->modificarEstado(original->obtenerEstado());

    if (original->estaEnPapelera())
    {
        editada->mandarAPapelera();
    }

    return editada;
}

bool ListaTareas::reemplazarTarea(unique_ptr<Tarea> nueva)
{
    if (!nueva)
    {
        return false;
    }

    int posicion = buscarPosicion(nueva->obtenerId());

    if (posicion == -1)
    {
        return false;
    }

    tareas[posicion] = move(nueva);

    return true;
}

bool ListaTareas::editarTarea(
    int id,
    const string& titulo,
    const string& descripcion,
    bool prioritaria,
    const string& fechaLimite
)
{
    unique_ptr<Tarea> editada = crearVersionEditada(
        id,
        titulo,
        descripcion,
        prioritaria,
        fechaLimite
    );

    return reemplazarTarea(move(editada));
}

// CAMBIAR ESTADO
bool ListaTareas::cambiarEstado(
    int id,
    Estado nuevoEstado
)
{
    Tarea* tarea = buscarTarea(id);

    if (!tarea || tarea->estaEnPapelera())
    {
        return false;
    }

    tarea->modificarEstado(nuevoEstado);

    return true;
}

// PAPELERA
bool ListaTareas::moverAPapelera(int id)
{
    Tarea* tarea = buscarTarea(id);

    if (!tarea || tarea->estaEnPapelera())
    {
        return false;
    }

    tarea->mandarAPapelera();

    return true;
}

bool ListaTareas::recuperar(int id)
{
    Tarea* tarea = buscarTarea(id);

    if (!tarea || !tarea->estaEnPapelera())
    {
        return false;
    }

    tarea->sacarDePapelera();

    return true;
}

// Los IDs de las demas tareas se conservan.
bool ListaTareas::eliminarPermanente(int id)
{
    int posicion = buscarPosicion(id);

    if (posicion == -1 || !tareas[posicion]->estaEnPapelera())
    {
        return false;
    }

    tareas.erase(tareas.begin() + posicion);

    return true;
}

vector<Tarea*> ListaTareas::obtenerPapelera() const
{
    vector<Tarea*> papelera;

    for (size_t i = 0; i < tareas.size(); i++)
    {
        if (tareas[i]->estaEnPapelera())
        {
            papelera.push_back(tareas[i].get());
        }
    }

    return papelera;
}

// LISTADOS
// Cada listado se ordena con std::sort usando la sobrecarga de <.
vector<Tarea*> ListaTareas::obtenerTareas(
    FiltroTareas filtro
) const
{
    vector<Tarea*> vista;

    for (size_t i = 0; i < tareas.size(); i++)
    {
        Tarea* tarea = tareas[i].get();

        if (tarea->estaEnPapelera())
        {
            continue;
        }

        bool cumple = true;

        if (filtro == FiltroTareas::CON_FECHA)
        {
            cumple = tarea->tieneFechaLimite();
        }
        else if (filtro == FiltroTareas::PRIORITARIAS)
        {
            cumple = tarea->esPrioritaria();
        }
        else if (filtro == FiltroTareas::PRIORITARIAS_CON_FECHA)
        {
            // Deben cumplir las dos condiciones.
            cumple = tarea->tieneFechaLimite() && tarea->esPrioritaria();
        }

        if (cumple)
        {
            vista.push_back(tarea);
        }
    }

    // Orden natural: por ID (sobrecarga de < en Tarea).
    sort(
        vista.begin(),
        vista.end(),
        [](const Tarea* a, const Tarea* b)
        {
            return *a < *b;
        }
    );

    // Los listados con fecha se ordenan por fecha limite
    // (sobrecarga de < en TareaConFecha). Aqui todas tienen fecha.
    if (filtro == FiltroTareas::CON_FECHA ||
        filtro == FiltroTareas::PRIORITARIAS_CON_FECHA)
    {
        stable_sort(
            vista.begin(),
            vista.end(),
            [](const Tarea* a, const Tarea* b)
            {
                const TareaConFecha* fa = dynamic_cast<const TareaConFecha*>(a);
                const TareaConFecha* fb = dynamic_cast<const TareaConFecha*>(b);

                return *fa < *fb;
            }
        );
    }

    return vista;
}

// TAREAS POR ESTADO (una columna del tablero)
vector<Tarea*> ListaTareas::obtenerPorEstado(Estado estado) const
{
    vector<Tarea*> vista = obtenerTareas(FiltroTareas::TODAS);
    vector<Tarea*> resultado;

    for (size_t i = 0; i < vista.size(); i++)
    {
        if (vista[i]->obtenerEstado() == estado)
        {
            resultado.push_back(vista[i]);
        }
    }

    return resultado;
}

// CONTADORES
int ListaTareas::cantidad() const
{
    int total = 0;

    for (size_t i = 0; i < tareas.size(); i++)
    {
        if (!tareas[i]->estaEnPapelera())
        {
            total++;
        }
    }

    return total;
}

int ListaTareas::cantidadPorEstado(Estado estado) const
{
    int total = 0;

    for (size_t i = 0; i < tareas.size(); i++)
    {
        if (!tareas[i]->estaEnPapelera() &&
            tareas[i]->obtenerEstado() == estado)
        {
            total++;
        }
    }

    return total;
}

int ListaTareas::cantidadCompletadas() const
{
    return cantidadPorEstado(Estado::COMPLETADO);
}

// PROGRESO: completadas / total * 100.
int ListaTareas::porcentajeProgreso() const
{
    int total = cantidad();

    if (total == 0)
    {
        return 0;
    }

    // Se suma la mitad del total para redondear en lugar de truncar.
    return (cantidadCompletadas() * 100 + total / 2) / total;
}

// RESUMEN: "X tareas · Y completadas"
string ListaTareas::textoResumen() const
{
    int total = cantidad();
    int completadas = cantidadCompletadas();

    string textoTareas = (total == 1) ? " tarea" : " tareas";
    string textoCompletadas = (completadas == 1) ? " completada" : " completadas";

    return to_string(total) + textoTareas
        + " · "
        + to_string(completadas) + textoCompletadas;
}

void ListaTareas::limpiar()
{
    tareas.clear();
    siguienteId = 1;
}
