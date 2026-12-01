#include "menu.h"

#include "../Validaciones y Mensajes/mensajes.h"
#include "../Validaciones y Mensajes/Validaciones.h"
#include "../Lista de tareas/Listatareas.h"
#include "../Clases Tareas/Tarea.h"
#include "../Exportar/Exportador.h"
#include "../Clases Tareas/fecha.h"

#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <climits>
#include <cstdlib>
#include <exception>
#include <stdexcept>

using namespace std;

// Anchos de las columnas.
const int ANCHO_ID = 6;
const int ANCHO_TITULO = 34;
const int ANCHO_PRIORIDAD = 15;
const int ANCHO_FECHA = 22;

// Recorta un texto largo y le pone "..." para que quepa en la columna.
static string recortarParaColumna(const string& texto, size_t maximo)
{
    if (contarCaracteres(texto) <= maximo)
    {
        return texto;
    }

    // Avanza caracter por caracter (no byte por byte) para no
    // cortar una letra con acento a la mitad.
    size_t caracteres = 0;
    size_t i = 0;

    while (i < texto.size() && caracteres < maximo - 3)
    {
        i++;

        while (i < texto.size() &&
               (static_cast<unsigned char>(texto[i]) & 0xC0) == 0x80)
        {
            i++;
        }

        caracteres++;
    }

    return texto.substr(0, i) + "...";
}

// Rellena con espacios contando caracteres reales (no bytes),
// asi las columnas quedan alineadas aunque haya acentos.
static string columna(const string& texto, size_t ancho)
{
    string recortado = recortarParaColumna(texto, ancho - 1);
    size_t largo = contarCaracteres(recortado);

    return recortado + string(ancho - largo, ' ');
}

// CONSTRUCTOR
Menu::Menu(GestorTareas& gestor, const Usuario* usuario)
    : gestor(gestor), usuario(usuario)
{
}

// ------------------- MENU PRINCIPAL ------------------------------

void Menu::mostrarMenu()
{
    limpiarPantalla();
    mostrarEncabezado();

    mensajes::showmessage(
        "\n1. Ver tablero\n"
        "2. Añadir tarea\n"
        "3. Ver detalle de una tarea (editar / eliminar)\n"
        "4. Mover tarea de columna\n"
        "5. Papelera\n"
        "6. Exportar tareas\n"
        "7. Mi cuenta\n"
        "8. Salir del programa\n"
    );
}

// Pide una opcion de 1 hasta maximo.
int Menu::pedirSeleccion(int maximo)
{
    return pedirEntero(
        "\nSelecciona una opcion: ",
        1,
        maximo
    );
}

bool Menu::ejecutar()
{
    while (true)
    {
        mostrarMenu();

        int opcion = pedirSeleccion(8);

        switch (opcion)
        {
        case 1:
            mostrarTablero();
            pausar();
            break;

        case 2:
            agregarTarea();
            break;

        case 3:
            verDetalle();
            break;

        case 4:
            moverTarea();
            break;

        case 5:
            verPapelera();
            break;

        case 6:
            exportarTareas();
            break;

        case 7:
            if (verCuenta())
            {
                // Cerro sesion: se limpian los datos visibles.
                gestor.cerrarSesion();
                return true;
            }
            break;

        case 8:
            mensajes::showmessage(
                "\nSaliendo del programa...\n"
            );
            return false;
        }
    }
}

// ------------------- TABLERO ------------------------------

// Muestra las tres columnas con sus contadores.
void Menu::mostrarTablero()
{
    limpiarPantalla();
    mostrarEncabezado();

    const ListaTareas& lista = gestor.obtenerLista();

    Estado estados[] = {
        Estado::PENDIENTE,
        Estado::EN_PROCESO,
        Estado::COMPLETADO
    };

    int ancho = ANCHO_ID + ANCHO_TITULO + ANCHO_PRIORIDAD + ANCHO_FECHA;

    ostringstream oss;

    for (Estado estado : estados)
    {
        vector<Tarea*> tareas = lista.obtenerPorEstado(estado);

        // Encabezado de la columna con su contador.
        oss << "\n" << estadoATexto(estado)
            << " (" << tareas.size() << ")\n"
            << string(ancho, '-') << "\n";

        // Columna vacia: sin mensajes.
        for (Tarea* tarea : tareas)
        {
            string titulo = tarea->obtenerTitulo();

            // Las completadas se marcan con [x].
            if (estado == Estado::COMPLETADO)
            {
                titulo = "[x] " + titulo;
            }

            string prioridad = tarea->esPrioritaria() ? "* Prioritaria" : "";

            string fecha = tarea->textoFechaLimite();

            // Las completadas nunca se muestran vencidas.
            if (tarea->seVeVencida())
            {
                fecha += " VENCIDA";
            }

            oss << columna(to_string(tarea->obtenerId()), ANCHO_ID)
                << columna(titulo, ANCHO_TITULO)
                << columna(prioridad, ANCHO_PRIORIDAD)
                << columna(fecha, ANCHO_FECHA)
                << "\n";
        }
    }

    mensajes::showmessage(oss.str());
}

