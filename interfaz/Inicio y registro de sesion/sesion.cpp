#include "sesion.h"
#include "ui_pantallainiciarsesion.h"
#include "ui_pantallaregistrarse.h"
#include "herramientas.h"

#include "Validaciones y Mensajes/Validaciones.h"   // INTERFAZ

#include <QColor>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QPalette>
#include <QToolButton>

#include <initializer_list>


// INICIO Y REGISTRO DE SESION (pantallas) ---------------
// las dos pantallas se ven igual: su diseño se escribe una sola vez


// DISEÑO: FONDO Y LETRA DE LA PANTALLA
static const char *ESTILO_FONDO = R"css(
/* Letra y color de toda la pantalla */
QWidget {
    /* colores */
    color: #33140D;
    /* texto */
    font-family: "Outfit";
}

/* Fondo de toda la ventana: degradado crema */
QWidget#PantallaIniciarSesion, QWidget#PantallaRegistrarse {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #FBF3EB, stop:1 #F6E9DE);
}
)css";

// DISEÑO: TARJETA DEL CENTRO, TITULO Y ETIQUETAS
static const char *ESTILO_TARJETA = R"css(
/* Tarjeta del centro */
#tarjetaSesion, #tarjetaRegistro {
    /* colores */
    background: #FFF8F2;
    /* tamaño y forma */
    border: 2px solid #E6D3C5;
    border-radius: 36px;
}

/* Los textos de la tarjeta no tienen fondo ni borde */
#tarjetaSesion QLabel, #tarjetaRegistro QLabel {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
}

/* "Iniciar sesion" / "Registrate" */
#tituloSesion, #tituloRegistro {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 60px;
    font-weight: 700;
}

/* "Nombre", "Correo electronico" y "Contraseña" */
#etiquetaNombre, #etiquetaCorreo, #etiquetaContrasena {
    /* colores */
    color: #33140D;
    /* texto */
    font-size: 27px;
    font-weight: 600;
}
)css";

// DISEÑO: CAMPOS DE TEXTO
// Cada campo es un recuadro (cajaNombre / cajaCorreo / cajaContrasena)
// con el icono y el texto adentro. El recuadro lleva el borde.
static const char *ESTILO_CAMPOS = R"css(
/* El recuadro */
#cajaNombre, #cajaCorreo, #cajaContrasena {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma */
    border: 2px solid #E2CDBE;
    border-radius: 14px;
}

/* Al pasar el cursor */
#cajaNombre:hover, #cajaCorreo:hover, #cajaContrasena:hover {
    /* colores */
    border-color: #D7A37C;
}

/* El campo de adentro tiene el cursor de escritura */
#cajaNombre[enfoque="true"], #cajaCorreo[enfoque="true"], #cajaContrasena[enfoque="true"] {
    /* colores */
    background: #FFFDFB;
    /* tamaño y forma: borde caramelo mas grueso */
    border: 3px solid #C98B5C;
}

/* Campo con un dato incorrecto */
#cajaNombre[error="true"], #cajaCorreo[error="true"], #cajaContrasena[error="true"] {
    /* tamaño y forma: borde rojo */
    border: 2px solid #C8414F;
}

#cajaNombre[error="true"][enfoque="true"],
#cajaCorreo[error="true"][enfoque="true"],
#cajaContrasena[error="true"][enfoque="true"] {
    /* tamaño y forma: borde rojo mas grueso */
    border: 3px solid #C8414F;
}

/* Iconos de adentro (usuario y sobre) */
#cajaNombre QLabel, #cajaCorreo QLabel {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
}

/* Donde se escribe */
QLineEdit {
    /* colores */
    color: #33140D;
    background: transparent;
    selection-background-color: #EBC9AC;
    selection-color: #2A0E08;
    /* texto: la contraseña se ve con puntos */
    font-size: 26px;
    lineedit-password-character: 9679;
    /* tamaño y forma */
    border: none;
    padding: 0;
}

/* Ojo para ver u ocultar la contraseña */
#botonOjo {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
    border-radius: 10px;
}

#botonOjo:hover {
    /* colores */
    background: rgba(201, 139, 92, 0.14);
}

/* Mensajes de error debajo de los campos */
#errorNombre, #errorCorreo, #errorContrasena {
    /* colores */
    color: #C8414F;
    /* texto */
    font-size: 21px;
}
)css";

// DISEÑO: BOTON PRINCIPAL ("Iniciar sesion" / "Crear cuenta")
static const char *ESTILO_BOTON = R"css(
#botonIniciar, #botonCrear {
    /* colores */
    color: #FFF8F2;
    background: #B87A4B;
    /* texto */
    font-size: 31px;
    font-weight: 600;
    /* tamaño y forma */
    border: none;
    border-radius: 16px;
}

