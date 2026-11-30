#pragma once

#include <string>

#include "Clases Tareas/Tarea.h"

// Tarea cuyo dato propio es la fecha limite (obligatoria).
class TareaConFecha : public Tarea
{
private:
    std::string fechaLimite;

public:
    // Lanza invalid_argument si la fecha limite no es valida.
    TareaConFecha(
        const std::string& titulo,
        const std::string& descripcion,
        const std::string& fechaLimite,
        bool prioritaria = false
    );

    // Usa una fecha de creacion ya obtenida.
    TareaConFecha(
        const std::string& titulo,
        const std::string& descripcion,
        const std::string& fechaLimite,
        bool prioritaria,
        const std::string& fechaCreacion
    );

    std::string obtenerFechaLimite() const;

    // Regresa false (y conserva la fecha anterior) si la fecha no es valida.
    bool modificarFechaLimite(const std::string& nuevaFecha);

    // La fecha mas cercana va primero; si empatan, por ID.
    bool operator<(const TareaConFecha& otra) const;

    bool tieneFechaLimite() const override;
    std::string textoFechaLimite() const override;

    // Vencida = la fecha limite ya paso (hoy todavia no cuenta como vencida).
    bool estaVencida() const override;

    std::string obtenerTipo() const override;
};