// ------------------- AÑADIR ------------------------------

void Menu::agregarTarea()
{
    limpiarPantalla();
    mostrarEncabezado();

    mensajes::showmessage(
        "\nAÑADIR TAREA\n\n"
    );

    string titulo = solicitarTitulo("Nombre: ");

    string descripcion = pedirTextoOpcional(
        "Descripcion (Enter sin descripcion): ",
        MAX_DESCRIPCION
    );

    // Si no se marca, queda como No prioritaria.
    bool prioritaria = pedirConfirmacion(
        "¿Es prioritaria? (s/n): "
    );

    string fechaLimite = "";

    if (pedirConfirmacion("¿Tiene fecha limite? (s/n): "))
    {
        fechaLimite = solicitarFecha();
    }

    try
    {
        int id = gestor.crear(titulo, descripcion, prioritaria, fechaLimite);

        if (id == -1)
        {
            mostrarFalloGuardado();
        }
        else
        {
            mensajes::showmessage(
                "\nTarea añadida correctamente como Pendiente."
                "\nID asignado: " + to_string(id) + "\n"
            );
        }
    }
    catch (const invalid_argument& e)
    {
        mostrarError(e);
    }

    pausar();
}

// ------------------- DETALLE, EDITAR Y ELIMINAR ------------------------------

void Menu::verDetalle()
{
    if (gestor.obtenerLista().cantidad() == 0)
    {
        mensajes::showmessage("\nNo hay tareas.\n");
        pausar();
        return;
    }

    mostrarTablero();

    int id = solicitarId("\nID de la tarea: ");

    limpiarPantalla();
    mostrarEncabezado();

    // Polimorfismo: mostrar() usa los metodos virtuales de cada hija.
    gestor.obtenerLista().buscarTarea(id)->mostrar();

    mensajes::showmessage(
        "\n1. Editar tarea\n"
        "2. Eliminar tarea\n"
        "3. Regresar\n"
    );

    int opcion = pedirSeleccion(3);

    if (opcion == 1)
    {
        editarTarea(id);
    }
    else if (opcion == 2)
    {
        mandarAPapelera(id);
    }
}

// Pide los datos nuevos. Enter conserva el dato actual.
void Menu::editarTarea(int id)
{
    Tarea* tarea = gestor.obtenerLista().buscarTarea(id);

    if (!tarea)
    {
        return;
    }

    mensajes::showmessage("\nEDITAR TAREA (Enter = conservar)\n\n");

    string titulo = pedirTextoOpcional(
        "Nombre [" + tarea->obtenerTitulo() + "]: ",
        MAX_TITULO
    );

    if (titulo.empty())
    {
        titulo = tarea->obtenerTitulo();
    }

    string descripcion = pedirTextoOpcional(
        "Descripcion (Enter = conservar, - = dejarla vacia): ",
        MAX_DESCRIPCION
    );

    if (descripcion.empty())
    {
        descripcion = tarea->obtenerDescripcion();
    }
    else if (descripcion == "-")
    {
        descripcion = "";
    }

    bool prioritaria = pedirConfirmacion(
        "¿Es prioritaria? (actual: "
        + prioridadATexto(tarea->esPrioritaria()) + ") (s/n): "
    );

    string fechaLimite = "";

    if (pedirConfirmacion(
            "¿Tiene fecha limite? (actual: "
            + tarea->textoFechaLimite() + ") (s/n): "))
    {
        fechaLimite = solicitarFecha();
    }

    try
    {
        if (gestor.editar(id, titulo, descripcion, prioritaria, fechaLimite))
        {
            mensajes::showmessage("\nTarea modificada correctamente.\n");
        }
        else
        {
            mostrarFalloGuardado();
        }
    }
    catch (const invalid_argument& e)
    {
        mostrarError(e);
    }

    pausar();
}

