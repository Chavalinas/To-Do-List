// Programa de consola SIN base de datos (las tareas viven en memoria).
// Sirve para probar el menu y la logica sin tener MySQL instalado.
// Las tareas se pierden al cerrar el programa.
#include <iostream>
#include <exception>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "menu.h"
#include "../Gestor/GestorTareas.h"
#include "../Validaciones y Mensajes/Validaciones.h"

using namespace std;

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    // Sin repositorio: GestorTareas trabaja solo en memoria.
    GestorTareas gestor;
    Menu menu(gestor);

    try
    {
        menu.ejecutar();
    }
    catch (const EntradaCerrada& e)
    {
        cout << "\n" << e.what() << "\n";
    }
    catch (const exception& e)
    {
        cout << "\nError: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
