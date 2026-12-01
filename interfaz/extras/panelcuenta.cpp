#include "panelcuenta.h"
#include "ui_panelcuenta.h"

#include "Usuarios/Usuario.h"   // INTERFAZ

#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QShortcut>

PanelCuenta::PanelCuenta(QWidget *parent)
    : QWidget(parent), ui(new Ui::PanelCuenta)
{
    ui->setupUi(this);

    // Necesario para que el fondo del estilo se pinte en un QWidget.
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(ANCHO);

    // Sombra en el borde derecho del panel.
    // (Las sombras no se pueden poner desde Design, por eso van aqui.)
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(QColor(60, 30, 20, 70));
    sombra->setBlurRadius(40);
    sombra->setOffset(6, 0);
    setGraphicsEffect(sombra);

    // El icono de usuario ya esta en panelcuenta.ui; aqui solo se vuelve
    // a dibujar al tamaño exacto para que se vea nitido.
    ui->iconoUsuario->setPixmap(
        QIcon(":/iconos/usuario.svg").pixmap(ui->iconoUsuario->size(),
                                             devicePixelRatio())
    );

    connect(ui->botonCerrar, &QPushButton::clicked,
            this, &PanelCuenta::cerrarPedido);

    connect(ui->botonCerrarSesion, &QPushButton::clicked,
            this, &PanelCuenta::cerrarSesionPedido);

    // Esc cierra el panel.
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelCuenta::cerrarPedido);
}

PanelCuenta::~PanelCuenta()
{
    delete ui;
}

void PanelCuenta::mostrar(const Usuario& usuario)   // INTERFAZ
{
    // Si no caben, se recortan con "..." (el texto completo sale al
    // pasar el cursor).
    ui->valorNombre->cambiarTexto(QString::fromStdString(usuario.obtenerNombre()));   // INTERFAZ
    ui->valorCorreo->cambiarTexto(QString::fromStdString(usuario.obtenerCorreo()));   // INTERFAZ
}
