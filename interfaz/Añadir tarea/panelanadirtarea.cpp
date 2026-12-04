#include "panelanadirtarea.h"
#include "ui_panelanadirtarea.h"
#include "herramientas.h"   
#include "Validaciones y Mensajes/Validaciones.h"   // INTERFAZ
#include "Clases Tareas/Tarea.h"   // INTERFAZ
#include "Clases Tareas/TareaConFecha.h"   // INTERFAZ

#include <QCalendarWidget>
#include <QDate>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QRegularExpressionValidator>
#include <QShortcut>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QToolButton>

#include <stdexcept>



// AÑADIR TAREA (panel; tambien sirve para editar) ---------------
// se abre con el boton "Nueva tarea" del tablero o al dar clic en una tarjeta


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
QWidget#PanelAnadirTarea {
    /* colores */
    background: #FDF4EC;
    /* tamaño y forma: linea a la izquierda */
    border-left: 1px solid #E6D3C5;
}
)css";


// DISEÑO: TITULO ("Añadir tarea" / "Editar tarea") Y BOTON X
static const char *ESTILO_TITULO = R"css(
#tituloPanel {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 55px;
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

// DISEÑO: CAMPOS (Titulo, Descripcion y Fecha limite)
static const char *ESTILO_CAMPOS = R"css(
/* "Titulo *" y "Descripcion" */
QLabel[clase="etiqueta"] {
    /* texto */
    font-size: 29px;
    font-weight: 600;
}

/* Campos de texto */
QLineEdit, QPlainTextEdit {
    /* colores */
    color: #33140D;
    background: #FFFAF6;
    selection-background-color: #E9C9AE;
    selection-color: #33140D;
    /* texto */
    font-size: 26px;
    /* tamaño y forma */
    border: 2px solid #DCC6B7;
    border-radius: 12px;
}

QLineEdit {
    /* tamaño y forma: espacio a los lados del texto */
    padding: 0 22px;
}

/* Campo del titulo */
#campoTitulo {
    /* texto */
    font-size: 24px;
}

QPlainTextEdit {
    /* tamaño y forma */
    padding: 14px 18px;
}

/* El campo que tiene el cursor */
QLineEdit:focus, QPlainTextEdit:focus {
    /* tamaño y forma: borde caramelo */
    border: 2px solid #CF9C76;
}

/* Campo con error: borde rojo */
QLineEdit[error="true"] {
    /* tamaño y forma */
    border: 2px solid #C8414F;
}

/* Campo de fecha */
#campoFecha {
    /* colores */
    background: #FFFAF6;
    /* texto */
    font-size: 25px;
    /* tamaño y forma */
    padding: 0 18px;
    border: 2px solid #DCC6B7;
    border-radius: 10px;
}

/* Icono del calendario dentro del campo de fecha */
#botonCalendario {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
    border-radius: 8px;
}

#botonCalendario:hover {
    /* colores */
    background: rgba(201, 139, 92, 0.14);
}

/* Fecha gris mientras "Fecha limite" no este marcada */
#campoFecha:disabled {
    /* colores */
    color: #8C7468;
    background: #EFE3DA;
    /* tamaño y forma */
    border: 2px solid #EFE3DA;
}
)css";

// DISEÑO: CASILLAS ("Fecha limite" y "Prioritaria")
static const char *ESTILO_CASILLAS = R"css(
QCheckBox {
    /* texto */
    font-size: 28px;
    font-weight: 600;
    /* tamaño y forma: espacio entre la casilla y el texto */
    spacing: 24px;
}

/* El cuadrito */
QCheckBox::indicator {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma */
    width: 32px;
    height: 32px;
    border: 2px solid #A88A77;
    border-radius: 7px;
}

QCheckBox::indicator:hover {
    /* colores */
    border-color: #C98B5C;
}

/* Marcada: verde con palomita */
QCheckBox::indicator:checked {
    /* colores */
    background: #959C74;
    border-color: #959C74;
    image: url(:/iconos/palomita.svg);
}
)css";


