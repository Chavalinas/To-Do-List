#include "panelpapelera.h"
#include "ui_panelpapelera.h"
#include "herramientas.h"

#include "Clases Tareas/Tarea.h"   // INTERFAZ

#include <QCheckBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QVBoxLayout>

#include <functional>


// PAPELERA (ventana del centro) ---------------
// se abre con el boton Papelera del tablero


// PIEZAS

//UNA FILA DE LA PAPELERA
// casilla, titulo, descripcion y la columna de donde viene
class ElementoPapelera : public QFrame
{
public:
    static constexpr int ALTO = 128;   // alto de cada fila

    std::function<void()> alCambiar;   // se llama al marcar o desmarcar

    ElementoPapelera(const Tarea& tarea, QWidget *parent);   // constructor

    int idTarea() const;   // getter: ID de la tarea

    bool estaSeleccionado() const;   // getter: ¿esta marcada?

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;   // clic en cualquier parte de la fila

private:
    int id;
    QCheckBox *casilla;

    void marcar(bool marcada);   // borde caramelo mientras esta seleccionada
};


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
QWidget#PanelPapelera {
    /* colores */
    background: #FDF4EC;
    /* tamaño y forma: esquinas redondeadas */
    border: 1px solid #E6D3C5;
    border-radius: 22px;
}
)css";

// DISEÑO: TITULO "PAPELERA" Y BOTON X
static const char *ESTILO_TITULO = R"css(
/* "Papelera" */
#tituloPapelera {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 46px;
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

// DISEÑO: LISTA DE TAREAS ELIMINADAS
static const char *ESTILO_LISTA = R"css(
/* Area con desplazamiento: sin fondo */
QScrollArea, #contenedorPapelera {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
}

/* "La papelera esta vacia" */
#textoVacio {
    /* colores */
    color: #8C7468;
    /* texto */
    font-size: 26px;
}
)css";

// DISEÑO: CADA TAREA DE LA PAPELERA
static const char *ESTILO_FILAS = R"css(
/* La fila */
#elementoPapelera {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma */
    border: 2px solid #E2CDBE;
    border-radius: 12px;
}

#elementoPapelera:hover {
    /* colores */
    border-color: #D7A37C;
}

/* Fila marcada */
#elementoPapelera[seleccionado="true"] {
    /* colores */
    background: #FFF6EE;
    border-color: #CF9C76;
}

/* Titulo */
#tituloElemento {
    /* colores */
    color: #2A0E08;
    /* texto */
    font-size: 28px;
    font-weight: 600;
}

/* Descripcion */
#descripcionElemento {
    /* colores */
    color: #5E4339;
    /* texto */
    font-size: 23px;
}

/* Columna de donde viene ("Pendiente", "En proceso"...) */
#estadoElemento {
    /* colores */
    color: #5E4339;
    /* texto */
    font-size: 22px;
}

/* Punto de color de la columna de donde viene (estado 0, 1 y 2) */
QLabel[clase="puntoPapelera"] {
    /* tamaño y forma: circulo */
    border-radius: 7px;
}

QLabel[clase="puntoPapelera"][estado="0"] {
    /* colores: pendiente */
    background: #CB9466;
}

QLabel[clase="puntoPapelera"][estado="1"] {
    /* colores: en proceso */
    background: #D38888;
}

QLabel[clase="puntoPapelera"][estado="2"] {
    /* colores: completado */
    background: #989F79;
}

/* Casilla para seleccionar */
#casillaElemento::indicator {
    /* colores */
    background: #FFFAF6;
    /* tamaño y forma */
    width: 34px;
    height: 34px;
    border: 2px solid #A88A77;
    border-radius: 7px;
}

#casillaElemento::indicator:hover {
    /* colores */
    border-color: #C98B5C;
}

#casillaElemento::indicator:checked {
    /* colores: caramelo con palomita */
    background: #C98B5C;
    border-color: #C98B5C;
    image: url(:/iconos/palomita.svg);
}
)css";

// DISEÑO: PARTE DE ABAJO ("N tareas seleccionadas", Eliminar y Recuperar)
static const char *ESTILO_BOTONES = R"css(
/* "N tareas seleccionadas" */
#textoSeleccion {
    /* colores */
    color: #3B1E16;
    /* texto */
    font-size: 25px;
}

