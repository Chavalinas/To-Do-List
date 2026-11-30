#pragma once

#include <string>

#include "Clases Tareas/Tarea.h"

// Tarea que no tiene fecha limite.
// Nunca se vence y muestra "Sin fecha limite".
class TareaSinFecha : public Tarea
{
public:
    TareaSinFecha(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria = false
    );

    // Usa una fecha de creacion ya obtenida.
    TareaSinFecha(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaCreacion
    );

    bool tieneFechaLimite() const override;
    std::string textoFechaLimite() const override;
    bool estaVencida() const override;
    std::string obtenerTipo() const override;
};
