#include "tareadao.h"
#include "../../codigo/Clases Tareas/TareaSinFecha.h"
#include "../../codigo/Clases Tareas/TareaConFecha.h"
#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <cstdlib>

using namespace std;

// ----------------- FUNCIONES AUXILIARES ----------------- //

// Vincula una cadena a un parametro SQL.
static void vincularTexto(
    MYSQL_BIND& parametro,
    string& valor,
    unsigned long& longitud)
{
    longitud = static_cast<unsigned long>(valor.size());

    parametro.buffer_type = MYSQL_TYPE_STRING;
    parametro.buffer = const_cast<char*>(valor.c_str());
    parametro.buffer_length = longitud;
    parametro.length = &longitud;
}

// Vincula un entero a un parametro SQL.
static void vincularEntero(
    MYSQL_BIND& parametro,
    int& valor)
{
    parametro.buffer_type = MYSQL_TYPE_LONG;
    parametro.buffer = &valor;
}

// Ejecuta una consulta preparada.
static bool ejecutarPreparada(
    MYSQL* conexion,
    const string& consulta,
    MYSQL_BIND* parametros,
    unsigned long cantidad)
{
    MYSQL_STMT* stmt = mysql_stmt_init(conexion);

    if (stmt == nullptr)
    {
        cerr << "Error al inicializar consulta: "
             << mysql_error(conexion) << endl;
        return false;
    }

    if (mysql_stmt_prepare(
            stmt, consulta.c_str(),
            static_cast<unsigned long>(consulta.size())) != 0)
    {
        cerr << "Error al preparar consulta: "
             << mysql_stmt_error(stmt) << endl;

        mysql_stmt_close(stmt);
        return false;
    }

    if (cantidad > 0 &&
        mysql_stmt_bind_param(stmt, parametros) != 0)
    {
        cerr << "Error al vincular parametros: "
             << mysql_stmt_error(stmt) << endl;

        mysql_stmt_close(stmt);
        return false;
    }

    if (mysql_stmt_execute(stmt) != 0)
    {
        cerr << "Error al ejecutar consulta: "
             << mysql_stmt_error(stmt) << endl;

        mysql_stmt_close(stmt);
        return false;
    }

    mysql_stmt_close(stmt);
    return true;
}

// Prepara la fecha limite y la prioridad para guardarlas.
// Sin fecha limite se manda vacio (se guarda como NULL).
// La prioridad se guarda como "ALTA" (prioritaria) o "BAJA" (no prioritaria).
static void datosPropios(
    const Tarea& tarea,
    string& fechaLimite,
    string& prioridad)
{
    fechaLimite = "";

    // Polimorfismo: cada clase hija responde si tiene fecha.
    if (tarea.tieneFechaLimite())
    {
        fechaLimite = tarea.textoFechaLimite();
    }

    prioridad = tarea.esPrioritaria() ? "ALTA" : "BAJA";
}

// Reconstruye un objeto derivado a partir de una fila MySQL.
static unique_ptr<Tarea> reconstruirTarea(MYSQL_ROW fila)
{
    if (fila == nullptr)
    {
        return nullptr;
    }

    int id = atoi(fila[0]);
    string titulo = fila[1] ? fila[1] : "";
    string descripcion = fila[2] ? fila[2] : "";
    string fechaCreacion = fila[3] ? fila[3] : "";
    string fechaLimite = fila[4] ? fila[4] : "";
    string prioridadTexto = fila[5] ? fila[5] : "BAJA";
    int estado = fila[6] ? atoi(fila[6]) : 0;

    bool prioritaria = (prioridadTexto == "ALTA");

    // La clase hija se decide por la fecha limite:
    // con fecha -> TareaConFecha, sin fecha (NULL) -> TareaSinFecha.
    // Los constructores validan los datos; si algo esta mal lanzan
    // una excepcion que atrapa quien llama a esta funcion.
    unique_ptr<Tarea> tarea;

    if (fechaLimite.empty())
    {
        tarea = make_unique<TareaSinFecha>(
            titulo,
            descripcion,
            prioritaria,
            fechaCreacion
        );
    }
    else
    {
        tarea = make_unique<TareaConFecha>(
            titulo,
            descripcion,
            fechaLimite,
            prioritaria,
            fechaCreacion
        );
    }

    tarea->asignarId(id);
    tarea->modificarEstado(estadoDesdeEntero(estado));

    return tarea;
}

// ----------------- CONSTRUCTOR ----------------- //
// Solo guarda la referencia a la conexion
TareaDAO::TareaDAO(BaseDAO& conexion) : db(conexion)
{}

// ----------------- INSERTAR TAREA ----------------- //

