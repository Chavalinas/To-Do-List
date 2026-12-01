#pragma once

#include <string>

#include "../Lista de tareas/Listatareas.h"
#include "../../Base de datos/repositoriotareas.h"

// EXTRA INTERFAZ Y BASE DE DATOS 

class GestorTareas // Gestiona la lista de tareas y la base de datos
{
private:
    ListaTareas lista;
    RepositorioTareas* repositorio;
    int idUsuario;

public:
    explicit GestorTareas(
        RepositorioTareas* repositorio = nullptr,
        int idUsuario = 0
    );

    // 
    void iniciarSesion(RepositorioTareas* repositorio, int idUsuario);
    bool cargar(); // Carga las tareas del usuario 

    //crea una tarea 
    int crear(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    //edita una tarea
    bool editar(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );


    bool mover(int id, Estado nuevoEstado);
    bool mandarAPapelera(int id);
    bool recuperar(int id);
    bool eliminarPermanente(int id);


    void cerrarSesion();

    // CONSULTA GENERAL (tareas, contadores, progreso y resumen)
    const ListaTareas& obtenerLista() const;

    bool tieneBaseDeDatos() const;
};
