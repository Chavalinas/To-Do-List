#pragma once

#include <string>

#include "../Lista de tareas/Listatareas.h"
#include "../../Base de datos/repositoriotareas.h"

// Une la lista (memoria) con la base de datos.
// La consola y la interfaz solo hablan con esta clase.
//
// Regla de cada operacion: primero se guarda en la base de datos y,
// solo si salio bien, se cambia la lista. Asi, si la base falla,
// lo que se ve en pantalla no cambia.
//
// Si no se le da repositorio (nullptr), trabaja solo en memoria.
//
// Errores:
//   - Dato invalido (titulo vacio, fecha inexistente...) -> lanza invalid_argument
//   - Fallo al guardar en la base                         -> regresa false / -1
class GestorTareas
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

    // Cambia a la cuenta que inicio sesion (la lista queda vacia;
    // despues se llama a cargar() para traer sus tareas de la base).
    void iniciarSesion(RepositorioTareas* repositorio, int idUsuario);

    // Carga las tareas del usuario (tablero y papelera) desde la base.
    bool cargar();

    // Regresa el ID de la tarea nueva, o -1 si no se pudo guardar.
    // fechaLimite vacia = sin fecha limite.
    int crear(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    // Edita nombre, descripcion, prioridad y fecha limite.
    bool editar(
        int id,
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaLimite
    );

    // Mueve la tarea a otra columna. Si falla, conserva el estado anterior.
    bool mover(int id, Estado nuevoEstado);

    bool mandarAPapelera(int id);
    bool recuperar(int id);
    bool eliminarPermanente(int id);

    // Limpia los datos visibles.
    void cerrarSesion();

    // Para consultar tareas, contadores, progreso y resumen.
    const ListaTareas& obtenerLista() const;

    bool tieneBaseDeDatos() const;
};