// Guarda una tarea nueva y su relacion con el usuario.
// Usa una transaccion: si algo falla, se deshace todo (ROLLBACK).
int TareaDAO::insertar(
    const Tarea& tarea,
    int id_usuario)
{
    // Sin conexion no se puede guardar
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return -1;

    // Empieza la transaccion
    if (mysql_query(conexion, "START TRANSACTION") != 0)
        return -1;

    // Datos de la tarea (con sus getters)
    string titulo = tarea.obtenerTitulo();
    string descripcion = tarea.obtenerDescripcion();
    string fechaCreacion = tarea.obtenerFechaCreacion();
    string fechaLimite;
    string prioridad;
    datosPropios(tarea, fechaLimite, prioridad);
    string tipo = tarea.obtenerTipo();

    int estado = static_cast<int>(tarea.obtenerEstado());

    // Los ? se llenan despues con los datos (consulta preparada).
    // STR_TO_DATE convierte "dd/mm/aaaa" al formato de MySQL.
    // NULLIF(?, '') guarda NULL si el texto viene vacio.
    string consulta =
        "INSERT INTO tarea "
        "(nombre, descripcion, fecha_creacion, fecha_limite, "
        "prioridad, estado, tipo) "
        "VALUES (?, ?, "
        "STR_TO_DATE(?, '%d/%m/%Y'), "
        "STR_TO_DATE(NULLIF(?, ''), '%d/%m/%Y'), "
        "NULLIF(?, ''), ?, ?)";

    // Un parametro por cada ? de la consulta
    MYSQL_BIND parametros[7]{};

    unsigned long longitudes[6]{};

    // Se llena cada ? en orden
    vincularTexto(parametros[0], titulo, longitudes[0]);
    vincularTexto(parametros[1], descripcion, longitudes[1]);
    vincularTexto(parametros[2], fechaCreacion, longitudes[2]);
    vincularTexto(parametros[3], fechaLimite, longitudes[3]);
    vincularTexto(parametros[4], prioridad, longitudes[4]);
    vincularEntero(parametros[5], estado);
    vincularTexto(parametros[6], tipo, longitudes[5]);

    // Si no se pudo guardar, se deshace la transaccion
    if (!ejecutarPreparada(conexion, consulta, parametros, 7))
    {
        mysql_query(conexion, "ROLLBACK");
        return -1;
    }

    // Recuperar el ID generado por AUTO_INCREMENT.
    int id_tarea = static_cast<int>(mysql_insert_id(conexion));

    // Segundo paso: guardar de quien es la tarea
    string consultaRelacion =
        "INSERT INTO tarea_usuario (id_tarea, id_usuario) "
        "VALUES (?, ?)";

    MYSQL_BIND relacion[2]{};

    int idUsuario = id_usuario;

    vincularEntero(relacion[0], id_tarea);
    vincularEntero(relacion[1], idUsuario);

    if (!ejecutarPreparada(
            conexion, consultaRelacion, relacion, 2))
    {
        mysql_query(conexion, "ROLLBACK");
        return -1;
    }

    // COMMIT confirma los dos pasos juntos
    if (mysql_query(conexion, "COMMIT") != 0)
    {
        mysql_query(conexion, "ROLLBACK");
        return -1;
    }

    cout << "Tarea guardada correctamente." << endl;

    // Regresa el ID que le dio la base
    return id_tarea;
}

// ----------------- BUSCAR TAREA CON ID ----------------- //

// Busca una tarea del usuario por su ID (solo si no esta en la papelera)
unique_ptr<Tarea> TareaDAO::buscar_conId(
    int id_tarea,
    int id_usuario)
{
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return nullptr;

    string consulta =
        "SELECT t.id_tarea, t.nombre, t.descripcion, "
        "DATE_FORMAT(t.fecha_creacion, '%d/%m/%Y'), "
        "COALESCE(DATE_FORMAT(t.fecha_limite, '%d/%m/%Y'), ''), "
        "t.prioridad, t.estado "
        "FROM tarea t "
        "INNER JOIN tarea_usuario tu "
        "ON t.id_tarea = tu.id_tarea "
        "WHERE t.id_tarea = " + to_string(id_tarea) +
        " AND tu.id_usuario = " + to_string(id_usuario) +
        " AND t.fecha_eliminacion IS NULL";

    // Ejecuta la consulta; si falla, no hay tarea
    if (mysql_query(conexion, consulta.c_str()) != 0)
    {
        cerr << mysql_error(conexion) << endl;
        return nullptr;
    }

    // Guarda el resultado de la consulta
    MYSQL_RES* resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
        return nullptr;

    // Toma la primera fila (si hay)
    MYSQL_ROW fila = mysql_fetch_row(resultado);

    unique_ptr<Tarea> tarea = nullptr;

    if (fila != nullptr)
    {
        try
        {
            tarea = reconstruirTarea(fila);
        }
        catch (const exception& e)
        {
            cerr << "Error al reconstruir tarea: "
                 << e.what() << endl;
        }
    }

    // Libera la memoria del resultado
    mysql_free_result(resultado);

    return tarea;
}