// Eliminar = enviar a la papelera.
void Menu::mandarAPapelera(int id)
{
    bool eliminar = pedirConfirmacion(
        "\n¿Enviar la tarea a la papelera? (s/n): "
    );

    if (!eliminar)
    {
        mensajes::showmessage("\nOperacion cancelada.\n");
    }
    else if (gestor.mandarAPapelera(id))
    {
        mensajes::showmessage("\nTarea enviada a la papelera.\n");
    }
    else
    {
        mensajes::showmessage("\nNo se pudo eliminar la tarea.\n");
    }

    pausar();
}

// ------------------- MOVER ------------------------------

void Menu::moverTarea()
{
    if (gestor.obtenerLista().cantidad() == 0)
    {
        mensajes::showmessage("\nNo hay tareas.\n");
        pausar();
        return;
    }

    mostrarTablero();

    int id = solicitarId("\nID de la tarea a mover: ");

    Estado nuevo = solicitarEstado();

    if (gestor.mover(id, nuevo))
    {
        mensajes::showmessage(
            "\nTarea movida a " + estadoATexto(nuevo) + ".\n"
        );
    }
    else
    {
        mensajes::showmessage(
            "\nNo se pudo mover la tarea. Inténtalo de nuevo.\n"
        );
    }

    pausar();
}

// ------------------- PAPELERA ------------------------------

void Menu::verPapelera()
{
    while (true)
    {
        limpiarPantalla();
        mostrarEncabezado();

        vector<Tarea*> papelera = gestor.obtenerLista().obtenerPapelera();

        mensajes::showmessage("\nPAPELERA\n");

        if (papelera.empty())
        {
            mensajes::showmessage("\nNo hay tareas en la papelera\n");
            pausar();
            return;
        }

        ostringstream oss;

        oss << "\n"
            << columna("ID", ANCHO_ID)
            << columna("Titulo", 28)
            << columna("Descripcion", 28)
            << "Estado anterior\n"
            << string(ANCHO_ID + 28 + 28 + 16, '-') << "\n";

        for (Tarea* tarea : papelera)
        {
            oss << columna(to_string(tarea->obtenerId()), ANCHO_ID)
                << columna(tarea->obtenerTitulo(), 28)
                << columna(tarea->obtenerDescripcion(), 28)
                << estadoATexto(tarea->obtenerEstado()) << "\n";
        }

        mensajes::showmessage(oss.str());

        mensajes::showmessage(
            "\n1. Recuperar tareas\n"
            "2. Eliminar permanentemente\n"
            "3. Regresar\n"
        );

        int opcion = pedirSeleccion(3);

        if (opcion == 3)
        {
            return;
        }

        vector<int> ids = solicitarIdsPapelera();

        // Sin tareas seleccionadas, Recuperar y Eliminar no hacen nada.
        if (ids.empty())
        {
            continue;
        }

        if (opcion == 1)
        {
            int recuperadas = 0;

            for (int id : ids)
            {
                if (gestor.recuperar(id))
                {
                    recuperadas++;
                }
            }

            mensajes::showmessage(
                "\nTareas recuperadas: " + to_string(recuperadas) + "\n"
            );

            if (recuperadas < static_cast<int>(ids.size()))
            {
                mensajes::showmessage(
                    "Algunas tareas no se pudieron recuperar.\n"
                );
            }
        }
        else
        {
            bool confirmar = pedirConfirmacion(
                "\n¿Deseas eliminar permanentemente "
                "las tareas seleccionadas? (s/n): "
            );

            // Solo se borra al confirmar.
            if (confirmar)
            {
                int eliminadas = 0;

                for (int id : ids)
                {
                    if (gestor.eliminarPermanente(id))
                    {
                        eliminadas++;
                    }
                }

                mensajes::showmessage(
                    "\nTareas eliminadas: " + to_string(eliminadas) + "\n"
                );

                if (eliminadas < static_cast<int>(ids.size()))
                {
                    mensajes::showmessage(
                        "Algunas tareas no se pudieron eliminar.\n"
                    );
                }
            }
        }

        pausar();
    }
}

