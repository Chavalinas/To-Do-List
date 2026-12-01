// Pruebas.cpp
// Programa aparte, con su propio main (no lleva To-do list.cpp ni Menu.cpp).
// Se compila con: Tarea.cpp, tarea_sin_fecha.cpp, tarea_con_fecha.cpp,
// fecha.cpp, Listatareas.cpp, GestorTareas.cpp, Exportador.cpp,
// Usuario.cpp, Validaciones.cpp y mensajes.cpp.
// No necesita MySQL.
#include <iostream>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <cstdio>

#include "Validaciones.h"
#include "../Lista de tareas/Listatareas.h"
#include "../Gestor/GestorTareas.h"
#include "../Exportar/Exportador.h"
#include "../Usuarios/Usuario.h"
#include "../Clases Tareas/fecha.h"
#include "../Clases Tareas/TareaSinFecha.h"
#include "../Clases Tareas/TareaConFecha.h"

int fallos = 0;

void verificar(bool condicion, const std::string& nombre)
{
    if (condicion)
    {
        std::cout << "[OK]    " << nombre << "\n";
    }
    else
    {
        std::cout << "[FALLO] " << nombre << "\n";
        fallos++;
    }
}

// Regresa true si la funcion lanza invalid_argument.
template <typename Funcion>
bool lanzaInvalidArgument(Funcion funcion)
{
    try
    {
        funcion();
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }

    return false;
}

// Base de datos falsa para probar GestorTareas sin MySQL.
// Con "fallar = true" todas las operaciones fallan.
class RepositorioFalso : public RepositorioTareas
{
public:
    bool fallar = false;
    int siguienteId = 100;

    int insertar(const Tarea&, int) override
    {
        return fallar ? -1 : siguienteId++;
    }

    bool actualizarTarea(const Tarea&, int) override { return !fallar; }
    bool moverAPapelera(int, int) override { return !fallar; }
    bool recuperar(int, int) override { return !fallar; }
    bool eliminarTarea(int, int) override { return !fallar; }

    std::vector<std::unique_ptr<Tarea>> obtenerTareas(int) override
    {
        std::vector<std::unique_ptr<Tarea>> tareas;

        auto tarea = std::make_unique<TareaSinFecha>("De la base", "", true);
        tarea->asignarId(7);
        tarea->modificarEstado(Estado::EN_PROCESO);
        tareas.push_back(std::move(tarea));

        return tareas;
    }

    std::vector<std::unique_ptr<Tarea>> obtenerPapelera(int) override
    {
        std::vector<std::unique_ptr<Tarea>> tareas;

        auto tarea = std::make_unique<TareaConFecha>("Borrada", "", "01/01/2099");
        tarea->asignarId(3);
        tareas.push_back(std::move(tarea));

        return tareas;
    }
};

void pruebasFechas()
{
    verificar(validarFechaLimite("25/12/2026"), "Fecha futura es valida");
    verificar(validarFechaLimite("01/01/2020"), "Fecha atrasada tambien es valida");
    verificar(!validarFechaLimite("31/02/2026"), "31 de febrero no existe");
    verificar(validarFechaLimite("29/02/2028"), "29 de febrero en anio bisiesto es valido");
    verificar(validarFechaLimite(""), "Fecha vacia significa sin fecha limite");
    verificar(!validarFechaLimite("hola"), "Un texto que no es fecha es invalido");
}

void pruebasClaseFecha()
{
    verificar(Fecha(5, 3, 2027).aTexto() == "05/03/2027", "aTexto agrega ceros a la izquierda");
    verificar(Fecha(31, 12, 2026) < Fecha(1, 1, 2027), "31/12/2026 es antes que 01/01/2027");
    verificar(Fecha::desdeTexto("5/3/2027") == Fecha(5, 3, 2027),
              "desdeTexto acepta dia y mes de un digito");
    verificar(lanzaInvalidArgument([] { Fecha imposible(30, 2, 2027); }),
              "El constructor rechaza el 30 de febrero");
}

