#include "panelexportar.h"
#include "ui_panelexportar.h"
#include "herramientas.h"

#include "Exportar/Exportador.h"   // INTERFAZ

#include <QButtonGroup>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>

#include <vector>


// EXPORTAR (ventana del centro) ---------------
// se abre con el boton "Exportar tareas" del tablero


// DISEÑO: FONDO Y LETRA DE LA VENTANA
static const char *ESTILO_FONDO = R"css(
/* Letra y color de toda la ventana */
QWidget {
    /* colores */
    color: #33140D;
    /* texto */
    font-family: "Outfit";
}

/* Fondo de la ventana */
QWidget#PanelExportar {
    /* colores */
    background: #FDF4EC;
    /* tamaño y forma: esquinas redondeadas */
    border: 1px solid #E6D3C5;
    border-radius: 22px;
}
)css";

// DISEÑO: TITULO, SUBTITULO Y BOTON X
static const char *ESTILO_TITULO = R"css(
/* "Exportar tareas" */
#tituloExportar {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 46px;
    font-weight: 700;
}

/* "Elige que tareas quieres guardar..." */
#subtituloExportar {
    /* colores */
    color: #5E4339;
    /* texto */
    font-size: 25px;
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

// DISEÑO: LAS 4 OPCIONES (Todas, Prioritarias, Con fecha, Prioritarias con fecha)
static const char *ESTILO_OPCIONES = R"css(
/* Recuadro de cada opcion */
QFrame[clase="opcion"] {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma */
    border: 2px solid #E2CDBE;
    border-radius: 12px;
}

QFrame[clase="opcion"]:hover {
    /* colores */
    border-color: #D7A37C;
}

/* La opcion elegida */
QFrame[clase="opcion"][elegida="true"] {
    /* colores */
    background: #FFF6EE;
    border-color: #CF9C76;
}

/* Nombre de la opcion (con su boton redondo) */
QRadioButton {
    /* colores */
    color: #2A0E08;
    background: transparent;
    /* texto */
    font-size: 28px;
    font-weight: 600;
    /* tamaño y forma: espacio entre el circulo y el texto */
    spacing: 16px;
}

/* Boton redondo */
QRadioButton::indicator {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma: circulo */
    width: 26px;
    height: 26px;
    border: 2px solid #A88A77;
    border-radius: 15px;
}

QRadioButton::indicator:hover {
    /* colores */
    border-color: #C98B5C;
}

/* Elegida: circulo caramelo con punto en medio (mismo tamaño) */
QRadioButton::indicator:checked {
    /* colores */
    border-color: #C98B5C;
    background: qradialgradient(cx:0.5, cy:0.5, radius:0.5, fx:0.5, fy:0.5,
                                stop:0 #C98B5C, stop:0.5 #C98B5C,
                                stop:0.56 #FFFAF6, stop:1 #FFFAF6);
}

/* Descripcion de la opcion */
QLabel[clase="descripcionOpcion"] {
    /* colores */
    color: #5E4339;
    background: transparent;
    /* texto */
    font-size: 23px;
    /* tamaño y forma: alineada con el texto de arriba */
    border: none;
    padding-left: 40px;
}

/* "No hay tareas que coincidan con esta opcion" */
#textoSinTareas {
    /* colores */
    color: #C8414F;
    /* texto */
    font-size: 24px;
    font-weight: 500;
}
)css";

// DISEÑO: BOTONES "CANCELAR" Y "EXPORTAR"
static const char *ESTILO_BOTONES = R"css(
/* Boton "Cancelar" (contorno) */
#botonCancelar {
    /* colores */
    color: #8A5A3C;
    background: #FFF8F2;
    /* texto */
    font-size: 27px;
    font-weight: 600;
    /* tamaño y forma */
    border: 2px solid #CDB09B;
    border-radius: 12px;
}

#botonCancelar:hover {
    /* colores */
    border-color: #C98B5C;
}

/* Boton "Exportar" (relleno caramelo) */
#botonExportar {
    /* colores */
    color: #FFFFFF;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #CC8F5B, stop:1 #C1814B);
    /* texto */
    font-size: 27px;
    font-weight: 600;
    /* tamaño y forma */
    border: none;
    border-radius: 12px;
}

#botonExportar:hover {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #D69B68, stop:1 #C98953);
}
)css";

