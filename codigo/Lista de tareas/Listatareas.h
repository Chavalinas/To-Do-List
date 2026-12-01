#pragma once

#include <vector>
#include <memory>
#include <string>

#include "../Clases Tareas/Tarea.h"

// Filtro para obtener tareas de la lista
enum class FiltroTareas
{
    TODAS,                  
    CON_FECHA,             
    PRIORITARIAS,         
    PRIORITARIAS_CON_FECHA 
};

// Clase base ---
class ListaTareas
{
private:

    std::vector<std::unique_ptr<Tarea>> tareas; // vector de punteros de tareas

    int siguienteId;
    int buscarPosicion(int id) const;

public:
    ListaTareas();

    static std::unique_ptr<Tarea> crearTarea(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    // Funciones para agregar y buscar 
    int agregarTarea(std::unique_ptr<Tarea> tarea);

    Tarea* buscarTarea(int id) const;
    bool existeTarea(int id) const;
    int obtenerUltimoId() const;

    // Funciones para editar 
    std::unique_ptr<Tarea> crearVersionEditada(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    ) const;

    bool reemplazarTarea(std::unique_ptr<Tarea> nueva);

    bool editarTarea(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    bool cambiarEstado(int id, Estado nuevoEstado);

    // Papelera 
    bool moverAPapelera(int id);
    bool recuperar(int id);
    bool eliminarPermanente(int id);

    std::vector<Tarea*> obtenerPapelera() const;

    // Listados (sin papelera) 
    std::vector<Tarea*> obtenerTareas(FiltroTareas filtro) const;
    std::vector<Tarea*> obtenerPorEstado(Estado estado) const;

    // Contadores (sin papelera) 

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