void pruebasValidacionTexto()
{
    verificar(lanzaInvalidArgument([] { TareaSinFecha t("", ""); }),
              "Titulo vacio no se acepta");
    verificar(lanzaInvalidArgument([] { TareaSinFecha t("    ", ""); }),
              "Titulo con solo espacios no se acepta");

    try
    {
        TareaSinFecha t("   ", "");
    }
    catch (const std::invalid_argument& e)
    {
        verificar(std::string(e.what()) == "La tarea necesita un titulo",
                  "Mensaje: La tarea necesita un titulo");
    }

    TareaSinFecha conEspacios("  Estudiar  ", "");
    verificar(conEspacios.obtenerTitulo() == "Estudiar", "El titulo se guarda sin espacios extra");

    verificar(!lanzaInvalidArgument([] { TareaSinFecha t(std::string(100, 'a'), ""); }),
              "Titulo de 100 caracteres se acepta");
    verificar(lanzaInvalidArgument([] { TareaSinFecha t(std::string(101, 'a'), ""); }),
              "Titulo de 101 caracteres no se acepta");
    verificar(!lanzaInvalidArgument([] { TareaSinFecha t("T", std::string(1000, 'a')); }),
              "Descripcion de 1000 caracteres se acepta");
    verificar(lanzaInvalidArgument([] { TareaSinFecha t("T", std::string(1001, 'a')); }),
              "Descripcion de 1001 caracteres no se acepta");

    // "ñ" ocupa 2 bytes pero es 1 caracter.
    std::string cienEnes;
    for (int i = 0; i < 100; i++)
    {
        cienEnes += "ñ";
    }
    verificar(!lanzaInvalidArgument([&] { TareaSinFecha t(cienEnes, ""); }),
              "100 letras con acento cuentan como 100 caracteres");

    TareaSinFecha tarea("Original", "");
    verificar(lanzaInvalidArgument([&] { tarea.modificarTitulo("  "); }),
              "modificarTitulo rechaza solo espacios");
    verificar(tarea.obtenerTitulo() == "Original", "Si falla, el titulo anterior se conserva");
}

void pruebasClases()
{
    TareaSinFecha simple("Leer", "");
    verificar(!simple.esPrioritaria(), "Por defecto es No prioritaria");
    verificar(simple.obtenerEstado() == Estado::PENDIENTE, "Se crea como Pendiente");
    verificar(simple.textoFechaLimite() == "Sin fecha limite", "Sin fecha muestra 'Sin fecha limite'");
    verificar(!simple.estaVencida(), "Sin fecha nunca se vence");
    verificar(simple.obtenerFechaCreacion() == Tarea::fechaActual(), "Fecha de creacion automatica");

    TareaConFecha ambas("Entregar", "", "1/1/2020", true);
    verificar(ambas.esPrioritaria() && ambas.tieneFechaLimite(),
              "Una tarea puede ser prioritaria Y tener fecha");
    verificar(ambas.textoFechaLimite() == "01/01/2020", "La fecha se guarda como dd/mm/aaaa");

    verificar(lanzaInvalidArgument([] { TareaConFecha t("X", "", ""); }),
              "TareaConFecha exige fecha");
    verificar(lanzaInvalidArgument([] { TareaConFecha t("X", "", "31/02/2026"); }),
              "TareaConFecha rechaza fechas que no existen");
    verificar(!ambas.modificarFechaLimite("30/02/2100"), "No se guarda una fecha que no existe");
    verificar(ambas.textoFechaLimite() == "01/01/2020", "Si la fecha es invalida se conserva la anterior");

    TareaSinFecha creada("Estudiar", "", true, "21/10/2026");
    verificar(creada.obtenerFechaCreacion() == "21/10/2026", "Respeta la fecha de creacion indicada");

    verificar(estadoDesdeEntero(1) == Estado::EN_PROCESO, "estadoDesdeEntero convierte bien");
    verificar(lanzaInvalidArgument([] { estadoDesdeEntero(5); }), "Estado invalido lanza error");
    verificar(estadoATexto(Estado::EN_PROCESO) == "En proceso", "Texto: En proceso");
    verificar(estadoATexto(Estado::COMPLETADO) == "Completado", "Texto: Completado");
}

