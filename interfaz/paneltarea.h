#pragma once

#include <QWidget>
#include <QString>

class QCalendarWidget;
class Tarea;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelTarea;
}
QT_END_NAMESPACE

// Panel lateral "Añadir tarea" / "Editar tarea".
// Es el mismo panel para las dos cosas: para editar se llena con cargar().
// El acomodo y los colores estan en paneltarea.ui (se edita en Design).
// Valida los datos con las mismas funciones que usa la consola.
class PanelTarea : public QWidget
{
    Q_OBJECT

public:
    // Ancho fijo del panel.
    static const int ANCHO = 589;

    explicit PanelTarea(QWidget *parent = nullptr);
    ~PanelTarea() override;

    // Deja el formulario vacio y listo para una tarea nueva ("Añadir tarea").
    void limpiar();

    // Llena el formulario con los datos de una tarea ("Editar tarea").
    void cargar(const Tarea& tarea);

    // Datos escritos.
    QString titulo() const;
    QString descripcion() const;
    bool tieneFechaLimite() const;
    QString fechaLimite() const;   // dd/mm/aaaa, o vacia si no tiene
    bool esPrioritaria() const;

    // true si el usuario cambio algo respecto a como se abrio el panel
    // (vacio al añadir, o los datos de la tarea al editar).
    bool hayCambios() const;

    // Revisa titulo y fecha; marca en rojo lo que este mal.
    bool validar();

    // Desactiva "Guardar" mientras se guarda (evita guardados repetidos).
    void ponerGuardando(bool guardando);

    // "No se pudieron guardar los cambios. Intentalo de nuevo"
    // (los datos escritos se conservan).
    void mostrarErrorGuardar();

    // Pregunta "¿Descartar los cambios?" si hay algo escrito.
    // Regresa true si se puede cerrar.
    bool confirmarCierre();

signals:
    void guardarPedido();
    void cerrarPedido();

private:
    Ui::PanelTarea *ui;
    QCalendarWidget *calendario;

    // Como estaba el formulario al abrirse (para saber si hubo cambios).
    struct Datos
    {
        QString titulo;
        QString descripcion;
        bool conFecha = false;
        QString fecha;
        bool prioritaria = false;
    };
    Datos inicial;

    Datos datosActuales() const;

    void mostrarError(QWidget *campo, QWidget *mensaje, bool hayError);
    void abrirCalendario();
    void limitarDescripcion();
};