// DISEÑO: MENSAJES (errores en rojo y "Se creara como pendiente")
static const char *ESTILO_MENSAJES = R"css(
QLabel[clase="error"] {
    /* colores */
    color: #C8414F;
    /* texto */
    font-size: 21px;
}

#notaPendiente {
    /* colores */
    color: #6B5248;
    /* texto */
    font-size: 25px;
}
)css";

// DISEÑO: BOTONES DE ABAJO ("Cancelar" y "Guardar")
static const char *ESTILO_BOTONES = R"css(
/* Boton "Cancelar" (contorno) */
#botonCancelar {
    /* colores */
    color: #2A0E08;
    background: #FFF8F2;
    /* texto */
    font-size: 30px;
    font-weight: 500;
    /* tamaño y forma */
    border: 2px solid #B8977F;
    border-radius: 12px;
}

#botonCancelar:hover {
    /* colores */
    background: #FFFBF7;
    border-color: #C98B5C;
}

/* Boton "Guardar" (relleno caramelo) */
#botonGuardar {
    /* colores */
    color: #FFFFFF;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #CC8F5B, stop:1 #C1814B);
    /* texto */
    font-size: 30px;
    font-weight: 600;
    /* tamaño y forma */
    border: none;
    border-radius: 12px;
}

#botonGuardar:hover {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #D69B68, stop:1 #C98953);
}

/* "Guardando..." */
#botonGuardar:disabled {
    /* colores */
    background: #DDB999;
}
)css";

// DISEÑO: CALENDARIO (al presionar el icono de la fecha)
static const char *ESTILO_CALENDARIO = R"css(
/* Numeros de los dias */
QCalendarWidget QWidget {
    /* texto */
    font-size: 18px;
}

/* Mes, año y flechas */
QCalendarWidget QToolButton {
    /* colores */
    color: #33140D;
    background: transparent;
    /* texto */
    font-size: 20px;
    font-weight: 600;
    /* tamaño y forma */
    padding: 6px;
}

/* Barra de arriba (mes y año) */
QCalendarWidget QWidget#qt_calendar_navigationbar {
    /* colores */
    background: #F4E7DD;
}

/* Cuadricula de los dias */
QCalendarWidget QAbstractItemView {
    /* colores: dia elegido en caramelo */
    background: #FFFAF6;
    selection-background-color: #CA9264;
    selection-color: #FFFFFF;
}

/* Borde del calendario */
QCalendarWidget {
    /* tamaño y forma */
    border: 2px solid #C98B5C;
}

/* Lista de meses (al presionar el nombre del mes) */
QCalendarWidget QMenu {
    /* colores */
    color: #33140D;
    background: #FFFFFF;
    /* tamaño y forma */
    border: 2px solid #C98B5C;
    padding: 4px;
}

QCalendarWidget QMenu::item {
    /* tamaño y forma */
    padding: 6px 28px;
    border-radius: 6px;
}

QCalendarWidget QMenu::item:selected {
    /* colores */
    background: #CA9264;
    color: #FFFFFF;
}

/* Campo del año (al presionar el numero del año) */
QCalendarWidget QSpinBox {
    /* colores */
    color: #33140D;
    background: #FFFFFF;
    selection-background-color: #CA9264;
    selection-color: #FFFFFF;
    /* tamaño y forma */
    border: 2px solid #C98B5C;
    border-radius: 6px;
}
)css";

// DISEÑO: MINI VENTANA "¿Descartar los cambios?"
static const char *ESTILO_AVISOS = R"css(
QMessageBox {
    /* colores */
    background: #FDF4EC;
}

QMessageBox QLabel {
    /* texto */
    font-size: 22px;
}

QMessageBox QPushButton {
    /* colores */
    background: #FFF8F2;
    /* texto */
    font-size: 20px;
    /* tamaño y forma */
    min-width: 90px;
    min-height: 38px;
    border: 2px solid #CDB09B;
    border-radius: 10px;
}