#botonIniciar:hover, #botonCrear:hover {
    /* colores */
    background: #A96D40;
}

#botonIniciar:pressed, #botonCrear:pressed {
    /* colores */
    background: #955E36;
}
)css";

// DISEÑO: ENLACE DE ABAJO
// ("¿No tienes una cuenta? Regístrate" / "¿Ya tienes una cuenta? Inicia sesión")
static const char *ESTILO_ENLACE = R"css(
/* La pregunta */
#textoCuenta {
    /* colores */
    color: #3B1E16;
    /* texto */
    font-size: 26px;
}

/* El enlace (subrayado) */
#botonRegistrate, #botonIniciaSesion {
    /* colores */
    color: #B87A4B;
    background: transparent;
    /* texto */
    font-size: 26px;
    font-weight: 600;
    text-decoration: underline;
    /* tamaño y forma */
    border: none;
    padding: 0;
}

#botonRegistrate:hover, #botonIniciaSesion:hover {
    /* colores */
    color: #955E36;
}
)css";

// DISEÑO: color del texto de ejemplo (nombre@correo.com)
static const QColor COLOR_TEXTO_EJEMPLO("#A38B7E");

// DISEÑO: sombra suave alrededor de la tarjeta
static const QColor COLOR_SOMBRA(150, 100, 70, 45);   // cafe casi transparente
static const int DIFUMINADO_SOMBRA = 60;   // que tan difuminada
static const int BAJADA_SOMBRA = 12;   // un poco hacia abajo

//Diseño compartido por las dos pantallas

// icono dibujado al tamaño exacto para que se vea nitido
static void ponerIcono(QLabel *etiqueta, const char *archivo)
{
    etiqueta->setPixmap(QIcon(archivo).pixmap(etiqueta->size(), etiqueta->devicePixelRatio()));
}

// hoja de estilo, sombra de la tarjeta y campos
static void aplicarDiseno(QWidget *pantalla, QWidget *tarjeta,
                          std::initializer_list<QLineEdit*> campos,
                          std::initializer_list<QWidget*> cajas)
{
    // colores, textos y tamaños
    pantalla->setStyleSheet(QString(ESTILO_FONDO) + ESTILO_TARJETA + ESTILO_CAMPOS
                            + ESTILO_BOTON + ESTILO_ENLACE);

    // sombra alrededor de la tarjeta (no se puede poner con la hoja de estilo)
    auto *sombra = new QGraphicsDropShadowEffect(pantalla);
    sombra->setColor(COLOR_SOMBRA);
    sombra->setBlurRadius(DIFUMINADO_SOMBRA);
    sombra->setOffset(0, BAJADA_SOMBRA);
    tarjeta->setGraphicsEffect(sombra);

    for (QLineEdit *campo : campos)
    {
        // color del texto de ejemplo
        QPalette paleta = campo->palette();
        paleta.setColor(QPalette::PlaceholderText, COLOR_TEXTO_EJEMPLO);
        campo->setPalette(paleta);

        campo->installEventFilter(pantalla);   // para saber cuando el campo gana o pierde el cursor
    }

    // el borde cambia al pasar el mouse por el recuadro
    for (QWidget *caja : cajas)
    {
        caja->setAttribute(Qt::WA_Hover);
    }
}


// 2. ANIMACIONES

// borde del recuadro cuando el campo tiene el cursor de escritura ([enfoque="true"])
static void marcarEnfoque(QObject *objeto, QEvent *evento, std::initializer_list<QLineEdit*> campos)
{
    if (evento->type() != QEvent::FocusIn && evento->type() != QEvent::FocusOut)
    {
        return;
    }

    for (QLineEdit *campo : campos)
    {
        if (objeto == campo)
        {
            QWidget *caja = campo->parentWidget();
            caja->setProperty("enfoque", evento->type() == QEvent::FocusIn);
            repintar(caja);   // vuelve a aplicar el estilo con la propiedad nueva
        }
    }
}

// borde rojo ([error="true"]) y mensaje debajo
static void marcarError(QLineEdit *campo, QLabel *mensaje, const QString& texto)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", true);
    mensaje->setText(texto);

    repintar(caja);
}

// quita el borde rojo y el mensaje
static void limpiarError(QLineEdit *campo, QLabel *mensaje)
{
    QWidget *caja = campo->parentWidget();
    caja->setProperty("error", false);
    mensaje->clear();

    repintar(caja);
}

