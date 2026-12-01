#pragma once

#include <memory>
#include <vector>

#include "../codigo/Clases Tareas/Tarea.h"

// Interfaz (clase abstracta) de "donde se guardan las tareas".
// TareaDAO la implementa con MySQL.
// GestorTareas solo conoce esta interfaz, asi puede funcionar
// con la base de datos o sin ella (por ejemplo, en las pruebas).
class RepositorioTareas
{
public:
    // Guarda una tarea nueva. Regresa el ID generado, o -1 si fallo.
    virtual int insertar(const Tarea& tarea, int id_usuario) = 0;

    // Guarda los cambios de una tarea (datos y estado).
    virtual bool actualizarTarea(const Tarea& tarea, int id_usuario) = 0;

    // Papelera.
    virtual bool moverAPapelera(int id_tarea, int id_usuario) = 0;
    virtual bool recuperar(int id_tarea, int id_usuario) = 0;

    // Borra la tarea para siempre.
    virtual bool eliminarTarea(int id_tarea, int id_usuario) = 0;

    // Tareas del tablero (fuera de la papelera).
    virtual std::vector<std::unique_ptr<Tarea>> obtenerTareas(int id_usuario) = 0;

    // Tareas que estan en la papelera.
    virtual std::vector<std::unique_ptr<Tarea>> obtenerPapelera(int id_usuario) = 0;

    virtual ~RepositorioTareas() = default;
};