void pruebasPolimorfismo()
{
    std::vector<std::unique_ptr<Tarea>> tareas;
    tareas.push_back(std::make_unique<TareaSinFecha>("A", ""));
    tareas.push_back(std::make_unique<TareaConFecha>("B", "", "01/01/2099"));

    verificar(tareas[0]->obtenerTipo() == "Sin fecha limite", "obtenerTipo polimorfico (sin fecha)");
    verificar(tareas[1]->obtenerTipo() == "Con fecha limite", "obtenerTipo polimorfico (con fecha)");
    verificar(!tareas[0]->tieneFechaLimite() && tareas[1]->tieneFechaLimite(),
              "tieneFechaLimite polimorfico");
    verificar(tareas[1]->textoFechaLimite() == "01/01/2099", "textoFechaLimite polimorfico");
}

void pruebasVencimiento()
{
    TareaConFecha vencida("Vencida", "", "01/01/2020");
    TareaConFecha futura("Futura", "", "01/01/2099");
    TareaConFecha deHoy("Hoy", "", Tarea::fechaActual());

    verificar(vencida.estaVencida() && vencida.seVeVencida(), "Fecha pasada se ve en rojo");
    verificar(!futura.estaVencida(), "Fecha futura no esta vencida");
    verificar(!deHoy.estaVencida(), "La fecha de hoy vence hasta que termine el dia");

    vencida.modificarEstado(Estado::COMPLETADO);
    verificar(!vencida.seVeVencida(), "Una completada no se ve vencida");

    vencida.modificarEstado(Estado::PENDIENTE);
    verificar(vencida.seVeVencida(), "Al sacarla de Completado se vuelve a revisar");
}

void pruebasSobrecargaMenorQue()
{
    TareaConFecha cercana("C", "", "01/01/2099");
    TareaConFecha lejana("D", "", "01/01/2100");

    verificar(cercana < lejana, "La fecha mas cercana es menor");
    verificar(!(lejana < cercana), "La fecha mas lejana no es menor");

    TareaSinFecha primera("1", "");
    TareaSinFecha segunda("2", "");
    primera.asignarId(1);
    segunda.asignarId(2);

    verificar(primera < segunda, "Tarea se ordena por ID");
}

void pruebasLista()
{
    ListaTareas lista;
    int a = lista.agregarTarea(ListaTareas::crearTarea("A", "", false, ""));
    lista.agregarTarea(ListaTareas::crearTarea("B", "", true, "01/01/2099"));

    verificar(a == 1, "Cada lista empieza sus IDs en 1");
    verificar(lista.cantidad() == 2, "Se agregaron 2 tareas");
    verificar(!lista.buscarTarea(1)->tieneFechaLimite(), "crearTarea sin fecha -> TareaSinFecha");
    verificar(lista.buscarTarea(2)->tieneFechaLimite(), "crearTarea con fecha -> TareaConFecha");

    lista.agregarTarea(ListaTareas::crearTarea("A", "", false, ""));
    verificar(lista.cantidad() == 3, "Se permiten tareas con el mismo titulo");

    // ID que viene de la base de datos.
    auto deLaBase = std::make_unique<TareaSinFecha>("De la base", "");
    deLaBase->asignarId(50);
    verificar(lista.agregarTarea(std::move(deLaBase)) == 50, "Se respeta el ID que ya trae la tarea");

    int siguiente = lista.agregarTarea(ListaTareas::crearTarea("Nueva", "", false, ""));
    verificar(siguiente == 51, "El siguiente ID queda despues del mas grande");

    auto repetida = std::make_unique<TareaSinFecha>("Repetida", "");
    repetida->asignarId(50);
    verificar(lanzaInvalidArgument([&] { lista.agregarTarea(std::move(repetida)); }),
              "No se aceptan dos tareas con el mismo ID");
}