QMessageBox QPushButton:hover {
    /* colores */
    border-color: #C98B5C;
}
)css";

// DISEÑO: sombra en el borde izquierdo del panel
static const QColor COLOR_SOMBRA(60, 30, 20, 70);
static const int DIFUMINADO_SOMBRA = 40;
static const int CORRIMIENTO_SOMBRA = -6;   // hacia la izquierda

// DISEÑO: icono del calendario dentro del campo de fecha
static const int TAMANO_ICONO_CALENDARIO = 30;
static const int TAMANO_BOTON_CALENDARIO = 42;
static const int MARGEN_BOTON_CALENDARIO = 10;   // espacio con la orilla derecha del campo
static const int ESPACIO_TEXTO_FECHA = 44;   // que el texto no quede debajo del boton
static const int SEPARACION_CALENDARIO = 6;   // espacio entre el campo y el calendario

// DISEÑO: fila de los dias del calendario (lun, mar...): fondo blanco y letra cafe
// (sabado y domingo conservan su color rojo)
static const QColor COLOR_FONDO_DIAS("#FFFFFF");
static const QColor COLOR_TEXTO_DIAS("#6B4A3A");

//Diseño del panel  
void PanelAnadirTarea::aplicarDiseno()
{
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo
    setFixedWidth(ANCHO);   // ancho fijo

    // colores, textos y tamaños
    setStyleSheet(QString(ESTILO_FONDO) + ESTILO_TITULO + ESTILO_CAMPOS + ESTILO_CASILLAS
                  + ESTILO_MENSAJES + ESTILO_BOTONES + ESTILO_CALENDARIO + ESTILO_AVISOS);

    // sombra en el borde izquierdo (no se puede poner con la hoja de estilo)
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(COLOR_SOMBRA);
    sombra->setBlurRadius(DIFUMINADO_SOMBRA);
    sombra->setOffset(CORRIMIENTO_SOMBRA, 0);
    setGraphicsEffect(sombra);
}

// boton del calendario dentro del campo de fecha, a la derecha
QWidget *PanelAnadirTarea::crearBotonCalendario()
{
    auto *botonCalendario = new QToolButton(ui->campoFecha);
    botonCalendario->setObjectName("botonCalendario");   // nombre que usa ESTILO_CAMPOS
    botonCalendario->setIcon(QIcon(":/iconos/calendario.svg"));   // icono del calendario
    botonCalendario->setIconSize(QSize(TAMANO_ICONO_CALENDARIO, TAMANO_ICONO_CALENDARIO));
    botonCalendario->setFixedSize(TAMANO_BOTON_CALENDARIO, TAMANO_BOTON_CALENDARIO);   // tamaño del boton
    botonCalendario->setCursor(Qt::PointingHandCursor);
    botonCalendario->setToolTip("Elegir fecha");

    // acomodo para pegar el boton a la derecha del campo
    auto *acomodoFecha = new QHBoxLayout(ui->campoFecha);
    acomodoFecha->setContentsMargins(0, 0, MARGEN_BOTON_CALENDARIO, 0);
    acomodoFecha->addStretch();
    acomodoFecha->addWidget(botonCalendario);

    ui->campoFecha->setTextMargins(0, 0, ESPACIO_TEXTO_FECHA, 0);   // que el texto no quede debajo del boton

    return botonCalendario;
}

// calendario que aparece al presionar el icono (sus colores: ESTILO_CALENDARIO)
void PanelAnadirTarea::crearCalendario()
{
    calendario = new QCalendarWidget(this);
    calendario->setWindowFlags(Qt::Popup);   // ventanita emergente (se cierra al dar clic fuera)
    calendario->setGridVisible(false);   // sin lineas entre los dias
    calendario->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);   // sin numero de semana
    calendario->setFirstDayOfWeek(Qt::Monday);   // la semana empieza en lunes

    // fila de los dias (lun, mar...)
    QTextCharFormat encabezado;
    encabezado.setBackground(COLOR_FONDO_DIAS);
    encabezado.setForeground(COLOR_TEXTO_DIAS);
    encabezado.setFontWeight(QFont::DemiBold);
    calendario->setHeaderTextFormat(encabezado);
    calendario->hide();   // empieza escondido
}