/* Boton "Eliminar" (contorno rojo) */
#botonEliminar {
    /* colores */
    color: #C8414F;
    background: #FFF8F2;
    /* texto */
    font-size: 27px;
    font-weight: 600;
    /* tamaño y forma */
    border: 2px solid #C8414F;
    border-radius: 12px;
}

#botonEliminar:hover {
    /* colores */
    background: #FCEDEC;
}

#botonEliminar:disabled {
    /* colores: apagado (no hay nada seleccionado) */
    color: #D9A7A9;
    border-color: #E6C3C2;
    background: #FBF3EE;
}

/* Boton "Recuperar" (relleno caramelo) */
#botonRecuperar {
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

#botonRecuperar:hover {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #D69B68, stop:1 #C98953);
}

#botonRecuperar:disabled {
    /* colores: apagado */
    background: #DDB999;
}
)css";

// DISEÑO: MINI VENTANAS ("¿Eliminar para siempre?" y avisos)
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
static const int ANCHO_PAPELERA = 900;   // ancho de la ventana
static const int VISIBLES = 4;   // tareas que se ven sin desplazar
static const int SEPARACION = 14;   // espacio entre tareas
static const int MARGEN_TABLERO = 60;   // espacio que deja con la orilla del tablero
static const int TAMANO_ICONO_TITULO = 44;   // icono junto al titulo

// DISEÑO: medidas de cada fila
static const int TAMANO_PUNTO = 14;   // punto de color del estado
static const int ESPACIO_PUNTO = 10;   // entre el punto y su texto
static const int ESPACIO_TEXTOS = 2;   // entre titulo, descripcion y estado
static const int MARGEN_LADOS = 26;   // margenes de la fila
static const int MARGEN_ARRIBA_ABAJO = 12;
static const int ESPACIO_CASILLA = 26;   // entre la casilla y los textos

// DISEÑO: sombra alrededor de la ventana
static const QColor COLOR_SOMBRA(60, 30, 20, 80);
static const int DIFUMINADO_SOMBRA = 48;
static const int BAJADA_SOMBRA = 8;

//Diseño de la ventana
void PanelPapelera::aplicarDiseno()
{
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo

    // colores, textos y tamaños
    setStyleSheet(QString(ESTILO_FONDO) + ESTILO_TITULO + ESTILO_LISTA
                  + ESTILO_FILAS + ESTILO_BOTONES + ESTILO_AVISOS);

    setFocusPolicy(Qt::StrongFocus);   // para que Esc funcione en cuanto se abre

    // icono junto al titulo
    ui->iconoTitulo->setPixmap(QIcon(":/iconos/papelera.svg").pixmap(TAMANO_ICONO_TITULO, TAMANO_ICONO_TITULO));
    ui->iconoTitulo->setAlignment(Qt::AlignCenter);

    // el area con desplazamiento no pinta fondo propio
    ui->desplazamientoPapelera->viewport()->setAutoFillBackground(false);
    ui->contenedorPapelera->setAutoFillBackground(false);

    // sombra alrededor de la ventana
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(COLOR_SOMBRA);
    sombra->setBlurRadius(DIFUMINADO_SOMBRA);
    sombra->setOffset(0, BAJADA_SOMBRA);
    setGraphicsEffect(sombra);
}

