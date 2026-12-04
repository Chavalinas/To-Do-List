#pragma once

#include <QWidget>
#include <QString>

class QCalendarWidget;
class Tarea;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelAnadirTarea;
}
QT_END_NAMESPACE

//PANEL AÑADIR / EDITAR TAREA
// entra por la derecha al presionar "Nueva tarea" (o al dar clic en una tarjeta).
// El .ui solo dice donde va cada cosa; los colores, textos y tamaños
// estan en panelanadirtarea.cpp (comentarios DISEÑO)
class PanelAnadirTarea : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    static const int ANCHO = 589;   // ancho fijo del panel

    explicit PanelAnadirTarea(QWidget *parent = nullptr);   // constructor
    ~PanelAnadirTarea() override;   // destructor

    void limpiar();   // formulario vacio ("Añadir tarea")

    void cargar(const Tarea& tarea);   // formulario con los datos de una tarea ("Editar tarea")

    // Getters (lo que el usuario escribio)
    QString titulo() const;
    QString descripcion() const;
    bool tieneFechaLimite() const;
    QString fechaLimite() const;   // dd/mm/aaaa, o vacia si no tiene
    bool esPrioritaria() const;

    bool hayCambios() const;   // ¿cambio algo desde que se abrio?

    bool validar();   // revisa titulo y fecha (marca en rojo lo que este mal)

    void ponerGuardando(bool guardando);   // desactiva "Guardar" mientras se guarda

    void mostrarErrorGuardar();   // "No se pudieron guardar los cambios"

    bool confirmarCierre();   // pregunta "¿Descartar los cambios?"

signals:
    void guardarPedido();   // clic en "Guardar"
    void cerrarPedido();   // clic en "Cancelar", la X o Esc

private:
    Ui::PanelAnadirTarea *ui;   // acceso a lo que esta en el .ui
    QCalendarWidget *calendario;   // calendario para elegir la fecha

    // como estaba el formulario al abrirse
    struct Datos
    {
        QString titulo;
        QString descripcion;
        bool conFecha = false;
        QString fecha;
        bool prioritaria = false;
    };
    Datos inicial;

    // 1. DISEÑO
    void aplicarDiseno();
    QWidget *crearBotonCalendario();   // icono del calendario dentro del campo de fecha
    void crearCalendario();

    // 2. ANIMACIONES
    void mostrarError(QWidget *campo, QWidget *mensaje, bool hayError);   // borde rojo y mensaje

    // 3. CONEXIONES
    void conectarBotones(QWidget *botonCalendario);

    // 4. FUNCIONES
    Datos datosActuales() const;   // lo que esta escrito ahorita
    void abrirCalendario();   // muestra el calendario debajo del campo
    void limitarDescripcion();   // maximo 1,000 caracteres
};
