#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;

QT_BEGIN_NAMESPACE
namespace Ui {
class PantallaSesion;
}
QT_END_NAMESPACE

// Pantalla "Iniciar sesion": es lo primero que se ve al abrir el programa.
// Sin sesion iniciada no se puede entrar al tablero (igual que en consola).
// El acomodo y los colores estan en pantallasesion.ui (se edita en Design).
//
// Esta pantalla solo revisa que los campos esten bien escritos.
// Quien la usa (main.cpp) decide si el correo y la contrasena son correctos
// (con UsuarioDAO::iniciarSesion cuando haya base de datos).
class PantallaSesion : public QWidget
{
    Q_OBJECT

public:
    explicit PantallaSesion(QWidget *parent = nullptr);
    ~PantallaSesion() override;

    // Marca los dos campos en rojo y muestra el mensaje
    // (por ejemplo: "Correo o contraseña incorrectos").
    void mostrarErrorSesion(const QString& texto);

    // Deja los campos vacios (al cerrar sesion).
    void limpiar();

signals:
    // Los campos estan bien escritos: falta revisar la cuenta.
    void inicioPedido(const QString& correo, const QString& contrasena);

    // Se hizo clic en "Regístrate" (main.cpp abre PantallaRegistro).
    void registroPedido();

private:
    Ui::PantallaSesion *ui;

    // Marca el recuadro del campo que tiene el cursor.
    bool eventFilter(QObject *objeto, QEvent *evento) override;

    void intentarIniciar();
    void alternarContrasena();

    // Pone o quita el borde rojo y el mensaje de un campo
    // (el borde lo lleva el recuadro donde esta el campo).
    void marcarError(QLineEdit *campo, QLabel *mensaje, const QString& texto);
    void limpiarError(QLineEdit *campo, QLabel *mensaje);
};
