#pragma once

#include <QWidget>

class Usuario;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelCuenta;
}
QT_END_NAMESPACE

// Panel lateral "Mi cuenta": sale desde la izquierda al presionar
// el icono de perfil del tablero.
// Muestra el nombre y el correo de quien inicio sesion y el boton
// "Cerrar sesión".
// El acomodo y los colores estan en panelcuenta.ui (se edita en Design).
// Los datos salen de la clase Usuario (la misma que usa la consola).
class PanelCuenta : public QWidget
{
    Q_OBJECT

public:
    // Ancho fijo del panel.
    static const int ANCHO = 450;

    explicit PanelCuenta(QWidget *parent = nullptr);
    ~PanelCuenta() override;

    // Pone el nombre y el correo de la cuenta.
    void mostrar(const Usuario& usuario);   // INTERFAZ

signals:
    void cerrarPedido();
    void cerrarSesionPedido();

private:
    Ui::PanelCuenta *ui;
};