// ojo: ver u ocultar la contraseña (y cambia el icono)
static void alternarContrasena(QLineEdit *campo, QToolButton *ojo)
{
    const bool oculta = campo->echoMode() == QLineEdit::Password;

    campo->setEchoMode(oculta ? QLineEdit::Normal : QLineEdit::Password);

    ojo->setIcon(QIcon(oculta ? ":/iconos/ojo_tachado.svg" : ":/iconos/ojo.svg"));
    ojo->setToolTip(oculta ? "Ocultar contraseña" : "Mostrar contraseña");
}

// la contraseña vuelve a ocultarse
static void ocultarContrasena(QLineEdit *campo, QToolButton *ojo)
{
    campo->setEchoMode(QLineEdit::Password);
    ojo->setIcon(QIcon(":/iconos/ojo.svg"));
    ojo->setToolTip("Mostrar contraseña");
}


// 3. CONEXIONES

// PANTALLA "INICIAR SESION"

// constructor
PantallaIniciarSesion::PantallaIniciarSesion(QWidget *parent)
    : QWidget(parent), ui(new Ui::PantallaIniciarSesion)
{
    ui->setupUi(this);   // crea lo que esta acomodado en pantallainiciarsesion.ui

    // 1. DISEÑO
    aplicarDiseno(this, ui->tarjetaSesion,
                  { ui->campoCorreo, ui->campoContrasena },
                  { ui->cajaCorreo, ui->cajaContrasena });
    ponerIcono(ui->iconoUsuario, ":/iconos/usuario.svg");
    ponerIcono(ui->iconoCorreo, ":/iconos/correo.svg");

    conectarBotones();   // 3. CONEXIONES

    ui->campoCorreo->setFocus();
}

// destructor
PantallaIniciarSesion::~PantallaIniciarSesion()
{
    delete ui;
}

void PantallaIniciarSesion::conectarBotones()
{
    //BOTON DEL OJO
    connect(ui->botonOjo, &QToolButton::clicked, this, [this]()
    {
        alternarContrasena(ui->campoContrasena, ui->botonOjo);
    });

    //MENSAJES DE ERROR DE LOS CAMPOS
    // los mensajes de error empiezan vacios
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    // al volver a escribir se quita el aviso de ese campo
    connect(ui->campoCorreo, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoCorreo, ui->errorCorreo);
    });

    connect(ui->campoContrasena, &QLineEdit::textEdited, this, [this]()
    {
        limpiarError(ui->campoContrasena, ui->errorContrasena);
    });

    //TECLA ENTER
    // en el correo pasa a la contraseña
    connect(ui->campoCorreo, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoContrasena->setFocus();
    });

    // en la contraseña = iniciar sesion
    connect(ui->campoContrasena, &QLineEdit::returnPressed,
            this, &PantallaIniciarSesion::intentarIniciar);

    //BOTON "INICIAR SESION"
    connect(ui->botonIniciar, &QPushButton::clicked,
            this, &PantallaIniciarSesion::intentarIniciar);

    //ENLACE "REGISTRATE"
    // avisa a main.cpp, que cambia a la pantalla "Registrate"
    connect(ui->botonRegistrate, &QPushButton::clicked,
            this, &PantallaIniciarSesion::registroPedido);
}

// el campo gana o pierde el cursor (ver 2. ANIMACIONES)
bool PantallaIniciarSesion::eventFilter(QObject *objeto, QEvent *evento)
{
    marcarEnfoque(objeto, evento, { ui->campoCorreo, ui->campoContrasena });

    return QWidget::eventFilter(objeto, evento);
}

// PANTALLA "REGISTRATE"

// constructor
PantallaRegistrarse::PantallaRegistrarse(QWidget *parent)
    : QWidget(parent), ui(new Ui::PantallaRegistrarse)
{
    ui->setupUi(this);   // crea lo que esta acomodado en pantallaregistrarse.ui

    // 1. DISEÑO
    aplicarDiseno(this, ui->tarjetaRegistro,
                  { ui->campoNombre, ui->campoCorreo, ui->campoContrasena },
                  { ui->cajaNombre, ui->cajaCorreo, ui->cajaContrasena });
    ponerIcono(ui->iconoUsuario, ":/iconos/usuario.svg");
    ponerIcono(ui->iconoNombre, ":/iconos/usuario.svg");
    ponerIcono(ui->iconoCorreo, ":/iconos/correo.svg");

    conectarBotones();   // 3. CONEXIONES

    ui->campoNombre->setFocus();
}

// destructor
PantallaRegistrarse::~PantallaRegistrarse()
{
    delete ui;
}