void pruebasEditar()
{
    ListaTareas lista;
    int id = lista.agregarTarea(
        std::make_unique<TareaSinFecha>("Original", "desc", false, "15/03/2026")
    );
    lista.cambiarEstado(id, Estado::EN_PROCESO);

    // Agregar fecha: pasa de TareaSinFecha a TareaConFecha.
    lista.editarTarea(id, "Editada", "nueva", true, "01/01/2099");
    Tarea* tarea = lista.buscarTarea(id);

    verificar(tarea->tieneFechaLimite(), "Al agregar fecha cambia a TareaConFecha");
    verificar(tarea->obtenerTitulo() == "Editada" && tarea->esPrioritaria(),
              "Se guardan el titulo y la prioridad nuevos");
    verificar(tarea->obtenerFechaCreacion() == "15/03/2026", "Se conserva la fecha de creacion");
    verificar(tarea->obtenerEstado() == Estado::EN_PROCESO, "Se conserva el estado");
    verificar(tarea->obtenerId() == id, "Se conserva el ID");

    // Quitar fecha: regresa a TareaSinFecha.
    lista.editarTarea(id, "Editada", "nueva", true, "");
    verificar(!lista.buscarTarea(id)->tieneFechaLimite(), "Al quitar la fecha cambia a TareaSinFecha");

    // Dato invalido: no cambia nada.
    verificar(lanzaInvalidArgument([&] { lista.editarTarea(id, "   ", "", false, ""); }),
              "Editar con titulo vacio lanza error");
    verificar(lista.buscarTarea(id)->obtenerTitulo() == "Editada", "Si la edicion falla, la tarea no cambia");

    verificar(!lista.editarTarea(999, "X", "", false, ""), "Editar un ID inexistente regresa false");
}

void pruebasPapelera()
{
    ListaTareas lista;
    int a = lista.agregarTarea(ListaTareas::crearTarea("A", "", false, ""));
    int b = lista.agregarTarea(ListaTareas::crearTarea("B", "", false, ""));
    lista.cambiarEstado(b, Estado::COMPLETADO);

    verificar(lista.moverAPapelera(b), "Se puede enviar a la papelera");
    verificar(lista.cantidad() == 1, "La papelera no cuenta en el total");
    verificar(lista.cantidadCompletadas() == 0, "La papelera no cuenta en completadas");
    verificar(lista.obtenerPorEstado(Estado::COMPLETADO).empty(), "Sale de su columna");
    verificar(lista.obtenerPapelera().size() == 1, "Aparece en la papelera");
    verificar(lista.obtenerTareas(FiltroTareas::TODAS).size() == 1, "Los listados excluyen la papelera");
    verificar(!lista.cambiarEstado(b, Estado::PENDIENTE), "No se mueve una tarea de la papelera");

    verificar(lista.recuperar(b), "Se puede recuperar");
    verificar(lista.buscarTarea(b)->obtenerEstado() == Estado::COMPLETADO,
              "Regresa a su estado anterior");
    verificar(!lista.recuperar(b), "No se recupera una tarea que no esta en la papelera");

    verificar(!lista.eliminarPermanente(a), "No se borra una tarea que no esta en la papelera");
    lista.moverAPapelera(a);
    verificar(lista.eliminarPermanente(a), "Se borra para siempre desde la papelera");
    verificar(!lista.existeTarea(a), "Ya no existe");
    verificar(lista.existeTarea(b), "Las demas conservan su ID");
}

