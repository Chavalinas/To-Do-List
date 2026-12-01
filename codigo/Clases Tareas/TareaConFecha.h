#pragma once

#include <string>
#include "Tarea.h"

class TareaConFecha : public Tarea // clase hija de Tarea
{
private:
    std::string fechaLimite;

public:
    TareaConFecha(
        const std::string& titulo,
        const std::string& descripcion,
        const std::string& fechaLimite,
        bool prioritaria = false
    );

    TareaConFecha(
        const std::string& titulo,
        const std::string& descripcion,
        const std::string& fechaLimite,
        bool prioritaria,
        const std::string& fechaCreacion
    );

    std::string obtenerFechaLimite() const;

    bool modificarFechaLimite(const std::string& nuevaFecha);
    bool operator<(const TareaConFecha& otra) const;
    bool tieneFechaLimite() const override;
    std::string textoFechaLimite() const override;
    bool estaVencida() const override;
    std::string obtenerTipo() const override;
};
