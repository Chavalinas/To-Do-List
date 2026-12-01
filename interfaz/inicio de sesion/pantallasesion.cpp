#include "pantallasesion.h"
#include "ui_pantallasesion.h"

#include "Validaciones y Mensajes/Validaciones.h"   // INTERFAZ

#include <QColor>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QPalette>
#include <QStyle>
#include <QToolButton>

PantallaSesion::PantallaSesion(QWidget *parent)
    : QWidget(parent), ui(new Ui::PantallaSesion)
{
    ui->setupUi(this);

    // Los iconos (usuario, sobre y ojo) ya estan puestos en pantallasesion.ui.
    // Aqui solo se vuelven a dibujar al tamaño exacto para que se vean nitidos
    // en pantallas de alta resolucion.
    ui->iconoUsuario->setPixmap(
        QIcon(":/iconos/usuario.svg").pixmap(ui->iconoUsuario->size(),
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
    ui->tarjetaSesion->setGraphicsEffect(sombra);

    // Color del texto de ejemplo (nombre@correo.com).
    for (QLineEdit *campo : { ui->campoCorreo, ui->campoContrasena })
    {
        QPalette paleta = campo->palette();
        paleta.setColor(QPalette::PlaceholderText, QColor("#A38B7E"));
        campo->setPalette(paleta);

        // Para saber cuando el campo gana o pierde el cursor.
        campo->installEventFilter(this);
    }

    // Para que el borde cambie al pasar el raton por el recuadro.
    ui->cajaCorreo->setAttribute(Qt::WA_Hover);
    ui->cajaContrasena->setAttribute(Qt::WA_Hover);

    // Clic en el ojo: ver u ocultar la contrasena.
    connect(ui->botonOjo, &QToolButton::clicked,
            this, &PantallaSesion::alternarContrasena);

    // Los mensajes de error empiezan vacios.
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    // Al volver a escribir se quita el aviso de ese campo.
    connect(ui->campoCorreo, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoCorreo, ui->errorCorreo);
    });

    connect(ui->campoContrasena, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoContrasena, ui->errorContrasena);
    });

    // Enter en el correo pasa a la contrasena; Enter en la contrasena entra.
    connect(ui->campoCorreo, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoContrasena->setFocus();
    });

    connect(ui->campoContrasena, &QLineEdit::returnPressed,
            this, &PantallaSesion::intentarIniciar);

    connect(ui->botonIniciar, &QPushButton::clicked,
            this, &PantallaSesion::intentarIniciar);

    connect(ui->botonRegistrate, &QPushButton::clicked,
            this, &PantallaSesion::registroPedido);

    ui->campoCorreo->setFocus();
}

PantallaSesion::~PantallaSesion()
{
    delete ui;
}

// =================== VALIDAR ===================

void PantallaSesion::intentarIniciar()
{
    const QString correo = ui->campoCorreo->text().trimmed();
    // La contrasena no se recorta: los espacios cuentan.
    const QString contrasena = ui->campoContrasena->text();

    bool valido = true;

    // Se revisan los dos campos para señalar todo lo que falta de una vez.
    if (correo.isEmpty())
    {
        marcarError(ui->campoCorreo, ui->errorCorreo, "Escribe tu correo.");
        valido = false;
    }
    else if (!validarCorreo(correo.toStdString()))   // INTERFAZ
    {
        marcarError(ui->campoCorreo, ui->errorCorreo,
                    "Escribe un correo válido (ejemplo: nombre@correo.com).");
        valido = false;
    }
    else
    {
        limpiarError(ui->campoCorreo, ui->errorCorreo);
    }

    if (contrasena.isEmpty())
    {
        marcarError(ui->campoContrasena, ui->errorContrasena,
                    "Escribe tu contraseña.");
        valido = false;
    }
    else
    {
        limpiarError(ui->campoContrasena, ui->errorContrasena);
    }

    if (!valido)
    {
        // El cursor va al primer campo con error.
        if (ui->cajaCorreo->property("error").toBool())
        {
            ui->campoCorreo->setFocus();
        }
        else
        {
            ui->campoContrasena->setFocus();
        }

        return;
    }

    emit inicioPedido(correo, contrasena);
}

void PantallaSesion::mostrarErrorSesion(const QString& texto)
{
    marcarError(ui->campoCorreo, ui->errorCorreo, QString());
    marcarError(ui->campoContrasena, ui->errorContrasena, texto);

    ui->campoContrasena->clear();
    ui->campoContrasena->setFocus();
}

void PantallaSesion::limpiar()
{
    ui->campoCorreo->clear();
    ui->campoContrasena->clear();
    ui->campoContrasena->setEchoMode(QLineEdit::Password);
    ui->botonOjo->setIcon(QIcon(":/iconos/ojo.svg"));
    ui->botonOjo->setToolTip("Mostrar contraseña");

    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    ui->campoCorreo->setFocus();
}

// =================== AYUDAS ===================

bool PantallaSesion::eventFilter(QObject *objeto, QEvent *evento)
{
    if ((evento->type() == QEvent::FocusIn || evento->type() == QEvent::FocusOut)
        && (objeto == ui->campoCorreo || objeto == ui->campoContrasena))
    {
        QWidget *caja = static_cast<QWidget *>(objeto)->parentWidget();
        caja->setProperty("enfoque", evento->type() == QEvent::FocusIn);

        // Para que la hoja de estilo vuelva a leer la propiedad "enfoque".
        caja->style()->unpolish(caja);
        caja->style()->polish(caja);
    }

    return QWidget::eventFilter(objeto, evento);
}

void PantallaSesion::alternarContrasena()
{
    const bool oculta = ui->campoContrasena->echoMode() == QLineEdit::Password;

    ui->campoContrasena->setEchoMode(oculta ? QLineEdit::Normal
                                            : QLineEdit::Password);

    ui->botonOjo->setIcon(QIcon(oculta ? ":/iconos/ojo_tachado.svg"
                                       : ":/iconos/ojo.svg"));
    ui->botonOjo->setToolTip(oculta ? "Ocultar contraseña" : "Mostrar contraseña");
}

void PantallaSesion::marcarError(QLineEdit *campo, QLabel *mensaje,
                                 const QString& texto)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", true);
    mensaje->setText(texto);

    // Para que la hoja de estilo vuelva a leer la propiedad "error".
    caja->style()->unpolish(caja);
    caja->style()->polish(caja);
}

void PantallaSesion::limpiarError(QLineEdit *campo, QLabel *mensaje)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", false);
    mensaje->clear();

    caja->style()->unpolish(caja);
    caja->style()->polish(caja);
}
