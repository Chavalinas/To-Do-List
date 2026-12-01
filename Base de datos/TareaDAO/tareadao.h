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
class TareaDAO : public RepositorioTareas
{
    private:
        BaseDAO& db;

    public:
        TareaDAO(BaseDAO& conexion);

        // Regresa el ID generado por AUTO_INCREMENT, o -1 si fallo.
        int insertar(const Tarea& tarea, int id_usuario) override;
        unique_ptr<Tarea> buscar_conId(int id, int id_usuario);
        vector<unique_ptr<Tarea>> obtenerTareas(int id_usuario) override;
        bool actualizarTarea(const Tarea& tarea, int id_usuario) override;

        // Papelera: marca o quita fecha_eliminacion.
        bool moverAPapelera(int id_tarea, int id_usuario) override;
        bool recuperar(int id_tarea, int id_usuario) override;
        vector<unique_ptr<Tarea>> obtenerPapelera(int id_usuario) override;

        // Borra la tarea para siempre.
        bool eliminarTarea(int id, int id_usuario) override;
};
