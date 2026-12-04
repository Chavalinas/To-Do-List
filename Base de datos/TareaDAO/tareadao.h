#pragma once
#include "../../codigo/Clases Tareas/Tarea.h"
#include "../basedao.h"
#include "../repositoriotareas.h"
#include <string>
#include <vector>
#include <memory>

using namespace std;

// Guarda las tareas en MySQL.
// Implementa la interfaz RepositorioTareas para que GestorTareas la use.
// Guarda y lee las tareas en MySQL.
// Hereda de RepositorioTareas: GestorTareas la usa sin saber que es MySQL.
class TareaDAO : public RepositorioTareas
{
    private:
        // Referencia a la conexion (es la misma que usa UsuarioDAO)
        BaseDAO& db;

    public:
        // Constructor: recibe la conexion con la que va a trabajar
        TareaDAO(BaseDAO& conexion);

        // Regresa el ID generado por AUTO_INCREMENT, o -1 si fallo.
        int insertar(const Tarea& tarea, int id_usuario) override;
        // Busca una tarea del usuario por su ID (nullptr si no esta)
        unique_ptr<Tarea> buscar_conId(int id, int id_usuario);
        // Tareas del tablero del usuario (las que no estan en la papelera)
        vector<unique_ptr<Tarea>> obtenerTareas(int id_usuario) override;
        // Guarda los cambios de una tarea (datos y estado)
        bool actualizarTarea(const Tarea& tarea, int id_usuario) override;

        // Papelera: marca o quita fecha_eliminacion.
        bool moverAPapelera(int id_tarea, int id_usuario) override;
        bool recuperar(int id_tarea, int id_usuario) override;
        vector<unique_ptr<Tarea>> obtenerPapelera(int id_usuario) override;

        // Borra la tarea para siempre.
        bool eliminarTarea(int id, int id_usuario) override;
};