// 2. ANIMACIONES

// borde rojo y mensaje de error debajo del campo (titulo o fecha)
void PanelAnadirTarea::mostrarError(QWidget *campo, QWidget *mensaje, bool hayError)
{
    campo->setProperty("error", hayError);
    repintar(campo);   // vuelve a aplicar el estilo con la propiedad nueva

    mensaje->setVisible(hayError);
}


// 3. CONEXIONES (campos y botones)

// constructor
PanelAnadirTarea::PanelAnadirTarea(QWidget *parent)
    : QWidget(parent), ui(new Ui::PanelAnadirTarea), calendario(nullptr)
{
    ui->setupUi(this);   // crea lo que esta acomodado en panelanadirtarea.ui

    aplicarDiseno();   // 1. DISEÑO

    // solo deja escribir numeros y "/" en la fecha (maximo dd/mm/aaaa)
    ui->campoFecha->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[0-9/]{0,10}"), ui->campoFecha
    ));

    QWidget *botonCalendario = crearBotonCalendario();
    crearCalendario();

    conectarBotones(botonCalendario);   // 3. CONEXIONES

    limpiar();
}

// destructor
PanelAnadirTarea::~PanelAnadirTarea()
{
    delete ui;
}

void PanelAnadirTarea::conectarBotones(QWidget *botonCalendario)
{
    //BOTON DEL CALENDARIO
    // clic en el icono abre el calendario
    connect(static_cast<QToolButton*>(botonCalendario), &QToolButton::clicked,
            this, &PanelAnadirTarea::abrirCalendario);

    // al elegir un dia se escribe la fecha y se cierra el calendario
    connect(calendario, &QCalendarWidget::clicked, this, [this](const QDate& fecha)
    {
        ui->campoFecha->setText(fecha.toString("dd/MM/yyyy"));
        calendario->hide();
    });

    // CASILLA "FECHA LIMITE" 
    // la fecha solo se puede escribir si se marca
    connect(ui->casillaFecha, &QCheckBox::toggled, this, [this](bool marcada)
    {
        ui->campoFecha->setEnabled(marcada);

        if (marcada)
        {
            ui->campoFecha->setFocus();
        }
        else
        {
            mostrarError(ui->campoFecha, ui->errorFecha, false);
        }
    });

    // CAMPOS DE TITULO, FECHA Y DESCRIPCION 
    // quitar el aviso rojo al corregir
    connect(ui->campoTitulo, &QLineEdit::textChanged, this, [this]()
    {
        if (!ui->errorTitulo->isHidden() && !recortarEspacios(titulo().toStdString()).empty())
        {
            mostrarError(ui->campoTitulo, ui->errorTitulo, false);
        }
    });

    connect(ui->campoFecha, &QLineEdit::textChanged, this, [this]()
    {
        mostrarError(ui->campoFecha, ui->errorFecha, false);
    });

    // descripcion: maximo 1,000 caracteres
    connect(ui->campoDescripcion, &QPlainTextEdit::textChanged,
            this, &PanelAnadirTarea::limitarDescripcion);

    //BOTON "GUARDAR"
    // avisa al tablero, que guarda la tarea con el gestor
    connect(ui->botonGuardar, &QPushButton::clicked, this, &PanelAnadirTarea::guardarPedido);
    connect(ui->campoTitulo, &QLineEdit::returnPressed, this, &PanelAnadirTarea::guardarPedido);   // Enter en el titulo tambien guarda

    //BOTONES "CANCELAR" Y "X" 
    connect(ui->botonCancelar, &QPushButton::clicked, this, &PanelAnadirTarea::cerrarPedido);
    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelAnadirTarea::cerrarPedido);

    //TECLA ESC 
    // Esc tambien cierra el panel
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelAnadirTarea::cerrarPedido);
}