// ----------------- CONSULTAR TAREAS (TABLERO O PAPELERA) ----------------- //

// papelera = false -> tareas del tablero (fecha_eliminacion IS NULL)
// papelera = true  -> tareas de la papelera (fecha_eliminacion IS NOT NULL)
// Funcion que comparten obtenerTareas y obtenerPapelera
static vector<unique_ptr<Tarea>> consultarTareas(
    MYSQL* conexion,
    int id_usuario,
    bool papelera)
{
    vector<unique_ptr<Tarea>> tareas;

    if (conexion == nullptr)
        return tareas;

    // Elige que tareas traer segun el parametro papelera
    string condicion = papelera
        ? " AND t.fecha_eliminacion IS NOT NULL "
        : " AND t.fecha_eliminacion IS NULL ";

    string consulta =
        "SELECT t.id_tarea, t.nombre, t.descripcion, "
        "DATE_FORMAT(t.fecha_creacion, '%d/%m/%Y'), "
        "COALESCE(DATE_FORMAT(t.fecha_limite, '%d/%m/%Y'), ''), "
        "t.prioridad, t.estado "
        "FROM tarea t "
        "INNER JOIN tarea_usuario tu "
        "ON t.id_tarea = tu.id_tarea "
        "WHERE tu.id_usuario = " + to_string(id_usuario) +
        condicion +
        "ORDER BY t.id_tarea";

    if (mysql_query(conexion, consulta.c_str()) != 0)
    {
        cerr << "Error al consultar tareas: "
             << mysql_error(conexion) << endl;

        return tareas;
    }

    MYSQL_RES* resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
        return tareas;

    MYSQL_ROW fila;

    // Recorre fila por fila y convierte cada una en una tarea
    while ((fila = mysql_fetch_row(resultado)) != nullptr)
    {
        try
        {
            unique_ptr<Tarea> tarea = reconstruirTarea(fila);

            if (tarea != nullptr)
                tareas.push_back(move(tarea));
        }
        catch (const exception& e)
        {
            cerr << "Error al recuperar tarea: "
                 << e.what() << endl;
        }
    }

    mysql_free_result(resultado);

    return tareas;
}

// ----------------- OBTENER TODAS LAS TAREAS DEL USUARIO ----------------- //

// Tareas del tablero del usuario
vector<unique_ptr<Tarea>> TareaDAO::obtenerTareas(
    int id_usuario)
{
    return consultarTareas(db.obtenerConexion(), id_usuario, false);
}

// ----------------- OBTENER LAS TAREAS DE LA PAPELERA ----------------- //

// Tareas de la papelera del usuario
vector<unique_ptr<Tarea>> TareaDAO::obtenerPapelera(
    int id_usuario)
{
    return consultarTareas(db.obtenerConexion(), id_usuario, true);
}

// ----------------- PAPELERA: MOVER Y RECUPERAR ----------------- //

// enPapelera = true  -> fecha_eliminacion = NOW()
// enPapelera = false -> fecha_eliminacion = NULL
// El estado no se toca, asi al recuperarla vuelve a su columna.
// Funcion que comparten moverAPapelera y recuperar
static bool marcarPapelera(
    MYSQL* conexion,
    int id_tarea,
    int id_usuario,
    bool enPapelera)
{
    if (conexion == nullptr)
        return false;

    // NOW() es la fecha y hora de este momento
    string valor = enPapelera ? "NOW()" : "NULL";

    string consulta =
        "UPDATE tarea t "
        "INNER JOIN tarea_usuario tu "
        "ON t.id_tarea = tu.id_tarea "
        "SET t.fecha_eliminacion = " + valor + " "
        "WHERE t.id_tarea = ? "
        "AND tu.id_usuario = ?";

    MYSQL_BIND parametros[2]{};

    vincularEntero(parametros[0], id_tarea);
    vincularEntero(parametros[1], id_usuario);

    return ejecutarPreparada(conexion, consulta, parametros, 2);
}

// Manda la tarea a la papelera (pone la fecha de eliminacion)
bool TareaDAO::moverAPapelera(
    int id_tarea,
    int id_usuario)
{
    return marcarPapelera(db.obtenerConexion(), id_tarea, id_usuario, true);
}

