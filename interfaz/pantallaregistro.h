#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;

QT_BEGIN_NAMESPACE
namespace Ui {
class PantallaRegistro;
}
QT_END_NAMESPACE

// Pantalla "Regístrate": se abre desde "Regístrate" en la pantalla de
// inicio de sesion. Pide nombre, correo y contrasena.
// El acomodo y los colores estan en pantallaregistro.ui (se edita en Design).
//
// Esta pantalla solo revisa que los campos esten bien escritos
// (con las mismas reglas que la consola). Quien la usa (main.cpp) crea
// la cuenta (con UsuarioDAO::registrar cuando haya base de datos).
class PantallaRegistro : public QWidget
{
    Q_OBJECT

public:
    explicit PantallaRegistro(QWidget *parent = nullptr);
    ~PantallaRegistro() override;

    // Marca el correo en rojo con el mensaje
    // (por ejemplo: "Ese correo ya está registrado.").
    void mostrarErrorCorreo(const QString& texto);

    // Deja los campos vacios.
    void limpiar();

signals:
    // Los campos estan bien escritos: falta crear la cuenta.
    void registroPedido(const QString& nombre, const QString& correo,
                        const QString& contrasena);

    // Se hizo clic en "Inicia sesión".
    void inicioSesionPedido();

private:
    Ui::PantallaRegistro *ui;

    // Marca el recuadro del campo que tiene el cursor.
    bool eventFilter(QObject *objeto, QEvent *evento) override;

    void intentarRegistrar();
    void alternarContrasena();

    // Pone o quita el borde rojo y el mensaje de un campo
    // (el borde lo lleva el recuadro donde esta el campo).
    void marcarError(QLineEdit *campo, QLabel *mensaje, const QString& texto);
    void limpiarError(QLineEdit *campo, QLabel *mensaje);
};
