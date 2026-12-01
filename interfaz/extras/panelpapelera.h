#pragma once

#include <QWidget>
#include <QList>
#include <vector>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class ElementoPapelera;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelPapelera;
}
QT_END_NAMESPACE

// Ventana "Papelera": aparece en medio del tablero.
// Muestra las tareas eliminadas; se pueden seleccionar varias para
// recuperarlas (regresan a su columna) o eliminarlas para siempre.
// El acomodo y los colores estan en panelpapelera.ui (se edita en Design).
// Toda la informacion sale de GestorTareas (la misma logica que la consola).
class PanelPapelera : public QWidget
{
    Q_OBJECT

public:
    explicit PanelPapelera(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ
    ~PanelPapelera() override;

    // Vuelve a leer las tareas de la papelera (sin ninguna seleccionada).
    void cargar();

    // Centra la ventana dentro del tablero (y la achica si no cabe).
    void acomodar(const QSize& tablero);

signals:
    void cerrarPedido();

    // Se recupero o elimino alguna tarea: el tablero se debe refrescar.
    void tareasCambiadas();

private:
    Ui::PanelPapelera *ui;
    GestorTareas& gestor;   // INTERFAZ
    QList<ElementoPapelera*> elementos;

    // IDs de las tareas marcadas.
    std::vector<int> seleccionadas() const;

    // "N tareas seleccionadas" y activa/desactiva los botones.
    void actualizarSeleccion();

    void recuperarSeleccionadas();
    void eliminarSeleccionadas();

    // Muestra un aviso cuando la base de datos no pudo hacer el cambio.
    void avisarError(const QString& texto);
};