//Diseño de cada fila: arma la fila con los datos de la tarea
ElementoPapelera::ElementoPapelera(const Tarea& tarea, QWidget *parent)
    : QFrame(parent), id(tarea.obtenerId())   // INTERFAZ
{
    setObjectName("elementoPapelera");   // nombre que usa ESTILO_FILAS
    setFixedHeight(ALTO);
    setCursor(Qt::PointingHandCursor);

    // casilla para seleccionarla
    casilla = new QCheckBox(this);
    casilla->setObjectName("casillaElemento");
    casilla->setCursor(Qt::PointingHandCursor);

    // textos (se recortan con "..." si no caben)
    auto *titulo = new EtiquetaRecortada(
        QString::fromStdString(tarea.obtenerTitulo()), this   // INTERFAZ
    );
    titulo->setObjectName("tituloElemento");

    auto *descripcion = new EtiquetaRecortada(
        QString::fromStdString(tarea.obtenerDescripcion()), this   // INTERFAZ
    );
    descripcion->setObjectName("descripcionElemento");

    // columna en la que estaba (ahi regresa si se recupera)
    int estado = static_cast<int>(tarea.obtenerEstado());   // INTERFAZ

    // puntito de color del estado
    auto *punto = new QLabel(this);
    punto->setProperty("clase", "puntoPapelera");
    punto->setProperty("estado", estado);
    punto->setFixedSize(TAMANO_PUNTO, TAMANO_PUNTO);

    auto *textoEstado = new QLabel(
        QString::fromStdString(estadoATexto(tarea.obtenerEstado())), this   // INTERFAZ
    );
    textoEstado->setObjectName("estadoElemento");

    // punto + texto del estado
    auto *filaEstado = new QHBoxLayout();
    filaEstado->setSpacing(ESPACIO_PUNTO);
    filaEstado->addWidget(punto);
    filaEstado->addWidget(textoEstado);
    filaEstado->addStretch();

    // acomodo de la fila (casilla a la izquierda, textos a la derecha)
    auto *textos = new QVBoxLayout();
    textos->setSpacing(ESPACIO_TEXTOS);
    textos->addWidget(titulo);
    textos->addWidget(descripcion);
    textos->addLayout(filaEstado);

    auto *fila = new QHBoxLayout(this);
    fila->setContentsMargins(MARGEN_LADOS, MARGEN_ARRIBA_ABAJO, MARGEN_LADOS, MARGEN_ARRIBA_ABAJO);
    fila->setSpacing(ESPACIO_CASILLA);
    fila->addWidget(casilla);
    fila->addLayout(textos, 1);

    // marcar o desmarcar la casilla (ver 2. ANIMACIONES)
    connect(casilla, &QCheckBox::toggled, this, [this](bool marcada) { marcar(marcada); });
}

// DISEÑO: tamaño de la ventana (hasta 4 tareas; con mas aparece la barra) y la centra
void PanelPapelera::acomodar(const QSize& tablero)
{
    int ancho = qMin(ANCHO_PAPELERA, tablero.width() - MARGEN_TABLERO);

    int alto = ui->textoVacio->minimumHeight();

    if (!elementos.isEmpty())
    {
        int visibles = qMin(static_cast<int>(elementos.size()), VISIBLES);
        alto = visibles * ElementoPapelera::ALTO + (visibles - 1) * SEPARACION;
    }

    ui->desplazamientoPapelera->setFixedHeight(alto);

    int sobra = layout()->sizeHint().height() - (tablero.height() - MARGEN_TABLERO);

    if (sobra > 0)
    {
        ui->desplazamientoPapelera->setFixedHeight(qMax(ElementoPapelera::ALTO, alto - sobra));
    }

    int altoVentana = layout()->sizeHint().height();
    setGeometry((tablero.width() - ancho) / 2, (tablero.height() - altoVentana) / 2,
                ancho, altoVentana);
}


// 2. ANIMACIONES

// borde caramelo mientras la fila esta seleccionada (#elementoPapelera[seleccionado="true"])
void ElementoPapelera::marcar(bool marcada)
{
    setProperty("seleccionado", marcada);
    repintar(this);

    if (alCambiar)
    {
        alCambiar();
    }
}


// 3. CONEXIONES (botones)

// constructor
PanelPapelera::PanelPapelera(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::PanelPapelera), gestor(gestor)   // INTERFAZ
{
    ui->setupUi(this);   // crea lo que esta acomodado en panelpapelera.ui

    aplicarDiseno();   // 1. DISEÑO

    conectarBotones();   // 3. CONEXIONES
}

// destructor
PanelPapelera::~PanelPapelera()
{
    delete ui;
}

void PanelPapelera::conectarBotones()
{
    //BOTONES X, RECUPERAR Y ELIMINAR
    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelPapelera::cerrarPedido);
    connect(ui->botonRecuperar, &QPushButton::clicked, this, [this]() { recuperarSeleccionadas(); });
    connect(ui->botonEliminar, &QPushButton::clicked, this, [this]() { eliminarSeleccionadas(); });

    //TECLA ESC
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelPapelera::cerrarPedido);
}