void pruebasContadores()
{
    ListaTareas vacia;
    verificar(vacia.porcentajeProgreso() == 0, "Tablero vacio: progreso 0 %");
    verificar(vacia.textoResumen() == "0 tareas · 0 completadas", "Resumen vacio");

    ListaTareas lista;
    for (int i = 0; i < 3; i++)
    {
        lista.agregarTarea(ListaTareas::crearTarea("T", "", false, ""));
    }
    lista.cambiarEstado(1, Estado::COMPLETADO);
    lista.cambiarEstado(2, Estado::EN_PROCESO);

    verificar(lista.cantidadPorEstado(Estado::PENDIENTE) == 1, "Contador Pendiente");
    verificar(lista.cantidadPorEstado(Estado::EN_PROCESO) == 1, "Contador En proceso");
    verificar(lista.cantidadPorEstado(Estado::COMPLETADO) == 1, "Contador Completado");
    verificar(lista.porcentajeProgreso() == 33, "1 de 3 completadas = 33 %");
    verificar(lista.textoResumen() == "3 tareas · 1 completada", "Resumen: 3 tareas · 1 completada");

    lista.moverAPapelera(3);
    verificar(lista.porcentajeProgreso() == 50, "Sin la papelera: 1 de 2 = 50 %");

    lista.limpiar();
    verificar(lista.cantidad() == 0, "limpiar() deja la lista vacia");
}

void pruebasFiltros()
{
    ListaTareas lista;
    lista.agregarTarea(ListaTareas::crearTarea("Nada", "", false, ""));
    lista.agregarTarea(ListaTareas::crearTarea("Solo prioridad", "", true, ""));
    lista.agregarTarea(ListaTareas::crearTarea("Fecha lejana", "", false, "15/01/2099"));
    lista.agregarTarea(ListaTareas::crearTarea("Ambas", "", true, "31/12/2098"));
    lista.agregarTarea(ListaTareas::crearTarea("Borrada", "", true, "01/01/2098"));
    lista.moverAPapelera(5);

    std::vector<Tarea*> todas = lista.obtenerTareas(FiltroTareas::TODAS);
    std::vector<Tarea*> conFecha = lista.obtenerTareas(FiltroTareas::CON_FECHA);
    std::vector<Tarea*> prioritarias = lista.obtenerTareas(FiltroTareas::PRIORITARIAS);
    std::vector<Tarea*> ambas = lista.obtenerTareas(FiltroTareas::PRIORITARIAS_CON_FECHA);

    verificar(todas.size() == 4, "Todas: 4 (sin la papelera)");
    verificar(conFecha.size() == 2, "Con fecha limite: 2");
    verificar(conFecha[0]->obtenerTitulo() == "Ambas", "Con fecha: la mas cercana primero");
    verificar(prioritarias.size() == 2, "Con prioridad: 2");
    verificar(ambas.size() == 1 && ambas[0]->obtenerTitulo() == "Ambas",
              "Con fecha Y prioridad: solo las que cumplen las dos");
}