void PantallaRegistrarse::conectarBotones()
{
    //BOTON DEL OJO
    connect(ui->botonOjo, &QToolButton::clicked, this, [this]()
    {
        alternarContrasena(ui->campoContrasena, ui->botonOjo);
    });

    //MENSAJES DE ERROR DE LOS CAMPOS
    // los mensajes de error empiezan vacios
    limpiarError(ui->campoNombre, ui->errorNombre);
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    // al volver a escribir se quita el aviso de ese campo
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

    //TECLA ENTER
    // pasa al siguiente campo; en la contraseña crea la cuenta
    connect(ui->campoNombre, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoCorreo->setFocus();
    });

    connect(ui->campoCorreo, &QLineEdit::returnPressed, this, [this]()
    {
        ui->campoContrasena->setFocus();
    });

    connect(ui->campoContrasena, &QLineEdit::returnPressed,
            this, &PantallaRegistrarse::intentarRegistrar);

    //BOTON "CREAR CUENTA"
    connect(ui->botonCrear, &QPushButton::clicked,
            this, &PantallaRegistrarse::intentarRegistrar);

    //ENLACE "INICIA SESION"
    // avisa a main.cpp, que regresa a la pantalla "Iniciar sesion"
    connect(ui->botonIniciaSesion, &QPushButton::clicked,
            this, &PantallaRegistrarse::inicioSesionPedido);
}

// el campo gana o pierde el cursor (ver 2. ANIMACIONES)
bool PantallaRegistrarse::eventFilter(QObject *objeto, QEvent *evento)
{
    marcarEnfoque(objeto, evento, { ui->campoNombre, ui->campoCorreo, ui->campoContrasena });

    return QWidget::eventFilter(objeto, evento);
}


// 4. FUNCIONES

// PANTALLA "INICIAR SESION"

// deja la pantalla como nueva
void PantallaIniciarSesion::limpiar()
{
    ui->campoCorreo->clear();
    ui->campoContrasena->clear();
    ocultarContrasena(ui->campoContrasena, ui->botonOjo);

    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    ui->campoCorreo->setFocus();
}

// boton "Iniciar sesion": revisa que el correo y la contraseña esten bien escritos
void PantallaIniciarSesion::intentarIniciar()
{
    const QString correo = ui->campoCorreo->text().trimmed();
    const QString contrasena = ui->campoContrasena->text();   // la contraseña no se recorta (los espacios cuentan)

    bool valido = true;

    // correo vacio o mal escrito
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

    // contraseña vacia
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

    // el cursor va al primer campo con error
    if (!valido)
    {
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

    emit inicioPedido(correo, contrasena);   // todo bien: main.cpp revisa la cuenta
}

// cuenta incorrecta: los dos campos en rojo
void PantallaIniciarSesion::mostrarErrorSesion(const QString& texto)
{
    marcarError(ui->campoCorreo, ui->errorCorreo, QString());
    marcarError(ui->campoContrasena, ui->errorContrasena, texto);

    ui->campoContrasena->clear();
    ui->campoContrasena->setFocus();
}

// PANTALLA "REGISTRATE"

// deja la pantalla como nueva
void PantallaRegistrarse::limpiar()
{
    ui->campoNombre->clear();
    ui->campoCorreo->clear();
    ui->campoContrasena->clear();
    ocultarContrasena(ui->campoContrasena, ui->botonOjo);

    limpiarError(ui->campoNombre, ui->errorNombre);
    limpiarError(ui->campoCorreo, ui->errorCorreo);
    limpiarError(ui->campoContrasena, ui->errorContrasena);

    ui->campoNombre->setFocus();
}

// boton "Crear cuenta": revisa nombre, correo y contraseña (mismas reglas que la consola)
void PantallaRegistrarse::intentarRegistrar()
{
    const QString nombre = ui->campoNombre->text().trimmed();
    const QString correo = ui->campoCorreo->text().trimmed();
    const QString contrasena = ui->campoContrasena->text();   // la contraseña no se recorta (los espacios cuentan)

    QLineEdit *primerError = nullptr;   // primer campo con error (ahi se pone el cursor)

    // nombre vacio
    if (!validarNombreUsuario(nombre.toStdString()))   // INTERFAZ
    {
        marcarError(ui->campoNombre, ui->errorNombre, "Escribe tu nombre.");
        primerError = ui->campoNombre;
    }
    else
    {
        limpiarError(ui->campoNombre, ui->errorNombre);
    }

    // correo vacio o mal escrito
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

    // contraseña vacia o de menos de 8 caracteres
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

    // si hubo error, no se registra
    if (primerError)
    {
        primerError->setFocus();
        return;
    }

    emit registroPedido(nombre, correo, contrasena);   // todo bien: main.cpp guarda la cuenta
}

// el correo ya existe: se marca en rojo
void PantallaRegistrarse::mostrarErrorCorreo(const QString& texto)
{
    marcarError(ui->campoCorreo, ui->errorCorreo, texto);
    ui->campoCorreo->setFocus();
    ui->campoCorreo->selectAll();
}
