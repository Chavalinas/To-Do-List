#include "Exportador.h"

#include "../Clases Tareas/fecha.h"
#include "../Clases Tareas/TareaConFecha.h"

#include <cstdio>
#include <fstream>
#include <stdexcept>

using namespace std;

// Escribe el texto entre comillas y "escapa" lo que romperia el JSON:
// comillas, diagonal invertida y caracteres de control (saltos de linea...).
// Los acentos y la ñ se dejan tal cual (el archivo es UTF-8).
static string textoJSON(const string& texto)
{
    string resultado = "\"";

    for (unsigned char c : texto)
    {
        switch (c)
        {
        case '"':  resultado += "\\\""; break;
        case '\\': resultado += "\\\\"; break;
        case '\n': resultado += "\\n";  break;
        case '\r': resultado += "\\r";  break;
        case '\t': resultado += "\\t";  break;
        case '\b': resultado += "\\b";  break;
        case '\f': resultado += "\\f";  break;
        default:
            if (c < 0x20)
            {
                // Otros caracteres de control: \u00XX
                char codigo[8];
                snprintf(codigo, sizeof(codigo), "\\u%04x", c);
                resultado += codigo;
            }
            else
            {
                resultado += static_cast<char>(c);
            }
        }
    }

    resultado += "\"";

    return resultado;
}

string Exportador::textoFiltro(FiltroTareas filtro)
{
    switch (filtro)
    {
    case FiltroTareas::PRIORITARIAS:
        return "prioritarias";
    case FiltroTareas::CON_FECHA:
        return "con_fecha_limite";
    case FiltroTareas::PRIORITARIAS_CON_FECHA:
        return "prioritarias_con_fecha_limite";
    case FiltroTareas::TODAS:
    default:
        return "todas";
    }
}

string Exportador::textoEstado(Estado estado)
{
    if (estado == Estado::PENDIENTE)
    {
        return "pendiente";
    }

    if (estado == Estado::EN_PROCESO)
    {
        return "en_proceso";
    }

    return "completado";
}

string Exportador::fechaISO(const string& fecha)
{
    try
    {
        Fecha f = Fecha::desdeTexto(fecha);

        char texto[16];
        snprintf(texto, sizeof(texto), "%04d-%02d-%02d",
                 f.obtenerAnio(), f.obtenerMes(), f.obtenerDia());
        return texto;
    }
    catch (const invalid_argument&)
    {
        // Si ya viene en otro formato (por ejemplo, de la base de datos),
        // se deja como esta.
        return fecha;
    }
}

string Exportador::generarJSON(
    const vector<Tarea*>& tareas,
    const string& nombreUsuario,
    FiltroTareas filtro
)
{
    string json = "{\n";
    json += "  \"usuario\": " + textoJSON(nombreUsuario) + ",\n";
    json += "  \"fecha_exportacion\": " + textoJSON(fechaISO(Fecha::hoy().aTexto())) + ",\n";
    json += "  \"filtro\": " + textoJSON(textoFiltro(filtro)) + ",\n";
    json += "  \"cantidad_tareas\": " + to_string(tareas.size()) + ",\n";
    json += "  \"tareas\": [";

    for (size_t i = 0; i < tareas.size(); i++)
    {
        const Tarea* tarea = tareas[i];

        // Polimorfismo: solo las TareaConFecha tienen fecha limite.
        string fechaLimite = "null";
        if (tarea->tieneFechaLimite())
        {
            const auto* conFecha = dynamic_cast<const TareaConFecha*>(tarea);
            if (conFecha)
            {
                fechaLimite = textoJSON(fechaISO(conFecha->obtenerFechaLimite()));
            }
        }

        json += (i == 0) ? "\n" : ",\n";
        json += "    {\n";
        json += "      \"id\": " + to_string(tarea->obtenerId()) + ",\n";
        json += "      \"titulo\": " + textoJSON(tarea->obtenerTitulo()) + ",\n";
        json += "      \"descripcion\": " + textoJSON(tarea->obtenerDescripcion()) + ",\n";
        json += "      \"fecha_creacion\": " + textoJSON(fechaISO(tarea->obtenerFechaCreacion())) + ",\n";
        json += "      \"fecha_limite\": " + fechaLimite + ",\n";
        json += string("      \"prioritaria\": ") + (tarea->esPrioritaria() ? "true" : "false") + ",\n";
        json += "      \"estado\": " + textoJSON(textoEstado(tarea->obtenerEstado())) + "\n";
        json += "    }";
    }

    json += tareas.empty() ? "]\n" : "\n  ]\n";
    json += "}\n";

    return json;
}

bool Exportador::exportarJSON(
    const vector<Tarea*>& tareas,
    const string& nombreUsuario,
    FiltroTareas filtro,
    const string& ruta
)
{
    // Modo binario: se escribe exactamente el texto UTF-8, sin cambios.
    ofstream archivo(ruta, ios::binary);

    if (!archivo)
    {
        return false;
    }

    archivo << generarJSON(tareas, nombreUsuario, filtro);

    // Revisa que todo se haya escrito bien.
    archivo.close();

    return !archivo.fail();
}
