#pragma once

#include <vector>
#include <memory>
#include <string>

#include "../Clases Tareas/Tarea.h"

// Opciones para listar y exportar tareas.
enum class FiltroTareas
{
    TODAS,                  // Todas las tareas
    CON_FECHA,              // Tareas con fecha limite
    PRIORITARIAS,           // Tareas con prioridad
    PRIORITARIAS_CON_FECHA  // Con fecha limite Y prioridad (las dos)
};

// Guarda y administra todas las tareas (las del tablero y las de la papelera).
// Todo lo que cuenta o lista tareas del tablero ignora la papelera.
class ListaTareas
{
private:
    std::vector<std::unique_ptr<Tarea>> tareas;

    // Siguiente ID que se asigna cuando la tarea no trae uno.
    int siguienteId;

    // Posicion de la tarea en el vector, o -1 si no existe.
    int buscarPosicion(int id) const;

public:
    ListaTareas();

    // Crea una TareaSinFecha si fechaLimite esta vacia,
    // o una TareaConFecha si trae fecha.
    // Lanza invalid_argument si algun dato no es valido.
    static std::unique_ptr<Tarea> crearTarea(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    // ---------- Agregar y buscar ----------

    // Si la tarea ya trae ID (por ejemplo, de la base de datos) se respeta;
    // si no, la lista le asigna uno. Regresa el ID de la tarea.
    int agregarTarea(std::unique_ptr<Tarea> tarea);

    Tarea* buscarTarea(int id) const;
    bool existeTarea(int id) const;
    int obtenerUltimoId() const;

    // ---------- Editar ----------

    // Crea una copia de la tarea con los datos nuevos, SIN cambiar la original.
    // Conserva ID, fecha de creacion, estado y papelera.
    // Si se agrega o quita la fecha limite, la copia es del otro tipo.
    // Regresa nullptr si no existe; lanza invalid_argument si un dato no es valido.
    std::unique_ptr<Tarea> crearVersionEditada(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    ) const;

    // Cambia la tarea que tiene el mismo ID por la nueva.
    bool reemplazarTarea(std::unique_ptr<Tarea> nueva);

    // crearVersionEditada + reemplazarTarea en un solo paso.
    // Si un dato no es valido, lanza invalid_argument y la tarea no cambia.
    bool editarTarea(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    // No cambia tareas que esten en la papelera.
    bool cambiarEstado(int id, Estado nuevoEstado);

    // ---------- Papelera ----------

    bool moverAPapelera(int id);

    // La tarea regresa a la columna del estado que tenia.
    bool recuperar(int id);

    // Solo borra tareas que ya estan en la papelera.
    bool eliminarPermanente(int id);

    std::vector<Tarea*> obtenerPapelera() const;

    // ---------- Listados (sin papelera) ----------

    // Tareas que cumplen el filtro, en orden de ID.
    // Las que tienen fecha se ordenan por fecha limite (la mas cercana primero).
    std::vector<Tarea*> obtenerTareas(FiltroTareas filtro) const;

    // Tareas de una columna, en orden de creacion.
    std::vector<Tarea*> obtenerPorEstado(Estado estado) const;

    // ---------- Contadores (sin papelera) ----------

    int cantidad() const;
    int cantidadCompletadas() const;
    int cantidadPorEstado(Estado estado) const;

    // completadas / total * 100, redondeado. 0 si no hay tareas.
    int porcentajeProgreso() const;

    // "X tareas · Y completadas"
    std::string textoResumen() const;

    // Borra todo (por ejemplo, al cerrar sesion).
    void limpiar();
};
