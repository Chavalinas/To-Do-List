#include "pantallaregistro.h"
#include "ui_pantallaregistro.h"

#include "Validaciones y Mensajes/Validaciones.h"   // INTERFAZ

#include <QColor>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QPalette>
#include <QStyle>
#include <QToolButton>

PantallaRegistro::PantallaRegistro(QWidget *parent)
    : QWidget(parent), ui(new Ui::PantallaRegistro)
{
    ui->setupUi(this);

    // Los iconos ya estan puestos en pantallaregistro.ui.
    // Aqui solo se vuelven a dibujar al tamaño exacto para que se vean
    // nitidos en pantallas de alta resolucion.
    ui->iconoUsuario->setPixmap(
        QIcon(":/iconos/usuario.svg").pixmap(ui->iconoUsuario->size(),
                                             devicePixelRatio())
    );
    ui->iconoNombre->setPixmap(
        QIcon(":/iconos/usuario.svg").pixmap(ui->iconoNombre->size(),
                                             devicePixelRatio())
    );
    ui->iconoCorreo->setPixmap(
        QIcon(":/iconos/correo.svg").pixmap(ui->iconoCorreo->size(),
                                            devicePixelRatio())
    );

    // Sombra suave alrededor de la tarjeta.
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(QColor(150, 100, 70, 45));
    sombra->setBlurRadius(60);
    sombra->setOffset(0, 12);
    ui->tarjetaRegistro->setGraphicsEffect(sombra);

    for (QLineEdit *campo : { ui->campoNombre, ui->campoCorreo, ui->campoContrasena })
    {
        // Color del texto de ejemplo.
        QPalette paleta = campo->palette();
        paleta.setColor(QPalette::PlaceholderText, QColor("#A38B7E"));
        campo->setPalette(paleta);

        // Para saber cuando el campo gana o pierde el cursor.
        campo->installEventFilter(this);
    }

    // Para que el borde cambie al pasar el raton por el recuadro.
    ui->cajaNombre->setAttribute(Qt::WA_Hover);
    ui->cajaCorreo->setAttribute(Qt::WA_Hover);
    ui->cajaContrasena->setAttribute(Qt::WA_Hover);

    // Clic en el ojo: ver u ocultar la contrasena.
    connect(ui->botonOjo, &QToolButton::clicked,
            this, &PantallaRegistro::alternarContrasena);

    // Los mensajes de error empiezan vacios.
    limpiarError(ui->campoNombre, ui->errorNombre);
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    // Al volver a escribir se quita el aviso de ese campo.
    connect(ui->campoNombre, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoNombre, ui->errorNombre);
    });

    connect(ui->campoCorreo, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoCorreo, ui->errorCorreo);
    });

    connect(ui->campoContrasena, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoContrasena, ui->errorContrasena);
    });

    // Enter pasa al siguiente campo; Enter en la contrasena crea la cuenta.
    connect(ui->campoNombre, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoCorreo->setFocus();
    });

    connect(ui->campoCorreo, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoContrasena->setFocus();
    });

    connect(ui->campoContrasena, &QLineEdit::returnPressed,
            this, &PantallaRegistro::intentarRegistrar);

    connect(ui->botonCrear, &QPushButton::clicked,
            this, &PantallaRegistro::intentarRegistrar);

    connect(ui->botonIniciaSesion, &QPushButton::clicked,
            this, &PantallaRegistro::inicioSesionPedido);

    ui->campoNombre->setFocus();
}

PantallaRegistro::~PantallaRegistro()
{
    delete ui;
}

// =================== VALIDAR ===================
// Mismas reglas y mensajes que el registro de la consola (menusesion.cpp).

