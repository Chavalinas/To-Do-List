#pragma once
#include <string>

// Estados para una tarea 
enum class Estado
{
    PENDIENTE = 0,
    EN_PROCESO = 1,
    COMPLETADO = 2
};

// Convierte el estado a texto para mostrarlo.
inline std::string estadoATexto(Estado estado)
{
    if (estado == Estado::PENDIENTE)
    {
        return "Pendiente";
    }

    if (estado == Estado::EN_PROCESO)
    {
        return "En proceso";
    }

    return "Completado";
}

// Convierte la prioridad a texto para mostrarla.
inline std::string prioridadATexto(bool prioritaria)
{
    if (prioritaria)
    {
        return "Prioritaria";
    }

    return "No prioritaria";
}

Estado estadoDesdeEntero(int valor); // Convierte numero a estado

// --- CLASE BASE --- //
class Tarea
{
protected:
    std::string titulo;
    std::string descripcion;
    Estado estado;
    std::string fechaCreacion;
    int id;

    bool prioritaria;
    bool enPapelera;

public:

    Tarea(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria = false
    );

    Tarea(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria,
        const std::string& fechaCreacion
    );

    static std::string fechaActual(); 

    // Getters 
    std::string obtenerTitulo() const;
    std::string obtenerDescripcion() const;
    Estado obtenerEstado() const;
    std::string obtenerFechaCreacion() const;
    int obtenerId() const;
    bool esPrioritaria() const;
    bool estaEnPapelera() const;

    // Modificadores 
    void modificarTitulo(const std::string& nuevoTitulo); 
    void modificarDescripcion(const std::string& nuevaDescripcion);
    void modificarEstado(Estado nuevoEstado);
    void modificarPrioridad(bool nuevaPrioridad);
    void asignarId(int nuevoId);
    void mandarAPapelera();
    void sacarDePapelera();

    bool operator<(const Tarea& otra) const; //sobrecarga (ordena las fechas de creacion)
    virtual bool tieneFechaLimite() const = 0; // Indica si la tarea tiene fecha limite
    virtual std::string textoFechaLimite() const = 0; // Fecha limte en string 
    virtual bool estaVencida() const = 0; 
    virtual std::string obtenerTipo() const = 0; // Devuelve el tipo de tarea (TareaSimple o TareaConFechaLimite)
    bool seVeVencida() const; 
    virtual void mostrar() const;
    virtual ~Tarea() = default; // Destructor de la clase
};
