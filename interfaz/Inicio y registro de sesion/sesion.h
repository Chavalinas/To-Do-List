#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;

QT_BEGIN_NAMESPACE
namespace Ui {
class PantallaIniciarSesion;
class PantallaRegistrarse;
}
QT_END_NAMESPACE

// INICIO Y REGISTRO DE SESION ---------------
// Dos pantallas con el mismo diseño (tarjeta crema en el centro).


//PANTALLA "INICIAR SESION"
class PantallaIniciarSesion : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    explicit PantallaIniciarSesion(QWidget *parent = nullptr);   // constructor
    ~PantallaIniciarSesion() override;   // destructor

    void mostrarErrorSesion(const QString& texto);   // "Correo o contraseña incorrectos"

    void limpiar();   // deja los campos vacios (al cerrar sesion)

// avisos que recibe main.cpp
signals:
    void inicioPedido(const QString& correo, const QString& contrasena);   // campos bien escritos: falta revisar la cuenta

    void registroPedido();   // clic en "Registrate"

protected:
    bool eventFilter(QObject *objeto, QEvent *evento) override;   // borde del campo que tiene el cursor

private:
    Ui::PantallaIniciarSesion *ui;   // acceso a lo que esta en el .ui

    void conectarBotones();   // 3. CONEXIONES

    void intentarIniciar();   // boton "Iniciar sesion": revisa los campos
};


//PANTALLA "REGISTRATE"
class PantallaRegistrarse : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    explicit PantallaRegistrarse(QWidget *parent = nullptr);   // constructor
    ~PantallaRegistrarse() override;   // destructor

    void mostrarErrorCorreo(const QString& texto);   // "Correo ya existente"

    void limpiar();   // deja los campos vacios

// avisos que recibe main.cpp
signals:
    void registroPedido(const QString& nombre, const QString& correo,   // campos bien escritos: main.cpp guarda la cuenta
                        const QString& contrasena);

    void inicioSesionPedido();   // clic en "Inicia sesion"

protected:
    bool eventFilter(QObject *objeto, QEvent *evento) override;   // borde del campo que tiene el cursor

private:
    Ui::PantallaRegistrarse *ui;   // acceso a lo que esta en el .ui

    void conectarBotones();   // 3. CONEXIONES

    void intentarRegistrar();   // boton "Crear cuenta": revisa los campos
};
