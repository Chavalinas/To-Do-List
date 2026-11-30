#pragma once

#include <string>
#include <vector>
#include <exception>

#include "../Gestor/GestorTareas.h"
#include "../Usuarios/Usuario.h"

// Menu de consola del To-Do List.
// Todo cambio pasa por GestorTareas (que guarda en la base si hay una).
class Menu
{
private:
    GestorTareas& gestor;

    // Usuario con sesion iniciada (nullptr = sin base de datos).
    const Usuario* usuario;

    // Menus
    void mostrarMenu();
    int pedirSeleccion(int maximo);

    // Opciones
    void mostrarTablero();
    void agregarTarea();
    void verDetalle();
    void editarTarea(int id);
    void moverTarea();
    void mandarAPapelera(int id);
    void verPapelera();
    void exportarTareas();
    bool verCuenta();

    // Solicitar datos
    int solicitarId(const std::string& mensaje);
    std::vector<int> solicitarIdsPapelera();
    Estado solicitarEstado();

    // Pide dia, mes y anio hasta que la fecha exista
    // (se permiten fechas atrasadas).
    std::string solicitarFecha();

    // Pide el titulo hasta que sea valido.
    std::string solicitarTitulo(const std::string& mensaje);

    // Lecturas con reintentos
    int pedirEntero(
        const std::string& mensaje,
        int minimo,
        int maximo
    );

    std::string pedirTextoOpcional(
        const std::string& mensaje,
        std::size_t maxLargo
    );

    bool pedirConfirmacion(
        const std::string& mensaje
    );

    // Apoyo de pantalla
    void mostrarError(const std::exception& e);
    void mostrarFalloGuardado();
    void limpiarPantalla();
    void mostrarEncabezado();
    void pausar();

public:
    explicit Menu(GestorTareas& gestor, const Usuario* usuario = nullptr);

    // Regresa true si el usuario cerro sesion
    // y false si eligio salir del programa.
    bool ejecutar();
};
