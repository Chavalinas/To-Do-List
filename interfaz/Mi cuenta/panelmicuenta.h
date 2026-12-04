#pragma once

#include <QWidget>

class Usuario;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelMiCuenta;
}
QT_END_NAMESPACE

//PANEL MI CUENTA
// entra por la izquierda al presionar el icono de usuario del tablero.
// El .ui solo dice donde va cada cosa; los colores, textos y tamaños
// estan en panelmicuenta.cpp (comentarios DISEÑO)
class PanelMiCuenta : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    static const int ANCHO = 450;   // ancho fijo del panel

    explicit PanelMiCuenta(QWidget *parent = nullptr);   // constructor
    ~PanelMiCuenta() override;   // destructor

    void mostrar(const Usuario& usuario);   // INTERFAZ: nombre y correo

signals:
    void cerrarPedido();   // clic en la X o Esc
    void cerrarSesionPedido();   // clic en "Cerrar sesion"

private:
    Ui::PanelMiCuenta *ui;   // acceso a lo que esta en el .ui

    void aplicarDiseno();   // 1. DISEÑO
    void conectarBotones();   // 3. CONEXIONES
};