// Saca la tarea de la papelera (quita la fecha de eliminacion)
bool TareaDAO::recuperar(
    int id_tarea,
    int id_usuario)
{
    return marcarPapelera(db.obtenerConexion(), id_tarea, id_usuario, false);
}

// ----------------- ACTUALIZAR TAREA ----------------- //

// Guarda los cambios de una tarea: nombre, descripcion, fecha limite,
// prioridad, estado y tipo. Solo si la tarea es del usuario.
bool TareaDAO::actualizarTarea(
    const Tarea& tarea,
    int id_usuario)
{
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return false;

    string titulo = tarea.obtenerTitulo();
    string descripcion = tarea.obtenerDescripcion();
    string fechaLimite;
    string prioridad;
    datosPropios(tarea, fechaLimite, prioridad);
    string tipo = tarea.obtenerTipo();

    int estado = static_cast<int>(tarea.obtenerEstado());
    int id = tarea.obtenerId();
    int usuario = id_usuario;

    string consulta =
        "UPDATE tarea t "
        "INNER JOIN tarea_usuario tu "
        "ON t.id_tarea = tu.id_tarea "
        "SET t.nombre = ?, "
        "t.descripcion = ?, "
        "t.fecha_limite = STR_TO_DATE(NULLIF(?, ''), '%d/%m/%Y'), "
        "t.prioridad = NULLIF(?, ''), "
        "t.estado = ?, "
        "t.tipo = ? "
        "WHERE t.id_tarea = ? "
        "AND tu.id_usuario = ?";

    // Un parametro por cada ? de la consulta
    MYSQL_BIND parametros[8]{};

    unsigned long longitudes[5]{};

    vincularTexto(parametros[0], titulo, longitudes[0]);
    vincularTexto(parametros[1], descripcion, longitudes[1]);
    vincularTexto(parametros[2], fechaLimite, longitudes[2]);
    vincularTexto(parametros[3], prioridad, longitudes[3]);
    vincularEntero(parametros[4], estado);
    vincularTexto(parametros[5], tipo, longitudes[4]);
    vincularEntero(parametros[6], id);
    vincularEntero(parametros[7], usuario);

    if (!ejecutarPreparada(conexion, consulta, parametros, 8))
        return false;

    cout << "Tarea actualizada correctamente." << endl;

    return true;
}

// ----------------- ELIMINAR TAREA (PERMANENTE) ----------------- //

// Borra la tarea para siempre (dentro de una transaccion)
bool TareaDAO::eliminarTarea(
    int id_tarea,
    int id_usuario)
{
    MYSQL* conexion = db.obtenerConexion();

    if (conexion == nullptr)
        return false;

    if (mysql_query(conexion, "START TRANSACTION") != 0)
        return false;

    // Verificar que la tarea pertenece al usuario.
    string verificar =
        "SELECT id_tarea FROM tarea_usuario "
        "WHERE id_tarea = " + to_string(id_tarea) +
        " AND id_usuario = " + to_string(id_usuario);

    if (mysql_query(conexion, verificar.c_str()) != 0)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    MYSQL_RES* resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    // mysql_num_rows cuenta las filas: si hay alguna, la tarea es del usuario
    bool existe = mysql_num_rows(resultado) > 0;

    mysql_free_result(resultado);

    if (!existe)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    // Eliminar la relacion del usuario con la tarea.
    string eliminarRelacion =
        "DELETE FROM tarea_usuario "
        "WHERE id_tarea = " + to_string(id_tarea) +
        " AND id_usuario = " + to_string(id_usuario);

    if (mysql_query(conexion, eliminarRelacion.c_str()) != 0)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    // Comprobar si quedan otros usuarios relacionados.
    string comprobar =
        "SELECT id_tarea FROM tarea_usuario "
        "WHERE id_tarea = " + to_string(id_tarea);

    if (mysql_query(conexion, comprobar.c_str()) != 0)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    resultado = mysql_store_result(conexion);

    if (resultado == nullptr)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    bool tieneUsuarios = mysql_num_rows(resultado) > 0;

    mysql_free_result(resultado);

    // Si no quedan usuarios, eliminar definitivamente.
    if (!tieneUsuarios)
    {
        string eliminarTarea =
            "DELETE FROM tarea WHERE id_tarea = " +
            to_string(id_tarea);

        if (mysql_query(conexion, eliminarTarea.c_str()) != 0)
        {
            mysql_query(conexion, "ROLLBACK");
            return false;
        }
    }

    // Confirma todos los cambios
    if (mysql_query(conexion, "COMMIT") != 0)
    {
        mysql_query(conexion, "ROLLBACK");
        return false;
    }

    cout << "Tarea eliminada correctamente." << endl;

    return true;
}