// 4. FUNCIONES

//AÑADIR TAREA: panel vacio 
// deja el panel vacio
void PanelAnadirTarea::limpiar()
{
    ui->tituloPanel->setText("Añadir tarea");   // titulo del panel
    ui->notaPendiente->show();   // "Se creara como pendiente"

    ui->campoTitulo->clear();
    ui->campoDescripcion->clear();
    ui->casillaFecha->setChecked(false);
    ui->campoFecha->clear();
    ui->campoFecha->setEnabled(false);
    ui->casillaPrioritaria->setChecked(false);

    mostrarError(ui->campoTitulo, ui->errorTitulo, false);
    mostrarError(ui->campoFecha, ui->errorFecha, false);
    ui->errorGuardar->hide();

    ponerGuardando(false);
    ui->campoTitulo->setFocus();

    inicial = datosActuales();   // se guarda como se abrio (para saber si hubo cambios)
}

//EDITAR TAREA: panel con los datos de una tarea 

// llena el panel con los datos de una tarea
void PanelAnadirTarea::cargar(const Tarea& tarea)
{
    limpiar();

    ui->tituloPanel->setText("Editar tarea");   // titulo del panel

    ui->notaPendiente->hide();   // al editar, la tarea se queda en su columna

    ui->campoTitulo->setText(QString::fromStdString(tarea.obtenerTitulo()));   // INTERFAZ
    ui->campoDescripcion->setPlainText(QString::fromStdString(tarea.obtenerDescripcion()));   // INTERFAZ
    ui->casillaPrioritaria->setChecked(tarea.esPrioritaria());   // INTERFAZ

    // solo las tareas con fecha limite tienen fecha
    if (const auto *conFecha = dynamic_cast<const TareaConFecha*>(&tarea))   // INTERFAZ
    {
        ui->casillaFecha->setChecked(true);
        ui->campoFecha->setText(QString::fromStdString(conFecha->obtenerFechaLimite()));   // INTERFAZ
    }

    ui->campoTitulo->setFocus();
    ui->campoTitulo->end(false);   // el cursor queda al final del titulo

    inicial = datosActuales();   // se guarda como se abrio (para saber si hubo cambios)
}

//CAMPOS (lo que escribio el usuario) 

// junta lo que esta escrito en el panel
PanelAnadirTarea::Datos PanelAnadirTarea::datosActuales() const
{
    Datos datos;
    datos.titulo = ui->campoTitulo->text();
    datos.descripcion = ui->campoDescripcion->toPlainText();
    datos.conFecha = ui->casillaFecha->isChecked();
    datos.fecha = datos.conFecha ? ui->campoFecha->text() : QString();
    datos.prioritaria = ui->casillaPrioritaria->isChecked();
    return datos;
}

// getters
QString PanelAnadirTarea::titulo() const
{
    return ui->campoTitulo->text();
}

QString PanelAnadirTarea::descripcion() const
{
    return ui->campoDescripcion->toPlainText();
}

bool PanelAnadirTarea::tieneFechaLimite() const
{
    return ui->casillaFecha->isChecked();
}

QString PanelAnadirTarea::fechaLimite() const
{
    if (!tieneFechaLimite())
    {
        return "";
    }

    return ui->campoFecha->text().trimmed();
}

bool PanelAnadirTarea::esPrioritaria() const
{
    return ui->casillaPrioritaria->isChecked();
}

// compara lo escrito ahora contra como se abrio
bool PanelAnadirTarea::hayCambios() const
{
    const Datos ahora = datosActuales();

    return ahora.titulo != inicial.titulo
        || ahora.descripcion != inicial.descripcion
        || ahora.conFecha != inicial.conFecha
        || ahora.fecha != inicial.fecha
        || ahora.prioritaria != inicial.prioritaria;
}