void pruebasGestor()
{
    // Sin base de datos: trabaja en memoria.
    GestorTareas local;
    int id = local.crear("Local", "", false, "");
    verificar(id == 1, "Sin base: la lista asigna el ID");
    verificar(lanzaInvalidArgument([&] { local.crear("  ", "", false, ""); }),
              "El gestor tambien valida el titulo");

    // Con base de datos falsa.
    RepositorioFalso base;
    GestorTareas gestor(&base, 1);

    gestor.cargar();
    verificar(gestor.obtenerLista().cantidad() == 1, "cargar() trae las tareas del tablero");
    verificar(gestor.obtenerLista().obtenerPapelera().size() == 1, "cargar() trae la papelera");
    verificar(gestor.obtenerLista().buscarTarea(7)->obtenerEstado() == Estado::EN_PROCESO,
              "Las tareas cargadas conservan su estado");

    int nueva = gestor.crear("Nueva", "", true, "");
    verificar(nueva == 100, "Con base: el ID lo da la base de datos");

    // La base falla: nada cambia.
    base.fallar = true;

    verificar(gestor.crear("No se guarda", "", false, "") == -1, "Si la base falla, crear regresa -1");
    verificar(gestor.obtenerLista().cantidad() == 2, "...y la tarea no aparece en el tablero");

    verificar(!gestor.mover(nueva, Estado::COMPLETADO), "Si la base falla, mover regresa false");
    verificar(gestor.obtenerLista().buscarTarea(nueva)->obtenerEstado() == Estado::PENDIENTE,
              "...y la tarea regresa a su columna anterior");

    verificar(!gestor.editar(nueva, "Otro", "", false, ""), "Si la base falla, editar regresa false");
    verificar(gestor.obtenerLista().buscarTarea(nueva)->obtenerTitulo() == "Nueva",
              "...y la tarea no cambia");

    verificar(!gestor.mandarAPapelera(nueva), "Si la base falla, no se envia a la papelera");
    verificar(!gestor.obtenerLista().buscarTarea(nueva)->estaEnPapelera(), "...y sigue en el tablero");

    // La base funciona otra vez.
    base.fallar = false;

    verificar(gestor.mover(nueva, Estado::COMPLETADO), "Mover con la base funcionando");
    verificar(gestor.mover(nueva, Estado::COMPLETADO), "Soltarla en su misma columna no falla");
    verificar(gestor.mandarAPapelera(nueva), "Enviar a la papelera");
    verificar(gestor.recuperar(nueva), "Recuperar");
    verificar(gestor.obtenerLista().buscarTarea(nueva)->obtenerEstado() == Estado::COMPLETADO,
              "Recuperada vuelve a Completado");
    verificar(gestor.eliminarPermanente(3), "Eliminar para siempre desde la papelera");

    gestor.cerrarSesion();
    verificar(gestor.obtenerLista().cantidad() == 0, "Cerrar sesion limpia los datos");
    verificar(!gestor.tieneBaseDeDatos(), "Cerrar sesion suelta la base de datos");

    // Otra cuenta en el mismo gestor (la interfaz usa uno solo).
    gestor.iniciarSesion(&base, 2);
    verificar(gestor.tieneBaseDeDatos() && gestor.obtenerLista().cantidad() == 0,
              "iniciarSesion empieza con la lista vacia");
    gestor.cargar();
    verificar(gestor.obtenerLista().cantidad() == 1, "...y cargar() trae las tareas de esa cuenta");
}

