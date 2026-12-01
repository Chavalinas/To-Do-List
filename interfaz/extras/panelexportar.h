#pragma once

#include <QWidget>
#include <QString>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class QFrame;
class QRadioButton;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelExportar;
}
QT_END_NAMESPACE

// Ventana "Exportar tareas": aparece en medio del tablero.
// Se elige una de cuatro opciones (todas, prioritarias, con fecha limite,
// prioritarias con fecha limite) y se guarda un archivo .json.
// El acomodo y los colores estan en panelexportar.ui (se edita en Design).
// El archivo lo escribe la clase Exportador (la misma que usa la consola).
// Exportar no modifica las tareas.
class PanelExportar : public QWidget
{
    Q_OBJECT

public:
    explicit PanelExportar(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ
    ~PanelExportar() override;

    // Nombre de quien inicio sesion (va dentro del archivo).
    void ponerUsuario(const QString& nombre);

    // Deja elegida "Todas las tareas" y sin mensajes.
    void reiniciar();

    // Centra la ventana dentro del tablero.
    void acomodar(const QSize& tablero);

signals:
    void cerrarPedido();

protected:
    // Clic en cualquier parte de una opcion la elige.
    bool eventFilter(QObject *objeto, QEvent *evento) override;

private:
    Ui::PanelExportar *ui;
    GestorTareas& gestor;   // INTERFAZ
    QString nombreUsuario;

    // Las cuatro opciones, en el mismo orden que FILTROS en el .cpp.
    QFrame *opciones[4];
    QRadioButton *radios[4];

    int opcionElegida() const;

    // Pinta el borde de la opcion elegida y oculta el aviso.
    void actualizarOpciones();

    void exportar();

    // Aviso con un solo boton "Aceptar".
    void avisar(const QString& titulo, const QString& texto,
                const QString& detalle = QString());
};