// DISEÑO: MINI VENTANAS (reemplazar archivo y resultado)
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

// DISEÑO: medidas de la ventana
static const int ANCHO_EXPORTAR = 760;   // ancho de la ventana
static const int MARGEN_TABLERO = 60;   // espacio que deja con la orilla del tablero
static const int TAMANO_ICONO_TITULO = 44;   // icono junto al titulo

// DISEÑO: sombra alrededor de la ventana
static const QColor COLOR_SOMBRA(60, 30, 20, 80);
static const int DIFUMINADO_SOMBRA = 48;
static const int BAJADA_SOMBRA = 8;

//Diseño de la ventana
void PanelExportar::aplicarDiseno()
{
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo

    // colores, textos y tamaños
    setStyleSheet(QString(ESTILO_FONDO) + ESTILO_TITULO + ESTILO_OPCIONES
                  + ESTILO_BOTONES + ESTILO_AVISOS);

    setFocusPolicy(Qt::StrongFocus);   // para que Esc funcione en cuanto se abre

    // icono junto al titulo
    ui->iconoTitulo->setPixmap(QIcon(":/iconos/exportar.svg").pixmap(TAMANO_ICONO_TITULO, TAMANO_ICONO_TITULO));
    ui->iconoTitulo->setAlignment(Qt::AlignCenter);

    // sombra alrededor de la ventana
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(COLOR_SOMBRA);
    sombra->setBlurRadius(DIFUMINADO_SOMBRA);
    sombra->setOffset(0, BAJADA_SOMBRA);
    setGraphicsEffect(sombra);
}

// calcula el tamaño y la pone en el centro del tablero
void PanelExportar::acomodar(const QSize& tablero)
{
    int ancho = qMin(ANCHO_EXPORTAR, tablero.width() - MARGEN_TABLERO);
    int alto = layout()->sizeHint().height();

    setGeometry((tablero.width() - ancho) / 2, (tablero.height() - alto) / 2, ancho, alto);
}


// 2. ANIMACIONES

// la opcion elegida lleva la propiedad "elegida" (QFrame[clase="opcion"][elegida="true"])
void PanelExportar::actualizarOpciones()
{
    int elegida = opcionElegida();

    for (int i = 0; i < 4; i++)
    {
        opciones[i]->setProperty("elegida", i == elegida);
        repintar(opciones[i]);
    }

    ui->textoSinTareas->hide();
}


// 3. CONEXIONES (botones)

// filtro de cada opcion, en el orden en que aparecen
static const FiltroTareas FILTROS[4] = {
    FiltroTareas::TODAS,
    FiltroTareas::PRIORITARIAS,
    FiltroTareas::CON_FECHA,
    FiltroTareas::PRIORITARIAS_CON_FECHA
};

// constructor
PanelExportar::PanelExportar(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::PanelExportar), gestor(gestor)   // INTERFAZ
{
    ui->setupUi(this);   // crea lo que esta acomodado en panelexportar.ui

    aplicarDiseno();   // 1. DISEÑO

    conectarBotones();   // 3. CONEXIONES

    // el aviso ocupa su lugar aunque este oculto (la ventana no brinca)
    QSizePolicy politica = ui->textoSinTareas->sizePolicy();
    politica.setRetainSizeWhenHidden(true);
    ui->textoSinTareas->setSizePolicy(politica);

    reiniciar();
}

// destructor
PanelExportar::~PanelExportar()
{
    delete ui;
}

void PanelExportar::conectarBotones()
{
    //LAS 4 OPCIONES
    // se guardan en arreglos para recorrerlas con un for
    opciones[0] = ui->opcionTodas;
    opciones[1] = ui->opcionPrioritarias;
    opciones[2] = ui->opcionConFecha;
    opciones[3] = ui->opcionPrioritariasConFecha;

    radios[0] = ui->radioTodas;
    radios[1] = ui->radioPrioritarias;
    radios[2] = ui->radioConFecha;
    radios[3] = ui->radioPrioritariasConFecha;

    auto *grupo = new QButtonGroup(this);   // solo una opcion a la vez

    for (int i = 0; i < 4; i++)
    {
        grupo->addButton(radios[i], i);
        opciones[i]->installEventFilter(this);   // clic en el recuadro (ver eventFilter)

        // la descripcion tambien responde al clic
        for (QWidget *hijo : opciones[i]->findChildren<QWidget*>())
        {
            if (hijo != radios[i])
            {
                hijo->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            }
        }
    }

    // al cambiar de opcion se pinta el borde de la elegida
    connect(grupo, &QButtonGroup::idToggled, this, [this](int, bool marcada)
    {
        if (marcada)
        {
            actualizarOpciones();
        }
    });

    //BOTONES X, CANCELAR Y EXPORTAR
    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelExportar::cerrarPedido);
    connect(ui->botonCancelar, &QPushButton::clicked, this, &PanelExportar::cerrarPedido);
    connect(ui->botonExportar, &QPushButton::clicked, this, [this]() { exportar(); });

    //TECLA ESC
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelExportar::cerrarPedido);
}

