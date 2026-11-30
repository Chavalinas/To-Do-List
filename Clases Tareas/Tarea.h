#pragma once

#include <string>

// Estados posibles de una tarea (una columna del tablero cada uno).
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

// Convierte un numero (0, 1 o 2) en Estado.
// Sirve para datos que llegan como numero (por ejemplo, de la base de datos).
// Lanza invalid_argument si el numero no es un estado valido.
Estado estadoDesdeEntero(int valor);

// Clase base abstracta: guarda lo que tienen en comun todas las tareas.
// Las hijas se distinguen por la fecha limite:
//   TareaSinFecha  -> no tiene fecha limite
//   TareaConFecha  -> tiene fecha limite obligatoria
class Tarea
{
protected:
    std::string titulo;
    std::string descripcion;
    Estado estado;
    std::string fechaCreacion;
    int id;

    // Toda tarea es prioritaria o no prioritaria.
    bool prioritaria;

    // Una tarea en la papelera conserva su estado,
    // asi ese estado funciona como su "estado anterior" al recuperarla.
    bool enPapelera;

public:
    // La fecha de creacion se genera automaticamente.
    // Lanza invalid_argument si el titulo esta vacio (o solo espacios),
    // si pasa de 100 caracteres o si la descripcion pasa de 1,000.
    Tarea(
        const std::string& titulo,
        const std::string& descripcion,
        bool prioritaria = false
    );

    // Usa una fecha de creacion ya obtenida (por ejemplo, de la base de datos).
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

    // Modificadores (titulo y descripcion validan igual que el constructor)
    void modificarTitulo(const std::string& nuevoTitulo);
    void modificarDescripcion(const std::string& nuevaDescripcion);
    void modificarEstado(Estado nuevoEstado);
    void modificarPrioridad(bool nuevaPrioridad);

    // El ID se asigna una sola vez.
    void asignarId(int nuevoId);

    // Papelera
    void mandarAPapelera();
    void sacarDePapelera();

    // Orden natural de las tareas: por ID (orden de creacion).
    // Permite ordenar con std::sort.
    bool operator<(const Tarea& otra) const;

    // Polimorfismo: cada hija responde a su manera.
    virtual bool tieneFechaLimite() const = 0;

    // La fecha limite como texto, o "Sin fecha limite".
    virtual std::string textoFechaLimite() const = 0;

    // Indica si la fecha limite ya paso.
    virtual bool estaVencida() const = 0;

    virtual std::string obtenerTipo() const = 0;

    // Vencida y no completada: es la que se pinta en rojo.
    // Una tarea completada nunca se muestra como vencida.
    bool seVeVencida() const;

    // Muestra todos los datos de la tarea en consola.
    // Usa los metodos virtuales, por eso sirve para cualquier hija.
    virtual void mostrar() const;

    virtual ~Tarea() = default;
};
