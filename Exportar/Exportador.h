#pragma once

#include <string>
#include <vector>

#include "../Clases Tareas/Tarea.h"
#include "../Lista de tareas/Listatareas.h"

// Escribe tareas en un archivo JSON (UTF-8).
//
// Ejemplo del archivo:
// {
//   "usuario": "Paulina",
//   "fecha_exportacion": "2026-11-29",
//   "filtro": "prioritarias_con_fecha_limite",
//   "cantidad_tareas": 1,
//   "tareas": [
//     {
//       "id": 1,
//       "titulo": "Estudiar POO",
//       "descripcion": "Repasar herencia y polimorfismo",
//       "fecha_creacion": "2026-11-23",
//       "fecha_limite": "2026-12-05",       (null si no tiene)
//       "prioritaria": true,
//       "estado": "pendiente"               (pendiente, en_proceso o completado)
//     }
//   ]
// }
//
// No se incluye ninguna contraseña. Exportar no modifica las tareas.
class Exportador
{
public:
    // Texto del filtro para el archivo: "todas", "prioritarias",
    // "con_fecha_limite" o "prioritarias_con_fecha_limite".
    static std::string textoFiltro(FiltroTareas filtro);

    // Estado para el archivo: "pendiente", "en_proceso" o "completado".
    static std::string textoEstado(Estado estado);

    // Convierte "dd/mm/aaaa" en "aaaa-mm-dd".
    static std::string fechaISO(const std::string& fecha);

    // Arma el texto JSON completo (fecha de exportacion = hoy).
    static std::string generarJSON(
        const std::vector<Tarea*>& tareas,
        const std::string& nombreUsuario,
        FiltroTareas filtro
    );

    // Regresa true si se pudo escribir el archivo.
    // Quien lo llama revisa antes si la lista esta vacia
    // para mostrar "No hay tareas que coincidan con esta opcion"
    // (en ese caso no se genera el archivo).
    static bool exportarJSON(
        const std::vector<Tarea*>& tareas,
        const std::string& nombreUsuario,
        FiltroTareas filtro,
        const std::string& ruta
    );
};