void pruebasExportar()
{
    ListaTareas lista;
    lista.agregarTarea(ListaTareas::crearTarea("Con \"comillas\" y \\ diagonal", "", true, "05/12/2026"));
    lista.agregarTarea(ListaTareas::crearTarea("Sin fecha: ñandú", "Línea 1\nLínea 2", false, ""));
    lista.agregarTarea(ListaTareas::crearTarea("Vencida", "x", true, "01/01/2020"));
    lista.agregarTarea(ListaTareas::crearTarea("En papelera", "x", true, "01/01/2099"));
    lista.moverAPapelera(4);

    // ---------- Textos del archivo ----------
    verificar(Exportador::fechaISO("05/12/2026") == "2026-12-05", "Fecha como AAAA-MM-DD");
    verificar(Exportador::textoEstado(Estado::EN_PROCESO) == "en_proceso", "Estado en_proceso");
    verificar(Exportador::textoFiltro(FiltroTareas::PRIORITARIAS_CON_FECHA)
              == "prioritarias_con_fecha_limite", "Texto del filtro");

    // ---------- Filtro: prioritarias con fecha (incluye la vencida, no la papelera) ----------
    std::vector<Tarea*> tareas = lista.obtenerTareas(FiltroTareas::PRIORITARIAS_CON_FECHA);
    verificar(tareas.size() == 2, "Prioritarias con fecha: incluye vencidas y excluye papelera");

    std::string json = Exportador::generarJSON(tareas, "Paulina", FiltroTareas::PRIORITARIAS_CON_FECHA);
    verificar(json.find("\"usuario\": \"Paulina\"") != std::string::npos, "Incluye el usuario");
    verificar(json.find("\"cantidad_tareas\": 2") != std::string::npos, "Incluye la cantidad");
    verificar(json.find("\"filtro\": \"prioritarias_con_fecha_limite\"") != std::string::npos, "Incluye el filtro");
    verificar(json.find("\"fecha_limite\": \"2026-12-05\"") != std::string::npos, "Fecha limite en AAAA-MM-DD");
    verificar(json.find("\"titulo\": \"Con \\\"comillas\\\" y \\\\ diagonal\"") != std::string::npos,
              "Comillas y diagonal no rompen el JSON");
    verificar(json.find("\"prioritaria\": true") != std::string::npos, "Prioridad como true");
    verificar(json.find("\"estado\": \"pendiente\"") != std::string::npos, "Estado como pendiente");
    verificar(json.find("contrasena") == std::string::npos, "No incluye contraseñas");

    // ---------- Todas: sin fecha = null, acentos y saltos de linea ----------
    json = Exportador::generarJSON(lista.obtenerTareas(FiltroTareas::TODAS), "Ana", FiltroTareas::TODAS);
    verificar(json.find("\"fecha_limite\": null") != std::string::npos, "Sin fecha limite = null");
    verificar(json.find("ñandú") != std::string::npos, "Conserva acentos (UTF-8)");
    verificar(json.find("Línea 1\\nLínea 2") != std::string::npos, "Salto de linea escapado");
    verificar(json.find("\"descripcion\": \"\"") != std::string::npos, "Sin descripcion = \"\"");

    // ---------- Archivo ----------
    std::string ruta = "prueba_exportar.json";
    verificar(Exportador::exportarJSON(tareas, "Paulina", FiltroTareas::PRIORITARIAS_CON_FECHA, ruta),
              "Se exporta a JSON");
    std::remove(ruta.c_str());

    verificar(!Exportador::exportarJSON(tareas, "Paulina", FiltroTareas::TODAS,
                                        "/carpeta/que/no/existe/x.json"),
              "Si no se puede escribir, regresa false");
}

void pruebasUsuarios()
{
    verificar(validarCorreo("ana@correo.com"), "Correo valido");
    verificar(!validarCorreo("anacorreo.com"), "Correo sin @ es invalido");
    verificar(!validarCorreo("ana@correo"), "Correo sin punto despues del @ es invalido");
    verificar(!validarCorreo("ana @correo.com"), "Correo con espacios es invalido");
    verificar(!validarCorreo("   "), "Correo con solo espacios es invalido");
    verificar(!validarNombreUsuario("   "), "Nombre con solo espacios es invalido");
    verificar(validarContrasena("12345678"), "Contrasena de 8 caracteres es valida");
    verificar(!validarContrasena("1234567"), "Contrasena de 7 caracteres es invalida");
    verificar(validarContrasena("  12 34 "), "Los espacios cuentan en la contrasena");

    Usuario usuario(1, " Ana ", "ana@correo.com");
    verificar(usuario.obtenerNombre() == "Ana", "Usuario guarda el nombre sin espacios extra");
    verificar(lanzaInvalidArgument([] { Usuario u(1, "Ana", "no-es-correo"); }),
              "Usuario rechaza un correo invalido");
}

int main()
{
    pruebasFechas();
    pruebasClaseFecha();
    pruebasValidacionTexto();
    pruebasClases();
    pruebasPolimorfismo();
    pruebasVencimiento();
    pruebasSobrecargaMenorQue();
    pruebasLista();
    pruebasEditar();
    pruebasPapelera();
    pruebasContadores();
    pruebasFiltros();
    pruebasGestor();
    pruebasExportar();
    pruebasUsuarios();

    std::cout << "\nPruebas fallidas: " << fallos << "\n";

    if (fallos == 0)
    {
        return 0;
    }

    return 1;
}