// Pide uno o varios IDs de la papelera, separados por espacios.
vector<int> Menu::solicitarIdsPapelera()
{
    while (true)
    {
        string linea = pedirTextoOpcional(
            "\nIDs de las tareas (separados por espacios, Enter = cancelar): ",
            MAX_DESCRIPCION
        );

        // Sin seleccion no se hace nada.
        if (linea.empty())
        {
            return {};
        }

        istringstream entrada(linea);
        vector<int> ids;
        string palabra;
        bool valido = true;

        while (entrada >> palabra)
        {
            try
            {
                size_t pos = 0;
                int id = stoi(palabra, &pos);
                Tarea* tarea = gestor.obtenerLista().buscarTarea(id);

                if (pos != palabra.size() || !tarea || !tarea->estaEnPapelera())
                {
                    valido = false;
                }
                else
                {
                    ids.push_back(id);
                }
            }
            catch (const exception&)
            {
                valido = false;
            }
        }

        if (valido && !ids.empty())
        {
            return ids;
        }

        mensajes::showmessage(
            "\nEscribe IDs que esten en la papelera.\n"
        );
    }
}

// ------------------- EXPORTAR ------------------------------

void Menu::exportarTareas()
{
    limpiarPantalla();
    mostrarEncabezado();

    mensajes::showmessage(
        "\nEXPORTAR TAREAS\n\n"
        "1. Todas las tareas\n"
        "2. Tareas prioritarias\n"
        "3. Tareas con fecha limite\n"
        "4. Tareas prioritarias con fecha limite\n"
        "5. Regresar\n"
    );

    int opcion = pedirSeleccion(5);

    if (opcion == 5)
    {
        return;
    }

    FiltroTareas filtros[] = {
        FiltroTareas::TODAS,
        FiltroTareas::PRIORITARIAS,
        FiltroTareas::CON_FECHA,
        FiltroTareas::PRIORITARIAS_CON_FECHA
    };

    FiltroTareas filtro = filtros[opcion - 1];

    // Exporta todas las que correspondan, de cualquier estado
    // (sin la papelera; las vencidas tambien se incluyen).
    vector<Tarea*> tareas = gestor.obtenerLista().obtenerTareas(filtro);

    if (tareas.empty())
    {
        mensajes::showmessage(
            "\nNo hay tareas que coincidan con esta opcion\n"
        );
        pausar();
        return;
    }

    string ruta = pedirTextoOpcional(
        "Nombre del archivo (Enter = tareas.json): ",
        MAX_TITULO
    );

    if (ruta.empty())
    {
        ruta = "tareas.json";
    }

    // Siempre con extension .json
    if (ruta.size() < 5 || ruta.substr(ruta.size() - 5) != ".json")
    {
        ruta += ".json";
    }

    // Si ya existe, se pregunta antes de reemplazarlo.
    if (std::ifstream(ruta).good()
        && !pedirConfirmacion("El archivo ya existe. ¿Reemplazarlo? (s/n): "))
    {
        mensajes::showmessage("\nExportacion cancelada.\n");
        pausar();
        return;
    }

    string nombreUsuario = usuario ? usuario->obtenerNombre() : "";

    if (Exportador::exportarJSON(tareas, nombreUsuario, filtro, ruta))
    {
        mensajes::showmessage(
            "\nExportacion completada: " + ruta
            + " (" + to_string(tareas.size()) + " tareas)\n"
        );
    }
    else
    {
        mensajes::showmessage(
            "\nNo se pudo exportar. Revisa el nombre del archivo.\n"
        );
    }

    pausar();
}

// ------------------- MI CUENTA ------------------------------

// Regresa true si el usuario cerro sesion.
bool Menu::verCuenta()
{
    limpiarPantalla();
    mostrarEncabezado();

    mensajes::showmessage("\nMI CUENTA\n\n");

    if (!usuario)
    {
        mensajes::showmessage(
            "Modo sin base de datos: no hay sesion iniciada.\n"
        );
        pausar();
        return false;
    }

    mensajes::showmessage(
        "Usuario: " + usuario->obtenerNombre() + "\n"
        "Correo:  " + usuario->obtenerCorreo() + "\n"
    );

    return pedirConfirmacion("\n¿Cerrar sesion? (s/n): ");
}