void PantallaRegistro::intentarRegistrar()
{
    const QString nombre = ui->campoNombre->text().trimmed();
    const QString correo = ui->campoCorreo->text().trimmed();
    // La contrasena no se recorta: los espacios cuentan.
    const QString contrasena = ui->campoContrasena->text();

    // Se revisan los tres campos para señalar todo lo que falta de una vez.
    QLineEdit *primerError = nullptr;

    if (!validarNombreUsuario(nombre.toStdString()))   // INTERFAZ
    {
        marcarError(ui->campoNombre, ui->errorNombre, "Escribe tu nombre.");
        primerError = ui->campoNombre;
    }
    else
    {
        limpiarError(ui->campoNombre, ui->errorNombre);
    }

    if (correo.isEmpty())
    {
        marcarError(ui->campoCorreo, ui->errorCorreo, "Escribe tu correo.");
        if (!primerError) primerError = ui->campoCorreo;
    }
    else if (!validarCorreo(correo.toStdString()))   // INTERFAZ
    {
        marcarError(ui->campoCorreo, ui->errorCorreo,
                    "Escribe un correo válido (ejemplo: nombre@correo.com).");
        if (!primerError) primerError = ui->campoCorreo;
    }
    else
    {
        limpiarError(ui->campoCorreo, ui->errorCorreo);
    }

    if (contrasena.isEmpty())
    {
        marcarError(ui->campoContrasena, ui->errorContrasena,
                    "Escribe una contraseña.");
        if (!primerError) primerError = ui->campoContrasena;
    }
    else if (!validarContrasena(contrasena.toStdString()))   // INTERFAZ
    {
        marcarError(ui->campoContrasena, ui->errorContrasena,
                    "La contraseña debe tener al menos 8 caracteres.");
        if (!primerError) primerError = ui->campoContrasena;
    }
    else
    {
        limpiarError(ui->campoContrasena, ui->errorContrasena);
    }

    if (primerError)
    {
        // El cursor va al primer campo con error.
        primerError->setFocus();
        return;
    }

    emit registroPedido(nombre, correo, contrasena);
}

void PantallaRegistro::mostrarErrorCorreo(const QString& texto)
{
    marcarError(ui->campoCorreo, ui->errorCorreo, texto);
    ui->campoCorreo->setFocus();
    ui->campoCorreo->selectAll();
}

void PantallaRegistro::limpiar()
{
    ui->campoNombre->clear();
    ui->campoCorreo->clear();
    ui->campoContrasena->clear();
    ui->campoContrasena->setEchoMode(QLineEdit::Password);
    ui->botonOjo->setIcon(QIcon(":/iconos/ojo.svg"));
    ui->botonOjo->setToolTip("Mostrar contraseña");

    limpiarError(ui->campoNombre, ui->errorNombre);
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    ui->campoNombre->setFocus();
}

// =================== AYUDAS ===================

bool PantallaRegistro::eventFilter(QObject *objeto, QEvent *evento)
{
    if ((evento->type() == QEvent::FocusIn || evento->type() == QEvent::FocusOut)
        && (objeto == ui->campoNombre || objeto == ui->campoCorreo
            || objeto == ui->campoContrasena))
    {
        QWidget *caja = static_cast<QWidget *>(objeto)->parentWidget();
        caja->setProperty("enfoque", evento->type() == QEvent::FocusIn);

        // Para que la hoja de estilo vuelva a leer la propiedad "enfoque".
        caja->style()->unpolish(caja);
        caja->style()->polish(caja);
    }

    return QWidget::eventFilter(objeto, evento);
}

void PantallaRegistro::alternarContrasena()
{
    const bool oculta = ui->campoContrasena->echoMode() == QLineEdit::Password;

    ui->campoContrasena->setEchoMode(oculta ? QLineEdit::Normal
                                            : QLineEdit::Password);

    ui->botonOjo->setIcon(QIcon(oculta ? ":/iconos/ojo_tachado.svg"
                                       : ":/iconos/ojo.svg"));
    ui->botonOjo->setToolTip(oculta ? "Ocultar contraseña" : "Mostrar contraseña");
}

void PantallaRegistro::marcarError(QLineEdit *campo, QLabel *mensaje,
                                   const QString& texto)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", true);
    mensaje->setText(texto);

    // Para que la hoja de estilo vuelva a leer la propiedad "error".
    caja->style()->unpolish(caja);
    caja->style()->polish(caja);
}

void PantallaRegistro::limpiarError(QLineEdit *campo, QLabel *mensaje)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", false);
    mensaje->clear();

    caja->style()->unpolish(caja);
    caja->style()->polish(caja);
}