//CLIC EN CUALQUIER PARTE DE UNA FILA: marca o desmarca
void ElementoPapelera::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
    {
        casilla->toggle();
    }

    QFrame::mouseReleaseEvent(event);
}


// 4. FUNCIONES

//LISTA

// borra las filas anteriores y pone una por cada tarea de la papelera
void PanelPapelera::cargar()
{
    for (ElementoPapelera *elemento : elementos)
    {
        ui->listaPapelera->removeWidget(elemento);
        delete elemento;
    }

    elementos.clear();

    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerPapelera();   // INTERFAZ: tareas de la papelera

    for (size_t i = 0; i < tareas.size(); i++)
    {
        auto *elemento = new ElementoPapelera(*tareas[i], ui->contenedorPapelera);
        elemento->alCambiar = [this]() { actualizarSeleccion(); };
        ui->listaPapelera->insertWidget(static_cast<int>(i), elemento);
        elementos.append(elemento);
    }

    ui->textoVacio->setVisible(elementos.isEmpty());   // mensaje si esta vacia
    actualizarSeleccion();

    if (parentWidget())
    {
        acomodar(parentWidget()->size());
    }
}

// getters de cada fila
int ElementoPapelera::idTarea() const
{
    return id;
}

bool ElementoPapelera::estaSeleccionado() const
{
    return casilla->isChecked();
}

//CASILLAS (tareas seleccionadas)

// junta los IDs de las filas marcadas
std::vector<int> PanelPapelera::seleccionadas() const
{
    std::vector<int> ids;

    for (ElementoPapelera *elemento : elementos)
    {
        if (elemento->estaSeleccionado())
        {
            ids.push_back(elemento->idTarea());
        }
    }

    return ids;
}

// "N tareas seleccionadas" y activa/desactiva los botones
void PanelPapelera::actualizarSeleccion()
{
    int cantidad = static_cast<int>(seleccionadas().size());

    if (cantidad == 1)
    {
        ui->textoSeleccion->setText("1 tarea seleccionada");
    }
    else
    {
        ui->textoSeleccion->setText(QString("%1 tareas seleccionadas").arg(cantidad));
    }

    ui->botonEliminar->setEnabled(cantidad > 0);
    ui->botonRecuperar->setEnabled(cantidad > 0);
}

//BOTON "RECUPERAR"

// cada tarea regresa a la columna del estado que tenia
void PanelPapelera::recuperarSeleccionadas()
{
    std::vector<int> ids = seleccionadas();
    int fallidas = 0;

    for (int id : ids)
    {
        if (!gestor.recuperar(id))   // INTERFAZ: cuenta las que no se pudieron
        {
            fallidas++;
        }
    }

    cargar();
    emit tareasCambiadas();

    if (fallidas > 0)
    {
        avisar(this, "Papelera", "No se pudieron recuperar algunas tareas. Inténtalo de nuevo");
    }
}

//BOTON "ELIMINAR"

// borra para siempre las tareas marcadas
void PanelPapelera::eliminarSeleccionadas()
{
    std::vector<int> ids = seleccionadas();

    if (ids.empty())
    {
        return;
    }

    // pregunta antes (no se puede deshacer)
    QString texto = ids.size() == 1
        ? QString("¿Eliminar 1 tarea para siempre?")
        : QString("¿Eliminar %1 tareas para siempre?").arg(ids.size());

    if (!preguntar(this, "Papelera", texto, "Esta acción no se puede deshacer.",
                   "Eliminar", "Cancelar"))
    {
        return;
    }

    int fallidas = 0;

    for (int id : ids)
    {
        if (!gestor.eliminarPermanente(id))   // INTERFAZ: cuenta las que no se pudieron
        {
            fallidas++;
        }
    }

    cargar();
    emit tareasCambiadas();

    if (fallidas > 0)
    {
        avisar(this, "Papelera", "No se pudieron eliminar algunas tareas. Inténtalo de nuevo");
    }
}