// --------------- SOLICITAR DATOS ----------------------

// Solo acepta tareas del tablero (no las de la papelera).
int Menu::solicitarId(const string& mensaje)
{
    while (true)
    {
        int id = pedirEntero(mensaje, 1, INT_MAX);

        Tarea* tarea = gestor.obtenerLista().buscarTarea(id);

        if (tarea && !tarea->estaEnPapelera())
        {
            return id;
        }

        mensajes::showmessage(
            "\nNo existe ninguna tarea con ese ID.\n"
        );
    }
}

Estado Menu::solicitarEstado()
{
    mensajes::showmessage(
        "\n1. Pendiente\n"
        "2. En proceso\n"
        "3. Completado\n"
    );

    int opcion = pedirEntero(
        "Selecciona la columna: ",
        1,
        3
    );

    return estadoDesdeEntero(opcion - 1);
}

// Repite hasta que el titulo sea valido (no vacio ni solo espacios).
string Menu::solicitarTitulo(const string& mensaje)
{
    while (true)
    {
        string titulo = pedirTextoOpcional(mensaje, MAX_TITULO);

        try
        {
            validarTitulo(titulo);
            return titulo;
        }
        catch (const invalid_argument& e)
        {
            mostrarError(e);
        }
    }
}

// SOLICITAR FECHA LIMITE
// Se repite hasta tener una fecha valida.
string Menu::solicitarFecha()
{
    while (true)
    {
        int dia = pedirEntero("Introduce dia: ", 1, 31);
        int mes = pedirEntero("Introduce mes: ", 1, 12);
        int anio = pedirEntero("Introduce año: ", 1, 9999);

        try
        {
            // Comprueba que la fecha exista.
            // Se permiten fechas atrasadas.
            Fecha fecha(dia, mes, anio);

            return fecha.aTexto();
        }
        catch (const invalid_argument& e)
        {
            mostrarError(e);
        }

        mensajes::showmessage(
            "\nIntroduce nuevamente dia, mes y año.\n"
        );
    }
}

// --------------- FUNCIONES DE APOYO ----------------------

void Menu::limpiarPantalla()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void Menu::mostrarEncabezado()
{
    const ListaTareas& lista = gestor.obtenerLista();

    mensajes::showmessage(
        "========== TO-DO LIST ==========\n"
        + lista.textoResumen()
        + " · Progreso: " + to_string(lista.porcentajeProgreso()) + " %\n"
    );
}

void Menu::pausar()
{
    mensajes::showmessage(
        "\nPresiona Enter para continuar..."
    );

    string linea;

    if (!getline(cin, linea))
    {
        throw EntradaCerrada();
    }
}

// Muestra el mensaje del error.
void Menu::mostrarError(const exception& e)
{
    mensajes::showmessage(
        string("\n") + e.what() + "\n"
    );
}

void Menu::mostrarFalloGuardado()
{
    mensajes::showmessage(
        "\nNo se pudieron guardar los cambios. Inténtalo de nuevo\n"
    );
}

// --------------- LECTURAS CON REINTENTOS ----------------------

int Menu::pedirEntero(
    const string& mensaje,
    int minimo,
    int maximo
)
{
    while (true)
    {
        try
        {
            return leerEntero(mensaje, minimo, maximo);
        }
        catch (const EntradaCerrada&)
        {
            throw;
        }
        catch (const exception& e)
        {
            mostrarError(e);
        }
    }
}

string Menu::pedirTextoOpcional(const string& mensaje, size_t maxLargo)
{
    while (true)
    {
        try
        {
            return leerTextoOpcional(mensaje, maxLargo);
        }
        catch (const EntradaCerrada&)
        {
            throw;
        }
        catch (const exception& e)
        {
            mostrarError(e);
        }
    }
}

bool Menu::pedirConfirmacion(const string& mensaje)
{
    while (true)
    {
        try
        {
            return confirmar(mensaje);
        }
        catch (const EntradaCerrada&)
        {
            throw;
        }
        catch (const exception& e)
        {
            mostrarError(e);
        }
    }
}