// no deja escribir ni pegar mas de 1,000 caracteres
void PanelAnadirTarea::limitarDescripcion()
{
    QString texto = ui->campoDescripcion->toPlainText();

    if (texto.size() <= static_cast<int>(MAX_DESCRIPCION))
    {
        return;
    }

    QTextCursor cursor = ui->campoDescripcion->textCursor();
    int posicion = cursor.position();

    ui->campoDescripcion->blockSignals(true);
    ui->campoDescripcion->setPlainText(texto.left(static_cast<int>(MAX_DESCRIPCION)));
    ui->campoDescripcion->blockSignals(false);

    cursor = ui->campoDescripcion->textCursor();
    cursor.setPosition(qMin(posicion, static_cast<int>(MAX_DESCRIPCION)));
    ui->campoDescripcion->setTextCursor(cursor);
}

//BOTON DEL CALENDARIO 

// muestra el calendario debajo del campo de fecha, alineado a la derecha
void PanelAnadirTarea::abrirCalendario()
{
    QDate escrita = QDate::fromString(ui->campoFecha->text(), "dd/MM/yyyy");
    calendario->setSelectedDate(escrita.isValid() ? escrita : QDate::currentDate());   // abre en la fecha escrita, o en hoy

    QPoint abajo = ui->campoFecha->mapToGlobal(
        QPoint(ui->campoFecha->width(), ui->campoFecha->height() + SEPARACION_CALENDARIO)
    );
    calendario->adjustSize();
    calendario->move(abajo.x() - calendario->width(), abajo.y());   // lo pone debajo del campo
    calendario->show();
}

//BOTON "GUARDAR" 

// mismas validaciones que la consola
bool PanelAnadirTarea::validar()
{
    bool valido = true;

    try
    {
        validarTitulo(titulo().toStdString());   // INTERFAZ: titulo obligatorio (maximo 100)
        mostrarError(ui->campoTitulo, ui->errorTitulo, false);
    }
    catch (const std::invalid_argument&)
    {
        ui->errorTitulo->setText("La tarea necesita un título");
        mostrarError(ui->campoTitulo, ui->errorTitulo, true);
        valido = false;
    }

    // fecha limite: si la casilla esta marcada, debe existir (se aceptan fechas pasadas)
    if (tieneFechaLimite())
    {
        QString fecha = fechaLimite();

        if (fecha.isEmpty())
        {
            ui->errorFecha->setText("Escribe la fecha límite (dd/mm/aaaa)");
            mostrarError(ui->campoFecha, ui->errorFecha, true);
            valido = false;
        }
        else if (!validarFechaLimite(fecha.toStdString()))   // INTERFAZ
        {
            ui->errorFecha->setText("Esa fecha no existe. Usa dd/mm/aaaa");
            mostrarError(ui->campoFecha, ui->errorFecha, true);
            valido = false;
        }
    }

    // el cursor va al primer campo con error
    if (!ui->errorTitulo->isHidden())
    {
        ui->campoTitulo->setFocus();
    }
    else if (!ui->errorFecha->isHidden())
    {
        ui->campoFecha->setFocus();
    }

    return valido;
}

// mientras se guarda el boton dice "Guardando..."
void PanelAnadirTarea::ponerGuardando(bool guardando)
{
    ui->botonGuardar->setEnabled(!guardando);
    ui->botonGuardar->setText(guardando ? "Guardando..." : "Guardar");
}

// aviso de que no se pudo guardar
void PanelAnadirTarea::mostrarErrorGuardar()
{
    ui->errorGuardar->show();
}

//BOTONES "CANCELAR" Y "X" 

// si hay cambios, pregunta antes de cerrar
bool PanelAnadirTarea::confirmarCierre()
{
    if (!hayCambios())
    {
        return true;
    }

    return preguntar(this, ui->tituloPanel->text(), "¿Descartar los cambios?", QString(), "Sí", "No");
}