// clic en el recuadro de una opcion: se marca su boton
bool PanelExportar::eventFilter(QObject *objeto, QEvent *evento)
{
    if (evento->type() == QEvent::MouseButtonRelease)
    {
        for (int i = 0; i < 4; i++)
        {
            if (objeto == opciones[i])
            {
                radios[i]->setChecked(true);
                return true;
            }
        }
    }

    return QWidget::eventFilter(objeto, evento);
}


// 4. FUNCIONES

// guarda el nombre de quien inicio sesion
void PanelExportar::ponerUsuario(const QString& nombre)
{
    nombreUsuario = nombre;
}

// deja elegida la primera opcion
void PanelExportar::reiniciar()
{
    radios[0]->setChecked(true);
    actualizarOpciones();
}

// busca cual boton redondo esta marcado
int PanelExportar::opcionElegida() const
{
    for (int i = 0; i < 4; i++)
    {
        if (radios[i]->isChecked())
        {
            return i;
        }
    }

    return 0;
}

//BOTON "EXPORTAR"

void PanelExportar::exportar()
{
    FiltroTareas filtro = FILTROS[opcionElegida()];

    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerTareas(filtro);   // INTERFAZ: tareas que cumplen el filtro (sin papelera)

    // sin coincidencias: se avisa y no se crea el archivo
    if (tareas.empty())
    {
        ui->textoSinTareas->show();
        return;
    }

    ui->textoSinTareas->hide();

    // se sugiere la carpeta Descargas
    QString carpeta = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (carpeta.isEmpty())
    {
        carpeta = QDir::homePath();
    }

    QString sugerido = QDir(carpeta).filePath(
        QString("tareas_%1.json").arg(QString::fromStdString(Exportador::textoFiltro(filtro)))   // INTERFAZ
    );

    // ventana del sistema para elegir donde guardar
    QString ruta = QFileDialog::getSaveFileName(
        this, "Guardar tareas", sugerido, "Archivo JSON (*.json)",
        nullptr, QFileDialog::DontConfirmOverwrite
    );

    // cancelar no es un error: no pasa nada
    if (ruta.isEmpty())
    {
        return;
    }

    // se agrega ".json" si falta
    if (!ruta.endsWith(".json", Qt::CaseInsensitive))
    {
        ruta += ".json";
    }

    // si el archivo ya existe, pregunta si se reemplaza
    if (QFileInfo::exists(ruta)
        && !preguntar(this, "Exportar tareas",
                      QString("El archivo \"%1\" ya existe.").arg(QFileInfo(ruta).fileName()),
                      "¿Quieres reemplazarlo?", "Reemplazar", "Cancelar"))
    {
        return;
    }

    bool exportado = Exportador::exportarJSON(   // INTERFAZ: escribe el archivo
        tareas,
        nombreUsuario.toStdString(),
        filtro,
        QFile::encodeName(ruta).toStdString()
    );

    // no se pudo guardar
    if (!exportado)
    {
        avisar(this, "Exportar tareas", "No se pudo exportar el archivo.",
               "Revisa que la ubicación exista y que tengas permiso para guardar ahí.");
        return;
    }

    // mensaje de exito con cuantas tareas se exportaron
    QString cantidad = tareas.size() == 1
        ? QString("Se exportó 1 tarea.")
        : QString("Se exportaron %1 tareas.").arg(tareas.size());

    avisar(this, "Exportar tareas", "Exportación completada. " + cantidad, ruta);

    emit cerrarPedido();
}
