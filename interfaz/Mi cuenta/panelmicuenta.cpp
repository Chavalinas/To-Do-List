#include "panelmicuenta.h"
#include "ui_panelmicuenta.h"

#include "Usuarios/Usuario.h"   // INTERFAZ

#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QShortcut>


// MI CUENTA (panel) ---------------
// se abre con el icono de usuario del tablero


// DISEÑO: FONDO Y LETRA DEL PANEL
static const char *ESTILO_FONDO = R"css(
/* Letra y color de todo el panel */
QWidget {
    /* colores */
    color: #33140D;
    /* texto */
    font-family: "Outfit";
}

/* Fondo del panel */
QWidget#PanelMiCuenta {
    /* colores */
    background: #FBF3EC;
    /* tamaño y forma: linea a la derecha */
    border-right: 1px solid #E6D3C5;
}

/* Los textos no tienen fondo */
QLabel {
    /* colores */
    background: transparent;
}
)css";

// DISEÑO: TITULO "MI CUENTA" Y BOTON X
static const char *ESTILO_TITULO = R"css(
/* "Mi cuenta" */
#tituloPanel {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 48px;
    font-weight: 700;
}

/* Boton X */
#botonCerrar {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
    border-radius: 22px;
}

#botonCerrar:hover {
    /* colores: circulo caramelo muy claro */
    background: rgba(201, 139, 92, 0.14);
}
)css";

// DISEÑO: DATOS DE LA CUENTA (nombre y correo)
static const char *ESTILO_DATOS = R"css(
/* "Nombre" y "Correo electronico" */
#etiquetaNombre, #etiquetaCorreo {
    /* colores */
    color: #7A5F52;
    /* texto */
    font-size: 26px;
}

/* El nombre */
#valorNombre {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 36px;
    font-weight: 600;
}

/* El correo */
#valorCorreo {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 30px;
    font-weight: 600;
}

/* Linea entre el nombre y el correo */
#linea {
    /* colores */
    background: #E2CDBE;
    /* tamaño y forma */
    border: none;
}
)css";

// DISEÑO: BOTON "CERRAR SESION"
static const char *ESTILO_CERRAR_SESION = R"css(
#botonCerrarSesion {
    /* colores */
    color: #3B1E16;
    background: transparent;
    /* texto */
    font-size: 29px;
    font-weight: 500;
    /* tamaño y forma: contorno cafe */
    border: 2px solid #5A2E20;
    border-radius: 14px;
}

#botonCerrarSesion:hover {
    /* colores */
    background: rgba(201, 139, 92, 0.12);
}

#botonCerrarSesion:pressed {
    /* colores */
    background: rgba(201, 139, 92, 0.22);
}
)css";

// DISEÑO: sombra en el borde derecho del panel
static const QColor COLOR_SOMBRA(60, 30, 20, 70);
static const int DIFUMINADO_SOMBRA = 40;
static const int CORRIMIENTO_SOMBRA = 6;   // hacia la derecha

//Diseño del panel
void PanelMiCuenta::aplicarDiseno()
{
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo
    setFixedWidth(ANCHO);   // ancho fijo

    // colores, textos y tamaños
    setStyleSheet(QString(ESTILO_FONDO) + ESTILO_TITULO + ESTILO_DATOS + ESTILO_CERRAR_SESION);

    // sombra en el borde derecho (no se puede poner con la hoja de estilo)
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(COLOR_SOMBRA);
    sombra->setBlurRadius(DIFUMINADO_SOMBRA);
    sombra->setOffset(CORRIMIENTO_SOMBRA, 0);
    setGraphicsEffect(sombra);

    // icono de usuario al tamaño exacto para que se vea nitido
    ui->iconoUsuario->setPixmap(
        QIcon(":/iconos/usuario.svg").pixmap(ui->iconoUsuario->size(),
                                             devicePixelRatio())
    );
}


// 3. CONEXIONES (botones)

// constructor
PanelMiCuenta::PanelMiCuenta(QWidget *parent)
    : QWidget(parent), ui(new Ui::PanelMiCuenta)
{
    ui->setupUi(this);   // crea lo que esta acomodado en panelmicuenta.ui

    aplicarDiseno();   // 1. DISEÑO

    conectarBotones();   // 3. CONEXIONES
}

// destructor
PanelMiCuenta::~PanelMiCuenta()
{
    delete ui;
}

void PanelMiCuenta::conectarBotones()
{
    //BOTON X
    connect(ui->botonCerrar, &QPushButton::clicked,
            this, &PanelMiCuenta::cerrarPedido);

    //BOTON "CERRAR SESION"
    // avisa al tablero, y el tablero a main.cpp, que regresa a "Iniciar sesion"
    connect(ui->botonCerrarSesion, &QPushButton::clicked,
            this, &PanelMiCuenta::cerrarSesionPedido);

    //TECLA ESC
    // Esc cierra el panel
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelMiCuenta::cerrarPedido);
}


// 4. FUNCIONES

// pone el nombre y el correo (si no caben se recortan con "...")
void PanelMiCuenta::mostrar(const Usuario& usuario)   // INTERFAZ
{
    ui->valorNombre->cambiarTexto(QString::fromStdString(usuario.obtenerNombre()));   // INTERFAZ
    ui->valorCorreo->cambiarTexto(QString::fromStdString(usuario.obtenerCorreo()));   // INTERFAZ
}
