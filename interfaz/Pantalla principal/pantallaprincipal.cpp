#include "pantallaprincipal.h"
#include "ui_pantallaprincipal.h"
#include "panelanadirtarea.h"
#include "panelpapelera.h"
#include "panelmicuenta.h"
#include "panelexportar.h"
#include "herramientas.h"

#include "Clases Tareas/Tarea.h"   // INTERFAZ
#include "Usuarios/Usuario.h"   // INTERFAZ

#include <QAbstractButton>
#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFontMetricsF>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QSpacerItem>
#include <QTimer>
#include <QToolButton>
#include <QVariantAnimation>
#include <QVBoxLayout>

#include <functional>
#include <stdexcept>


// PANTALLA PRINCIPAL (TABLERO) ---------------
// tablero con las columnas Pendiente, En proceso y Completado


// PIEZAS DEL TABLERO
// (aqui solo se declaran; su diseño y sus animaciones estan abajo)

//VELO (SOMBREADO)
// capa cafe semitransparente que oscurece el tablero cuando hay un panel abierto
class Velo : public QWidget
{
public:
    std::function<void()> alHacerClic;   // que hacer al dar clic sobre el velo

    explicit Velo(QWidget *parent);   // constructor

protected:
    void mousePressEvent(QMouseEvent *event) override;   // clic sobre el velo
};

//CASILLA DE LA TARJETA
// se dibuja con codigo (avance 0 = vacia, 1 = verde con palomita)
class CasillaTarjeta : public QWidget
{
public:
    CasillaTarjeta(double escala, QWidget *parent);   // constructor

    void ponerAvance(double nuevo);   // que tan completada se ve

protected:
    void paintEvent(QPaintEvent *) override;   // dibuja la casilla

private:
    double escala;
    double avance;

    int medida(int valor) const;   // medida segun la escala
};

//TITULO DE LA TARJETA
// titulo con la raya de tachado que se dibuja de izquierda a derecha
class TituloTarjeta : public EtiquetaRecortada
{
public:
    TituloTarjeta(const QString& texto, QWidget *parent);   // constructor

    void ponerTachado(double nuevo);   // que tanto se ve la raya (0 a 1)

protected:
    void paintEvent(QPaintEvent *event) override;   // dibuja el texto y encima la raya

private:
    double tachado;
};

//TARJETA DE UNA TAREA
// clic en la casilla = completar, clic en el resto = editar, arrastrar = mover
class TarjetaTarea : public QFrame
{
public:
    static const int ALTO_BASE = 123;   // altura a escala 1

    static const char *const TIPO_ARRASTRE;   // dato que lleva al arrastrarse (su ID)

    static int alto(double escala);   // altura segun la escala

    TarjetaTarea(const Tarea& tarea, double escala, double escalaAlto,   // constructor
                 double escalaEspacios, QWidget *parent = nullptr);

    int idTarea() const;   // getter

    std::function<void()> alMandarAPapelera;   // boton de papelera

    std::function<void()> alAbrir;   // clic en la tarjeta (editar)

    std::function<void()> alPresionarCasilla;   // clic en la casilla

    void desvanecer(std::function<void()> alTerminar);   // animacion: desaparece

    void aparecer(bool animarTachado);   // animacion: aparece (y tacha o destacha)

protected:
    void enterEvent(QEnterEvent *event) override;   // se ilumina al pasar el cursor
    void leaveEvent(QEvent *event) override;

    void mousePressEvent(QMouseEvent *event) override;   // clic y arrastre
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int id;   // ID de su tarea
    double escala;
    bool completada;   // ¿esta completada?

    QGraphicsDropShadowEffect *sombra;   // nullptr mientras se anima
    QToolButton *botonPapelera;
    CasillaTarjeta *casilla;
    TituloTarjeta *titulo;

    bool presionada;   // clic presionado (todavia no es arrastre)
    QPoint puntoPresionado;

    void resaltar(bool activa);   // borde y sombra con el cursor encima
    void ponerSombra();

    void arrastrar();   // arrastre a otra columna
    void mostrarComoHueco(bool hueco);   // hueco punteado mientras se arrastra

    void ponerAvance(double avance);   // 0 = sin completar, 1 = completada
};

const char *const TarjetaTarea::TIPO_ARRASTRE = "application/x-todolist-id-tarea";   // nombre del dato que viaja al arrastrar (el ID)


// DISEÑO: FONDO Y LETRA DE TODO EL TABLERO
static const char *ESTILO_FONDO = R"css(
/* Letra de toda la interfaz
   (si no se indica la familia, Qt regresa a la letra del sistema
   cuando el estilo cambia el tamaño o el grosor) */
QWidget {
    /* texto */
    font-family: "Outfit";
}

/* Fondo general: degradado crema */
QWidget#PantallaPrincipal {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0 #FAF3EC, stop:1 #F7EDE4);
}

/* Todos los textos: cafe oscuro y sin fondo */
QLabel {
    /* colores */
    color: #3B1E16;
    background: transparent;
}
)css";

// DISEÑO: FILA SUPERIOR (Mi cuenta, titulo, Exportar y Papelera)
static const char *ESTILO_FILA_SUPERIOR = R"css(
/* Boton de Mi cuenta (icono de usuario) */
#botonCuenta {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
    border-radius: 33px;
}

#botonCuenta:hover {
    /* colores: circulo caramelo muy claro */
    background: rgba(208, 152, 102, 0.12);
}

/* "Haz espacio para tus ideas." */
#tituloPrincipal {
    /* colores */
    color: #33140D;
    /* texto */
    font-size: 54px;
    font-weight: 700;
}

/* Botones con contorno: Exportar tareas y Papelera */
QPushButton[clase="contorno"] {
    /* colores */
    color: #3B1E16;
    background: #FBF4EE;
    /* texto */
    font-size: 25px;
    font-weight: 500;
    /* tamaño y forma */
    border: 2px solid #CDB09B;
    border-radius: 12px;
    padding: 0 16px;
}

QPushButton[clase="contorno"]:hover {
    /* colores */
    background: #FFF8F2;
    border-color: #D09866;
}

QPushButton[clase="contorno"]:pressed {
    /* colores */
    background: #F3E4D7;
}
)css";

// DISEÑO: BOTON "NUEVA TAREA" Y BARRA DE PROGRESO
static const char *ESTILO_NUEVA_TAREA = R"css(
/* Boton "Nueva tarea" */
#botonNuevaTarea {
    /* colores: degradado caramelo y texto blanco */
    color: #FFFFFF;
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #D29A6C, stop:1 #C78D60);
    /* texto */
    font-size: 32px;
    font-weight: 600;
    /* tamaño y forma */
    border: none;
    border-radius: 12px;
}

#botonNuevaTarea:hover {
    /* colores */
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                stop:0 #DAA477, stop:1 #CE9466);
}

#botonNuevaTarea:pressed {
    /* colores */
    background: #BE8457;
}

/* Barra de progreso */
#barraProgreso {
    /* colores */
    background: #EDDCCE;
    /* tamaño y forma */
    border: none;
    border-radius: 12px;
}

#barraProgreso::chunk {
    /* colores: la parte llena */
    background: #CA9264;
    /* tamaño y forma */
    border-radius: 12px;
}

/* "X de Y completadas" */
#textoProgreso {
    /* texto */
    font-size: 27px;
    font-weight: 500;
}
)css";

// DISEÑO: brillo caramelo debajo del boton "Nueva tarea"
static const QColor COLOR_BRILLO_NUEVA_TAREA(200, 140, 95, 70);
static const int DIFUMINADO_BRILLO_NUEVA_TAREA = 18;
static const int BAJADA_BRILLO_NUEVA_TAREA = 4;   // que tan abajo queda

// DISEÑO: COLUMNAS (Pendiente, En proceso y Completado)
static const char *ESTILO_COLUMNAS = R"css(
/* Cada columna */
QFrame[clase="columna"] {
    /* colores */
    background: #F4E7DD;
    /* tamaño y forma */
    border: 1px solid #ECDCCF;
    border-radius: 20px;
}

/* Columna donde se puede soltar la tarjeta que se arrastra */
QFrame[clase="columna"][destino="true"] {
    /* colores */
    background: #F0DCCB;
    /* tamaño y forma: borde punteado */
    border: 2px dashed #CA9264;
}

/* Titulo de la columna */
QLabel[clase="tituloColumna"] {
    /* colores */
    color: #33140D;
    /* texto */
    font-size: 35px;
    font-weight: 700;
}

/* Punto de color de cada columna (estado 0, 1 y 2) */
QLabel[clase="punto"] {
    /* tamaño y forma: circulo */
    border-radius: 12px;
}

QLabel[clase="punto"][estado="0"] {
    /* colores: pendiente */
    background: #CB9466;
}

QLabel[clase="punto"][estado="1"] {
    /* colores: en proceso */
    background: #D38888;
}

QLabel[clase="punto"][estado="2"] {
    /* colores: completado */
    background: #989F79;
}

/* Contador de tareas de la columna */
QLabel[clase="contador"] {
    /* colores */
    background: #EBD8C9;
    /* texto */
    font-size: 26px;
    font-weight: 500;
    /* tamaño y forma */
    border-radius: 21px;
}

/* Area con desplazamiento: transparente para que se vea la columna */
QScrollArea[clase="desplazamiento"],
QWidget[clase="contenedor"] {
    /* colores */
    background: transparent;
}

/* Barra de desplazamiento delgada (solo aparece con mas de 4 tareas) */
QScrollBar:vertical {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    width: 12px;
    margin: 4px 0 4px 5px;
}

QScrollBar::handle:vertical {
    /* colores */
    background: #D2B6A1;
    /* tamaño y forma */
    border-radius: 3px;
    min-height: 40px;
}

QScrollBar::handle:vertical:hover {
    /* colores */
    background: #C9A68C;
}

QScrollBar::add-line:vertical,
QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical,
QScrollBar::sub-page:vertical {
    /* colores */
    background: transparent;
    /* tamaño y forma: sin flechas */
    height: 0;
}
)css";

// DISEÑO: cada columna muestra 4 tarjetas completas (con mas, aparece la barra)
static const int TARJETAS_VISIBLES = 4;

// DISEÑO: TARJETAS DE LAS TAREAS
static const char *ESTILO_TARJETAS = R"css(
/* Tarjeta normal */
#tarjeta {
    /* colores */
    background: #FDF8F3;
    /* tamaño y forma */
    border: 1px solid #E5D3C5;
    border-radius: 12px;
}

/* Al pasar el cursor se ilumina */
#tarjeta[resaltada="true"] {
    /* colores */
    background: #FFFBF7;
    /* tamaño y forma: borde caramelo mas grueso */
    border: 2px solid #D7A37C;
}

/* Mientras se arrastra, en su lugar queda un hueco punteado */
#tarjeta[hueco="true"] {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: 2px dashed #D7A37C;
}

/* La casilla (crema -> verde con palomita) y la raya del titulo
   tachado se dibujan con codigo para poder animarlas (ver abajo). */

/* Titulo de la tarjeta */
#tituloTarjeta {
    /* colores */
    color: #33140D;
    /* texto */
    font-size: 28px;
    font-weight: 600;
}

/* Descripcion y fecha limite */
#descripcionTarjeta,
#fechaTarjeta {
    /* colores */
    color: #5E4339;
    /* texto */
    font-size: 23px;
}

/* Fecha limite vencida: en rojo */
#fechaTarjeta[vencida="true"] {
    /* colores */
    color: #C8414F;
}

/* Boton de la papelera en la tarjeta (aparece al pasar el cursor) */
#botonPapeleraTarjeta {
    /* colores */
    background: transparent;
    /* tamaño y forma */
    border: none;
    border-radius: 8px;
}

#botonPapeleraTarjeta:hover {
    /* colores: rojo muy claro */
    background: rgba(200, 65, 79, 0.12);
}
)css";

// DISEÑO: colores de la casilla (se dibuja con codigo)
static const QColor COLOR_CASILLA_VACIA(0xFC, 0xF6, 0xF1);   // sin completar
static const QColor COLOR_CASILLA_BORDE(0xA8, 0x8A, 0x77);   // borde
static const QColor COLOR_CASILLA_VERDE(0x95, 0x9C, 0x74);   // completada

// DISEÑO: colores de la sombra de la tarjeta
static const QColor COLOR_SOMBRA_TARJETA(150, 105, 75, 35);   // normal (suave)
static const QColor COLOR_SOMBRA_RESALTADA(190, 130, 85, 90);   // cursor encima (marcada)

// DISEÑO: tamaños de la tarjeta (a escala 1)
static const int TAMANO_CASILLA = 36;   // la casilla
static const int TAMANO_PALOMITA = 30;   // la palomita dentro de la casilla
static const double GROSOR_CASILLA = 2.0;   // borde de la casilla
static const double RADIO_CASILLA = 7.0;   // esquinas de la casilla
static const int TAMANO_ESTRELLA = 22;   // estrella de prioritaria
static const int TAMANO_ICONO_PAPELERA = 26;   // icono de basura
static const int TAMANO_BOTON_PAPELERA = 38;   // boton de basura
static const int ESPACIO_TITULO = 8;   // entre titulo, estrella y basura
static const int ESPACIO_TEXTOS = 2;   // entre titulo, descripcion y fecha
static const int BAJADA_CASILLA = 12;   // espacio arriba de la casilla
static const int MARGEN_IZQUIERDO = 28;   // margenes de la tarjeta
static const int MARGEN_ARRIBA = 14;
static const int MARGEN_DERECHO = 24;
static const int MARGEN_ABAJO = 14;
static const int ESPACIO_CASILLA = 30;   // entre la casilla y los textos
static const int BAJADA_SOMBRA = 3;   // que tan abajo queda la sombra
static const int DIFUMINADO_SOMBRA = 16;   // sombra normal
static const int DIFUMINADO_RESALTADA = 26;   // sombra con el cursor encima
static const int MARGEN_CLIC_CASILLA = 8;   // la zona de clic de la casilla es un poco mas grande
static const double OPACIDAD_ARRASTRE = 0.92;   // foto que sigue al cursor al arrastrar

// DISEÑO: RESUMEN DE ABAJO ("X tareas · Y completadas")
static const char *ESTILO_RESUMEN = R"css(
#resumen {
    /* colores */
    color: #6B5248;
    /* texto */
    font-size: 26px;
}
)css";

// DISEÑO: VELO (sombreado cuando hay un panel abierto)
static const char *ESTILO_VELO = "#velo { background: rgba(45, 22, 15, 48); }";   // cafe con transparencia

// DISEÑO: MEDIDAS DEL TABLERO
static const int ANCHO_TABLERO = 1400;   // tamaño a escala 1 (si la ventana es mas chica, todo se achica)
static const int ALTO_TABLERO = 943;
static const double ESCALA_MINIMA = 0.45;   // lo mas que se puede achicar

//Hoja de estilo completa (en 3 partes para escalarlas distinto)
static QString estiloEncabezado()   // fondo, fila superior y "Nueva tarea"
{
    return QString(ESTILO_FONDO) + ESTILO_FILA_SUPERIOR + ESTILO_NUEVA_TAREA;
}

static QString estiloColumnas()   // columnas y tarjetas
{
    return QString(ESTILO_COLUMNAS) + ESTILO_TARJETAS;
}

static QString estiloResumen()   // resumen de abajo
{
    return QString(ESTILO_RESUMEN);
}

//Diseño del tablero
void PantallaPrincipal::aplicarDiseno()
{
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo

    setStyleSheet(estiloEncabezado() + estiloColumnas() + estiloResumen());   // colores, textos y tamaños

    // las areas con desplazamiento no pintan fondo propio
    QScrollArea *areas[] = {
        ui->desplazamientoPendiente,
        ui->desplazamientoEnProceso,
        ui->desplazamientoCompletado
    };

    for (QScrollArea *area : areas)
    {
        area->viewport()->setAutoFillBackground(false);
        area->widget()->setAutoFillBackground(false);
    }

    // brillo caramelo debajo del boton "Nueva tarea" (no se puede poner con la hoja de estilo)
    auto *brillo = new QGraphicsDropShadowEffect(this);
    brillo->setColor(COLOR_BRILLO_NUEVA_TAREA);
    brillo->setBlurRadius(DIFUMINADO_BRILLO_NUEVA_TAREA);
    brillo->setOffset(0, BAJADA_BRILLO_NUEVA_TAREA);
    ui->botonNuevaTarea->setGraphicsEffect(brillo);
}

//Diseño del velo
Velo::Velo(QWidget *parent) : QWidget(parent)
{
    setObjectName("velo");
    setAttribute(Qt::WA_StyledBackground, true);   // para que se pinte el fondo del estilo
    setStyleSheet(ESTILO_VELO);   // color del sombreado
}

//Diseño de la casilla
// constructor
CasillaTarjeta::CasillaTarjeta(double escala, QWidget *parent)
    : QWidget(parent), escala(escala), avance(0.0)
{
    setObjectName("casilla");
    setFixedSize(medida(TAMANO_CASILLA), medida(TAMANO_CASILLA));   // tamaño de la casilla
    setCursor(Qt::PointingHandCursor);
}

// medida segun la escala
int CasillaTarjeta::medida(int valor) const
{
    return qMax(1, qRound(valor * escala));
}

// deja un numero entre 0 y 1
static double entre0y1(double valor)
{
    return qBound(0.0, valor, 1.0);
}

// mezcla dos colores (para que la casilla se vaya poniendo verde)
static QColor mezclar(const QColor& de, const QColor& a, double avance)
{
    return QColor::fromRgbF(
        de.redF() + (a.redF() - de.redF()) * avance,
        de.greenF() + (a.greenF() - de.greenF()) * avance,
        de.blueF() + (a.blueF() - de.blueF()) * avance
    );
}

// dibuja la casilla (cuadro redondeado + palomita)
void CasillaTarjeta::paintEvent(QPaintEvent *)
{
    QPainter pintor(this);
    pintor.setRenderHint(QPainter::Antialiasing);

    double grosor = qMax(1.0, GROSOR_CASILLA * escala);
    double radio = RADIO_CASILLA * escala;
    QRectF caja = QRectF(rect()).adjusted(grosor / 2, grosor / 2, -grosor / 2, -grosor / 2);

    pintor.setBrush(mezclar(COLOR_CASILLA_VACIA, COLOR_CASILLA_VERDE, avance));   // relleno: de crema a verde

    QColor borde = COLOR_CASILLA_BORDE;
    borde.setAlphaF(1.0 - avance);
    pintor.setPen(QPen(borde, grosor));

    pintor.drawRoundedRect(caja, radio, radio);   // cuadro con esquinas redondeadas

    if (avance > 0.0)
    {
        int lado = medida(TAMANO_PALOMITA);
        double tam = lado * (0.6 + 0.4 * avance);
        QRectF zona(0, 0, tam, tam);
        zona.moveCenter(QRectF(rect()).center());

        pintor.setOpacity(avance);
        QIcon(":/iconos/palomita.svg").paint(&pintor, zona.toAlignedRect());   // palomita
    }
}

//Diseño del titulo de la tarjeta
// constructor
TituloTarjeta::TituloTarjeta(const QString& texto, QWidget *parent)
    : EtiquetaRecortada(texto, parent), tachado(0.0)
{
    setObjectName("tituloTarjeta");
}

// dibuja el texto y encima la raya del tachado
void TituloTarjeta::paintEvent(QPaintEvent *event)
{
    EtiquetaRecortada::paintEvent(event);

    if (tachado <= 0.0 || text().isEmpty())
    {
        return;
    }

    QFontMetricsF medidas(font());
    QRectF zona = contentsRect();

    double arriba = zona.top() + (zona.height() - medidas.height()) / 2;
    double y = arriba + medidas.ascent() - medidas.strikeOutPos();
    double ancho = qMin(medidas.horizontalAdvance(text()), zona.width());

    QPainter pintor(this);
    pintor.setRenderHint(QPainter::Antialiasing);
    pintor.setPen(QPen(palette().color(foregroundRole()),
                       qMax(1.5, medidas.lineWidth()), Qt::SolidLine, Qt::RoundCap));
    pintor.drawLine(QPointF(zona.left(), y), QPointF(zona.left() + ancho * tachado, y));   // la raya del tachado
}

//Diseño de la tarjeta
// altura de la tarjeta segun la escala
int TarjetaTarea::alto(double escala)
{
    return qRound(ALTO_BASE * escala);
}

// constructor: arma la tarjeta con codigo (no tiene .ui)
TarjetaTarea::TarjetaTarea(const Tarea& tarea, double escala, double escalaAlto,
                           double escalaEspacios, QWidget *parent)
    : QFrame(parent), id(tarea.obtenerId()), escala(escala),   // INTERFAZ
      completada(tarea.obtenerEstado() == Estado::COMPLETADO),   // INTERFAZ
      sombra(nullptr), presionada(false)
{
    // convierte medidas a la escala actual
    auto medida = [escala](int valor)
    {
        return qMax(1, qRound(valor * escala));
    };

    auto espacio = [escalaEspacios](int valor)
    {
        return qMax(1, qRound(valor * escalaEspacios));
    };

    setObjectName("tarjeta");   // nombre que usa ESTILO_TARJETAS
    setFixedHeight(alto(escalaAlto));   // todas miden lo mismo
    setCursor(Qt::PointingHandCursor);

    casilla = new CasillaTarjeta(escala, this);   // casilla

    titulo = new TituloTarjeta(QString::fromStdString(tarea.obtenerTitulo()), this);   // INTERFAZ: titulo

    auto *filaTitulo = new QHBoxLayout();
    filaTitulo->setSpacing(medida(ESPACIO_TITULO));
    filaTitulo->addWidget(titulo, 1);

    // estrella si es prioritaria
    if (tarea.esPrioritaria())   // INTERFAZ
    {
        auto *estrella = new QLabel(this);
        estrella->setPixmap(QIcon(":/iconos/estrella.svg").pixmap(medida(TAMANO_ESTRELLA), medida(TAMANO_ESTRELLA)));
        filaTitulo->addWidget(estrella);
    }

    // boton de papelera (solo se ve al pasar el cursor)
    botonPapelera = new QToolButton(this);
    botonPapelera->setObjectName("botonPapeleraTarjeta");
    botonPapelera->setIcon(QIcon(":/iconos/papelera_tarjeta.svg"));
    botonPapelera->setIconSize(QSize(medida(TAMANO_ICONO_PAPELERA), medida(TAMANO_ICONO_PAPELERA)));
    botonPapelera->setFixedSize(medida(TAMANO_BOTON_PAPELERA), medida(TAMANO_BOTON_PAPELERA));
    botonPapelera->setCursor(Qt::PointingHandCursor);
    botonPapelera->setToolTip("Mandar a la papelera");

    // ocupa su lugar aunque este oculto (el titulo no se mueve)
    QSizePolicy politica = botonPapelera->sizePolicy();
    politica.setRetainSizeWhenHidden(true);
    botonPapelera->setSizePolicy(politica);
    botonPapelera->hide();

    filaTitulo->addWidget(botonPapelera, 0, Qt::AlignTop);

    // clic en la papelera: avisa a la pantalla principal
    connect(botonPapelera, &QToolButton::clicked, this, [this]()
    {
        if (alMandarAPapelera)
        {
            alMandarAPapelera();
        }
    });

    auto *descripcion = new EtiquetaRecortada(   // descripcion
        QString::fromStdString(tarea.obtenerDescripcion()), this   // INTERFAZ
    );
    descripcion->setObjectName("descripcionTarjeta");

    auto *filaFecha = new QHBoxLayout();
    filaFecha->setSpacing(0);

    // fecha limite (en rojo si ya vencio) o "Sin fecha limite"
    if (tarea.tieneFechaLimite())   // INTERFAZ
    {
        auto *prefijo = new QLabel("Fecha límite: ", this);
        prefijo->setObjectName("fechaTarjeta");

        auto *valor = new EtiquetaRecortada(
            QString::fromStdString(tarea.textoFechaLimite()), this   // INTERFAZ
        );
        valor->setObjectName("fechaTarjeta");
        valor->setProperty("vencida", tarea.seVeVencida());   // INTERFAZ

        filaFecha->addWidget(prefijo);
        filaFecha->addWidget(valor, 1);
    }
    else
    {
        auto *sinFecha = new EtiquetaRecortada("Sin fecha límite", this);
        sinFecha->setObjectName("fechaTarjeta");
        filaFecha->addWidget(sinFecha, 1);
    }

    // acomodo: casilla a la izquierda, textos a la derecha
    auto *textos = new QVBoxLayout();
    textos->setSpacing(medida(ESPACIO_TEXTOS));
    textos->addLayout(filaTitulo);
    textos->addWidget(descripcion);
    textos->addLayout(filaFecha);

    auto *columnaCasilla = new QVBoxLayout();
    columnaCasilla->setContentsMargins(0, medida(BAJADA_CASILLA), 0, 0);
    columnaCasilla->addWidget(casilla);
    columnaCasilla->addStretch();

    auto *fila = new QHBoxLayout(this);
    fila->setContentsMargins(espacio(MARGEN_IZQUIERDO), medida(MARGEN_ARRIBA),
                             espacio(MARGEN_DERECHO), medida(MARGEN_ABAJO));
    fila->setSpacing(espacio(ESPACIO_CASILLA));
    fila->addLayout(columnaCasilla);
    fila->addLayout(textos, 1);

    ponerAvance(completada ? 1.0 : 0.0);   // completada = casilla verde y titulo tachado

    // globito con toda la tarea al pasar el cursor (sus colores estan en main.cpp)
    QString textoDescripcion = QString::fromStdString(tarea.obtenerDescripcion()).trimmed();   // INTERFAZ
    QString detalle =
        "<b>" + QString::fromStdString(tarea.obtenerTitulo()).toHtmlEscaped() + "</b>"   // INTERFAZ
        + "<br><br><b>Descripción:</b> "
        + (textoDescripcion.isEmpty() ? QString("Sin descripción")
                                      : textoDescripcion.toHtmlEscaped().replace("\n", "<br>"))
        + "<br><b>Fecha de creación:</b> "
        + QString::fromStdString(tarea.obtenerFechaCreacion());   // INTERFAZ

    if (tarea.tieneFechaLimite())   // INTERFAZ
    {
        detalle += "<br><b>Fecha límite:</b> "
                   + QString::fromStdString(tarea.textoFechaLimite());   // INTERFAZ
    }

    detalle += "<br><b>Prioridad:</b> ";
    detalle += tarea.esPrioritaria() ? "Prioritaria" : "No prioritaria";   // INTERFAZ

    setToolTip(detalle);   // el mismo globito en la tarjeta y en sus textos
    for (QLabel *etiqueta : findChildren<QLabel*>())
    {
        etiqueta->setToolTip(detalle);
    }

    ponerSombra();   // sombra suave debajo
}

// sombra debajo de la tarjeta
void TarjetaTarea::ponerSombra()
{
    sombra = new QGraphicsDropShadowEffect(this);
    sombra->setOffset(0, qMax(1, qRound(BAJADA_SOMBRA * escala)));
    setGraphicsEffect(sombra);

    resaltar(underMouse());
}


// 2. ANIMACIONES

// DISEÑO: duracion de las animaciones (milisegundos)
static const int DURACION_PANEL = 260;   // los paneles entran o salen
static const int DURACION_DESVANECER = 200;   // la tarjeta desaparece
static const int DURACION_APARECER = 220;   // la tarjeta aparece
static const int DURACION_TACHADO = 650;   // se tacha el titulo
static const int ESPERA_TACHADO = 120;   // espera antes de tachar

// ANIMACION: PANELES QUE ENTRAN O SALEN DESLIZANDOSE
// (Mi cuenta entra por la izquierda; Nueva tarea por la derecha)
void PantallaPrincipal::deslizar(QWidget *widget, QPoint desde, QPoint hasta,
                                 QEasingCurve::Type curva, std::function<void()> alTerminar)
{
    auto *animacion = new QPropertyAnimation(widget, "pos", this);
    animacion->setDuration(DURACION_PANEL);
    animacion->setStartValue(desde);
    animacion->setEndValue(hasta);
    animacion->setEasingCurve(curva);

    // al terminar (por ejemplo, esconder el panel)
    if (alTerminar)
    {
        connect(animacion, &QPropertyAnimation::finished, this, alTerminar);
    }

    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

// ANIMACION: AL PASAR EL CURSOR POR UNA TARJETA
// entra el cursor: se resalta
void TarjetaTarea::enterEvent(QEnterEvent *event)
{
    QFrame::enterEvent(event);
    resaltar(true);
}

// sale el cursor: deja de resaltarse
void TarjetaTarea::leaveEvent(QEvent *event)
{
    QFrame::leaveEvent(event);
    resaltar(false);
}

// borde caramelo, sombra mas marcada y aparece el boton de papelera
void TarjetaTarea::resaltar(bool activa)
{
    bool hueco = property("hueco").toBool();

    if (hueco)
    {
        activa = false;
    }

    setProperty("resaltada", activa);   // ESTILO_TARJETAS: #tarjeta[resaltada="true"]
    botonPapelera->setVisible(activa);   // aparece el boton de papelera

    repintar(this);

    if (!sombra)
    {
        return;
    }

    if (hueco)
    {
        sombra->setColor(Qt::transparent);
    }
    else if (activa)
    {
        sombra->setColor(COLOR_SOMBRA_RESALTADA);   // sombra marcada (cursor encima)
        sombra->setBlurRadius(DIFUMINADO_RESALTADA * escala);
    }
    else
    {
        sombra->setColor(COLOR_SOMBRA_TARJETA);   // sombra suave (normal)
        sombra->setBlurRadius(DIFUMINADO_SOMBRA * escala);
    }
}

// ANIMACION: CASILLA VERDE Y TITULO TACHADO
// cambia que tan completada se ve la casilla
void CasillaTarjeta::ponerAvance(double nuevo)
{
    avance = entre0y1(nuevo);
    setToolTip(avance >= 0.5 ? "Desmarcar (regresa a En proceso)"
                             : "Marcar como completada");
    update();
}

// cambia que tanto se ve la raya (0 a 1)
void TituloTarjeta::ponerTachado(double nuevo)
{
    tachado = entre0y1(nuevo);
    update();
}

// casilla y tachado al mismo tiempo
void TarjetaTarea::ponerAvance(double avance)
{
    casilla->ponerAvance(avance);
    titulo->ponerTachado(avance);
}

// ANIMACION: LA TARJETA SE DESVANECE (antes de pasar a otra columna)
void TarjetaTarea::desvanecer(std::function<void()> alTerminar)
{
    auto *opacidad = new QGraphicsOpacityEffect(this);   // efecto de transparencia (en lugar de la sombra)
    sombra = nullptr;
    setGraphicsEffect(opacidad);

    setAttribute(Qt::WA_TransparentForMouseEvents, true);   // mientras se desvanece no responde al mouse

    // animacion de 1 (se ve) a 0 (invisible)
    auto *animacion = new QVariantAnimation(this);
    animacion->setDuration(DURACION_DESVANECER);
    animacion->setStartValue(1.0);
    animacion->setEndValue(0.0);
    animacion->setEasingCurve(QEasingCurve::InCubic);

    connect(animacion, &QVariantAnimation::valueChanged, opacidad, [opacidad](const QVariant& valor)
    {
        opacidad->setOpacity(valor.toDouble());
    });

    // al terminar se avisa para moverla de columna
    connect(animacion, &QVariantAnimation::finished, this, [alTerminar]()
    {
        if (alTerminar)
        {
            alTerminar();
        }
    });

    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

// ANIMACION: LA TARJETA APARECE EN SU COLUMNA NUEVA (y se tacha o destacha)
void TarjetaTarea::aparecer(bool animarTachado)
{
    auto *opacidad = new QGraphicsOpacityEffect(this);
    opacidad->setOpacity(0.0);
    sombra = nullptr;
    setGraphicsEffect(opacidad);

    // animacion de 0 (invisible) a 1 (se ve)
    auto *entrada = new QVariantAnimation(this);
    entrada->setDuration(DURACION_APARECER);
    entrada->setStartValue(0.0);
    entrada->setEndValue(1.0);
    entrada->setEasingCurve(QEasingCurve::OutCubic);

    connect(entrada, &QVariantAnimation::valueChanged, opacidad, [opacidad](const QVariant& valor)
    {
        opacidad->setOpacity(valor.toDouble());
    });

    // al terminar se le regresa la sombra
    connect(entrada, &QVariantAnimation::finished, this, [this]()
    {
        QTimer::singleShot(0, this, [this]() { ponerSombra(); });
    });

    entrada->start(QAbstractAnimation::DeleteWhenStopped);

    if (!animarTachado)
    {
        return;
    }

    // casilla y tachado
    bool seCompleto = completada;
    ponerAvance(seCompleto ? 0.0 : 1.0);

    auto *cambio = new QVariantAnimation(this);
    cambio->setDuration(DURACION_TACHADO);
    cambio->setStartValue(0.0);
    cambio->setEndValue(1.0);

    connect(cambio, &QVariantAnimation::valueChanged, this, [this, seCompleto](const QVariant& valor)
    {
        double t = valor.toDouble();
        QEasingCurve curva(QEasingCurve::OutCubic);

        // completar: primero se pone verde la casilla y luego se tacha
        if (seCompleto)
        {
            casilla->ponerAvance(curva.valueForProgress(entre0y1(t / 0.45)));
            titulo->ponerTachado(curva.valueForProgress(entre0y1((t - 0.25) / 0.75)));
        }
        // destachar: primero se quita la raya y luego el verde
        else
        {
            titulo->ponerTachado(1.0 - curva.valueForProgress(entre0y1(t / 0.6)));
            casilla->ponerAvance(1.0 - curva.valueForProgress(entre0y1((t - 0.4) / 0.6)));
        }
    });

    // empieza un poquito despues
    QTimer::singleShot(ESPERA_TACHADO, cambio, [cambio]()
    {
        cambio->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

// ANIMACION: ARRASTRAR UNA TARJETA
// en el lugar de la tarjeta queda un hueco punteado (#tarjeta[hueco="true"])
void TarjetaTarea::mostrarComoHueco(bool hueco)
{
    setProperty("hueco", hueco);

    for (QWidget *hijo : findChildren<QWidget*>(Qt::FindDirectChildrenOnly))
    {
        if (hijo != botonPapelera)
        {
            hijo->setVisible(!hueco);
        }
    }

    resaltar(!hueco && underMouse());
}

// ilumina la columna donde se va a soltar (QFrame[clase="columna"][destino="true"])
void PantallaPrincipal::marcarDestino(QObject *columna, bool activo)
{
    auto *widget = qobject_cast<QWidget*>(columna);
    if (!widget)
    {
        return;
    }

    widget->setProperty("destino", activo);
    repintar(widget);
    widget->update();
}


// 3. CONEXIONES (que pasa al dar clic en cada boton)

// constructor: arma el tablero
PantallaPrincipal::PantallaPrincipal(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::PantallaPrincipal), gestor(gestor),   // INTERFAZ
      idAnimar(-1), animarTachado(false),   // animaciones
      velo(nullptr), cuenta(nullptr), panel(nullptr), papelera(nullptr), exportador(nullptr),   // paneles
      cuentaAbierta(false),   // Mi cuenta
      panelAbierto(false), idEditando(-1),   // Nueva tarea
      papeleraAbierta(false),   // Papelera
      exportarAbierto(false),   // Exportar
      escala(1.0), escalaColumnas(1.0), escalaAlto(1.0), escalaVertical(1.0)   // tamaño
{
    ui->setupUi(this);   // crea lo que esta acomodado en pantallaprincipal.ui

    aplicarDiseno();   // 1. DISEÑO

    guardarMedidasBase();   // tamaños originales (antes de crear los paneles)

    crearPaneles();   // velo, Mi cuenta, Nueva tarea, Papelera y Exportar

    conectarBotones();   // 3. CONEXIONES

    refrescar();   // dibuja el tablero por primera vez
}

// destructor
PantallaPrincipal::~PantallaPrincipal()
{
    delete ui;
}

// crea el velo y los paneles (empiezan escondidos)
void PantallaPrincipal::crearPaneles()
{
    velo = new Velo(this);   // sombreado
    velo->hide();

    cuenta = new PanelMiCuenta(this);   // carpeta "Mi cuenta"
    cuenta->hide();

    panel = new PanelAnadirTarea(this);   // carpeta "Añadir tarea"
    panel->hide();

    papelera = new PanelPapelera(gestor, this);   // INTERFAZ: carpeta "Papelera"
    papelera->hide();

    exportador = new PanelExportar(gestor, this);   // INTERFAZ: carpeta "Exportacion"
    exportador->hide();
}

void PantallaPrincipal::conectarBotones()
{
    //COLUMNAS: aceptan que les suelten tarjetas
    QWidget *columnas[] = {
        ui->columnaPendiente,
        ui->columnaEnProceso,
        ui->columnaCompletado
    };

    for (QWidget *columna : columnas)
    {
        columna->setAcceptDrops(true);   // acepta que le suelten tarjetas
        columna->installEventFilter(this);   // eventFilter recibe el arrastre
    }

    //VELO: al dar clic cierra lo que este abierto
    static_cast<Velo*>(velo)->alHacerClic = [this]()
    {
        if (cuentaAbierta)
        {
            cerrarCuenta();
        }
        else if (papeleraAbierta)
        {
            cerrarPapelera();
        }
        else if (exportarAbierto)
        {
            cerrarExportar();
        }
        else
        {
            pedirCerrarPanel();
        }
    };

    //BOTON MI CUENTA
    connect(ui->botonCuenta, &QPushButton::clicked, this, [this]() { abrirCuenta(); });
    connect(cuenta, &PanelMiCuenta::cerrarPedido, this, [this]() { cerrarCuenta(); });

    // "Cerrar sesion": se quita el panel y se avisa a main.cpp
    connect(cuenta, &PanelMiCuenta::cerrarSesionPedido, this, [this]()
    {
        cerrarCuenta(false);

        if (alCerrarSesion)
        {
            alCerrarSesion();
        }
    });

    //BOTON NUEVA TAREA
    connect(ui->botonNuevaTarea, &QPushButton::clicked, this, [this]() { abrirPanel(); });   // abre el panel vacio
    connect(panel, &PanelAnadirTarea::cerrarPedido, this, [this]() { pedirCerrarPanel(); });
    connect(panel, &PanelAnadirTarea::guardarPedido, this, [this]() { guardarTarea(); });   // "Guardar"

    //BOTON PAPELERA
    connect(ui->botonPapelera, &QPushButton::clicked, this, [this]() { abrirPapelera(); });
    connect(papelera, &PanelPapelera::cerrarPedido, this, [this]() { cerrarPapelera(); });
    connect(papelera, &PanelPapelera::tareasCambiadas, this, [this]() { refrescar(); });   // al recuperar o eliminar se redibuja el tablero

    //BOTON EXPORTAR
    connect(ui->botonExportar, &QPushButton::clicked, this, [this]() { abrirExportar(); });
    connect(exportador, &PanelExportar::cerrarPedido, this, [this]() { cerrarExportar(); });
}

//CLIC SOBRE EL VELO
void Velo::mousePressEvent(QMouseEvent *event)
{
    event->accept();

    if (alHacerClic)
    {
        alHacerClic();
    }
}

//CLIC Y ARRASTRE DE UNA TARJETA

// se presiona el clic: se guarda donde
void TarjetaTarea::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        presionada = true;
        puntoPresionado = event->position().toPoint();
        event->accept();
        return;
    }

    QFrame::mousePressEvent(event);
}

// si se mueve con el clic presionado, empieza el arrastre
void TarjetaTarea::mouseMoveEvent(QMouseEvent *event)
{
    if (presionada && (event->buttons() & Qt::LeftButton))
    {
        QPoint recorrido = event->position().toPoint() - puntoPresionado;

        if (recorrido.manhattanLength() >= QApplication::startDragDistance())
        {
            presionada = false;
            arrastrar();
        }
        return;
    }

    QFrame::mouseMoveEvent(event);
}

// se suelta el clic: casilla = completar, resto = editar
void TarjetaTarea::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && presionada)
    {
        presionada = false;
        QPoint punto = event->position().toPoint();

        if (rect().contains(punto))
        {
            int margen = qRound(MARGEN_CLIC_CASILLA * escala);   // la zona de la casilla es un poco mas grande
            QRect zonaCasilla = casilla->geometry().adjusted(-margen, -margen, margen, margen);

            if (zonaCasilla.contains(punto))
            {
                if (alPresionarCasilla)
                {
                    alPresionarCasilla();
                }
            }
            else if (alAbrir)
            {
                alAbrir();
            }
        }
        return;
    }

    QFrame::mouseReleaseEvent(event);
}

// arrastra la tarjeta a otra columna
void TarjetaTarea::arrastrar()
{
    // DISEÑO: foto de la tarjeta que sigue al cursor
    qreal densidad = devicePixelRatioF();

    QPixmap imagen(size() * densidad);
    imagen.setDevicePixelRatio(densidad);
    imagen.fill(Qt::transparent);
    render(&imagen, QPoint(), QRegion(), QWidget::DrawChildren);

    QPixmap translucida(imagen.size());
    translucida.setDevicePixelRatio(densidad);
    translucida.fill(Qt::transparent);
    {
        QPainter pintor(&translucida);
        pintor.setOpacity(OPACIDAD_ARRASTRE);   // un poco transparente
        pintor.drawPixmap(0, 0, imagen);
    }

    // el dato que viaja es el ID de la tarea
    auto *datos = new QMimeData();
    datos->setData(TIPO_ARRASTRE, QByteArray::number(id));

    auto *arrastre = new QDrag(this);   // el arrastre
    arrastre->setMimeData(datos);
    arrastre->setPixmap(translucida);
    arrastre->setHotSpot(puntoPresionado);

    mostrarComoHueco(true);   // en su lugar queda un hueco punteado

    QPointer<TarjetaTarea> yo(this);
    Qt::DropAction resultado = arrastre->exec(Qt::MoveAction);   // espera hasta que se suelta

    if (!yo)
    {
        return;
    }

    // si se solto fuera de otra columna, regresa a como estaba
    if (resultado != Qt::MoveAction)
    {
        mostrarComoHueco(false);
    }
}

// getter: ID de la tarea
int TarjetaTarea::idTarea() const
{
    return id;
}


// 4. FUNCIONES DE CADA BOTON

// TABLERO (columnas, contadores y progreso)

// redibuja columnas, contadores, progreso y resumen (despues de cada cambio)
void PantallaPrincipal::refrescar()
{
    const ListaTareas& lista = gestor.obtenerLista();   // INTERFAZ

    llenarColumna(ui->listaPendiente, ui->contadorPendiente, Estado::PENDIENTE);
    llenarColumna(ui->listaEnProceso, ui->contadorEnProceso, Estado::EN_PROCESO);
    llenarColumna(ui->listaCompletado, ui->contadorCompletado, Estado::COMPLETADO);

    ui->barraProgreso->setValue(lista.porcentajeProgreso());   // barra de progreso

    // "X de Y completadas"
    ui->textoProgreso->setText(
        QString("%1 de %2 completadas")
            .arg(lista.cantidadCompletadas())
            .arg(lista.cantidad())
    );

    ui->resumen->setText(QString::fromStdString(lista.textoResumen()));   // "X tareas · Y completadas"
}

// pone una tarjeta por cada tarea de ese estado
void PantallaPrincipal::llenarColumna(QVBoxLayout *lista, QLabel *contador, Estado estado)
{
    // borra las tarjetas anteriores (el ultimo elemento es el espaciador del .ui)
    while (lista->count() > 1)
    {
        QLayoutItem *item = lista->takeAt(0);

        if (QWidget *tarjeta = item->widget())
        {
            tarjeta->hide();
            tarjeta->deleteLater();
        }

        delete item;
    }

    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerPorEstado(estado);   // INTERFAZ

    for (size_t i = 0; i < tareas.size(); i++)
    {
        // crea la tarjeta (su diseño esta arriba, en "TARJETAS DE LAS TAREAS")
        auto *tarjeta = new TarjetaTarea(*tareas[i], escalaColumnas, escalaAlto, escala,
                                         lista->parentWidget());
        lista->insertWidget(static_cast<int>(i), tarjeta);

        int id = tareas[i]->obtenerId();   // INTERFAZ
        tarjeta->alMandarAPapelera = [this, id]() { mandarAPapelera(id); };   // boton de papelera
        tarjeta->alAbrir = [this, id]() { abrirPanel(id); };   // clic: editar
        tarjeta->alPresionarCasilla = [this, id]() { presionarCasilla(id); };   // casilla: completar

        // la tarjeta que se acaba de mover aparece con animacion
        if (id == idAnimar)
        {
            tarjeta->aparecer(animarTachado);

            if (auto *area = qobject_cast<QScrollArea*>(
                    lista->parentWidget()->parentWidget()->parentWidget()))
            {
                QPointer<TarjetaTarea> guardada(tarjeta);
                QTimer::singleShot(0, area, [area, guardada]()
                {
                    if (guardada)
                    {
                        area->ensureWidgetVisible(guardada, 0, 0);
                    }
                });
            }
        }
    }

    contador->setText(QString::number(tareas.size()));   // contador de la columna (cuenta todas, aunque no se vean)
}

//CASILLA DE LA TARJETA (mover de columna)

// casilla: sin completar -> Completado; completada -> En proceso
void PantallaPrincipal::presionarCasilla(int id)
{
    const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ
    if (!tarea)
    {
        return;
    }

    Estado nuevoEstado = Estado::COMPLETADO;
    if (tarea->obtenerEstado() == Estado::COMPLETADO)   // INTERFAZ
    {
        nuevoEstado = Estado::EN_PROCESO;
    }

    // busca la tarjeta para desvanecerla antes de moverla
    // (las tarjetas no tienen Q_OBJECT: se buscan como QFrame)
    for (QFrame *marco : findChildren<QFrame*>("tarjeta"))
    {
        auto *tarjeta = dynamic_cast<TarjetaTarea*>(marco);

        if (tarjeta && tarjeta->idTarea() == id && tarjeta->isVisible())
        {
            tarjeta->desvanecer([this, id, nuevoEstado]()
            {
                cambiarEstado(id, nuevoEstado);
            });
            return;
        }
    }

    cambiarEstado(id, nuevoEstado);
}

// mueve la tarea de columna (con GestorTareas) y anima su tarjeta
void PantallaPrincipal::cambiarEstado(int id, Estado nuevoEstado)
{
    const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ
    if (!tarea)
    {
        return;
    }

    Estado anterior = tarea->obtenerEstado();   // INTERFAZ

    if (!gestor.mover(id, nuevoEstado))   // INTERFAZ: no se pudo: se queda donde estaba
    {
        refrescar();
        avisar(this, "Mover tarea", "No se pudo mover la tarea. Inténtalo de nuevo");
        return;
    }

    bool estabaCompletada = (anterior == Estado::COMPLETADO);
    bool quedaCompletada = (nuevoEstado == Estado::COMPLETADO);

    idAnimar = (anterior != nuevoEstado) ? id : -1;   // la tarjeta que se va a animar
    animarTachado = (estabaCompletada != quedaCompletada);   // ¿hay que tachar o destachar?

    refrescar();

    idAnimar = -1;
}

//ARRASTRAR TARJETAS ENTRE COLUMNAS

// que estado es cada columna
bool PantallaPrincipal::estadoDeColumna(QObject *columna, Estado& estado) const
{
    if (columna == ui->columnaPendiente)
    {
        estado = Estado::PENDIENTE;
        return true;
    }

    if (columna == ui->columnaEnProceso)
    {
        estado = Estado::EN_PROCESO;
        return true;
    }

    if (columna == ui->columnaCompletado)
    {
        estado = Estado::COMPLETADO;
        return true;
    }

    return false;
}

// recibe el arrastre sobre las columnas
bool PantallaPrincipal::eventFilter(QObject *objeto, QEvent *evento)
{
    Estado estadoColumna;

    if (!estadoDeColumna(objeto, estadoColumna))
    {
        return QWidget::eventFilter(objeto, evento);
    }

    switch (evento->type())
    {
    // la tarjeta entra o se mueve sobre la columna
    case QEvent::DragEnter:
    case QEvent::DragMove:
    {
        auto *arrastre = static_cast<QDragMoveEvent*>(evento);
        const QMimeData *datos = arrastre->mimeData();

        bool sePuede = false;

        if (datos->hasFormat(TarjetaTarea::TIPO_ARRASTRE))
        {
            int id = datos->data(TarjetaTarea::TIPO_ARRASTRE).toInt();
            const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ

            sePuede = tarea && tarea->obtenerEstado() != estadoColumna;   // INTERFAZ: solo si es de otra columna
        }

        if (sePuede)
        {
            arrastre->setDropAction(Qt::MoveAction);
            arrastre->accept();
        }
        else
        {
            arrastre->ignore();
        }

        if (evento->type() == QEvent::DragEnter)
        {
            marcarDestino(objeto, sePuede);
        }
        return true;
    }

    // la tarjeta sale de la columna: se apaga
    case QEvent::DragLeave:
        marcarDestino(objeto, false);
        return true;

    // se suelta la tarjeta: se mueve a esta columna
    case QEvent::Drop:
    {
        auto *soltar = static_cast<QDropEvent*>(evento);
        marcarDestino(objeto, false);

        int id = soltar->mimeData()->data(TarjetaTarea::TIPO_ARRASTRE).toInt();
        const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ

        if (!tarea || tarea->obtenerEstado() == estadoColumna)   // INTERFAZ
        {
            soltar->ignore();
            return true;
        }

        soltar->setDropAction(Qt::MoveAction);
        soltar->accept();

        // se mueve justo despues de soltar
        QTimer::singleShot(0, this, [this, id, estadoColumna]()
        {
            cambiarEstado(id, estadoColumna);
        });
        return true;
    }

    default:
        break;
    }

    return QWidget::eventFilter(objeto, evento);
}

//ICONO DE BASURA DE LA TARJETA

void PantallaPrincipal::mandarAPapelera(int id)
{
    if (!gestor.mandarAPapelera(id))   // INTERFAZ
    {
        avisar(this, "Papelera", "No se pudo mandar la tarea a la papelera. Inténtalo de nuevo");
        return;
    }

    refrescar();
}

// BOTON MI CUENTA  ->  carpeta "Mi cuenta"

// datos del usuario para "Mi cuenta" y "Exportar"
void PantallaPrincipal::ponerUsuario(const Usuario& usuario)
{
    cuenta->mostrar(usuario);

    exportador->ponerUsuario(QString::fromStdString(usuario.obtenerNombre()));   // INTERFAZ
}

// abre "Mi cuenta"
void PantallaPrincipal::abrirCuenta()
{
    if (cuentaAbierta || panelAbierto || papeleraAbierta || exportarAbierto)
    {
        return;
    }

    cuentaAbierta = true;

    escalar(calcularEscala());
    acomodarCuenta();

    velo->show();
    velo->raise();
    cuenta->show();
    cuenta->raise();
    cuenta->setFocus();

    // entra desde la izquierda
    deslizar(cuenta, QPoint(-PanelMiCuenta::ANCHO, 0), QPoint(0, 0), QEasingCurve::OutCubic);
}

// cierra "Mi cuenta"
void PantallaPrincipal::cerrarCuenta(bool animar)
{
    if (!cuentaAbierta)
    {
        return;
    }

    cuentaAbierta = false;
    velo->hide();
    escalar(calcularEscala());

    if (!animar)
    {
        cuenta->hide();
        return;
    }

    // sale hacia la izquierda
    deslizar(cuenta, cuenta->pos(), QPoint(-PanelMiCuenta::ANCHO, 0), QEasingCurve::InCubic, [this]()
    {
        if (!cuentaAbierta)
        {
            cuenta->hide();
        }
    });
}

// DISEÑO: panel pegado a la izquierda y sombreado en el resto
void PantallaPrincipal::acomodarCuenta()
{
    velo->setGeometry(PanelMiCuenta::ANCHO, 0, width() - PanelMiCuenta::ANCHO, height());
    cuenta->setGeometry(0, 0, PanelMiCuenta::ANCHO, height());
}

// BOTON NUEVA TAREA  ->  carpeta "Añadir tarea"
// (clic en una tarjeta abre el mismo panel para editar)

// abre el panel: vacio (Añadir tarea) o con una tarea (Editar tarea)
void PantallaPrincipal::abrirPanel(int idTarea)
{
    if (panelAbierto || papeleraAbierta || cuentaAbierta || exportarAbierto)   // solo si no hay otra ventana abierta
    {
        return;
    }

    const Tarea *tarea = nullptr;
    if (idTarea != -1)
    {
        tarea = gestor.obtenerLista().buscarTarea(idTarea);   // INTERFAZ
        if (!tarea)
        {
            return;
        }
    }

    panelAbierto = true;
    idEditando = idTarea;

    if (tarea)
    {
        panel->cargar(*tarea);
    }
    else
    {
        panel->limpiar();
    }

    escalar(calcularEscala());   // el tablero se achica para dejarle espacio
    acomodarPanel();

    velo->show();   // aparece el sombreado
    velo->raise();
    panel->show();
    panel->raise();

    // entra desde la derecha
    deslizar(panel, QPoint(width(), 0), QPoint(width() - PanelAnadirTarea::ANCHO, 0), QEasingCurve::OutCubic);
}

// si hay cambios sin guardar, pregunta antes
void PantallaPrincipal::pedirCerrarPanel()
{
    if (!panelAbierto)
    {
        return;
    }

    if (panel->confirmarCierre())
    {
        cerrarPanel();
    }
}

// cierra el panel
void PantallaPrincipal::cerrarPanel()
{
    panelAbierto = false;
    idEditando = -1;
    velo->hide();

    // sale hacia la derecha (al terminar se vacia)
    deslizar(panel, panel->pos(), QPoint(width(), 0), QEasingCurve::InCubic, [this]()
    {
        panel->hide();
        panel->limpiar();
    });

    escalar(calcularEscala());
}

// DISEÑO: sombreado sobre el tablero y panel pegado a la derecha
void PantallaPrincipal::acomodarPanel()
{
    int anchoTablero = width() - PanelAnadirTarea::ANCHO;

    velo->setGeometry(0, 0, anchoTablero, height());
    panel->setGeometry(anchoTablero, 0, PanelAnadirTarea::ANCHO, height());
}

// boton "Guardar" del panel
void PantallaPrincipal::guardarTarea()
{
    if (!panel->validar())   // titulo vacio o fecha que no existe: no se guarda
    {
        return;
    }

    panel->ponerGuardando(true);   // evita guardados repetidos

    int id = -1;

    try
    {
        if (idEditando != -1)
        {
            bool editada = gestor.editar(   // INTERFAZ: editar: conserva su ID y su columna
                idEditando,
                panel->titulo().toStdString(),
                panel->descripcion().toStdString(),
                panel->esPrioritaria(),
                panel->fechaLimite().toStdString()
            );
            id = editada ? idEditando : -1;
        }
        else
        {
            id = gestor.crear(   // INTERFAZ: nueva: se crea como Pendiente
                panel->titulo().toStdString(),
                panel->descripcion().toStdString(),
                panel->esPrioritaria(),
                panel->fechaLimite().toStdString()
            );
        }
    }
    catch (const std::invalid_argument&)
    {
        id = -1;
    }

    panel->ponerGuardando(false);

    // no se pudo guardar: se conservan los datos escritos
    if (id == -1)
    {
        panel->mostrarErrorGuardar();
        return;
    }

    refrescar();   // se actualiza el tablero
    cerrarPanel();
}

// BOTON PAPELERA  ->  carpeta "Papelera"

// abre la papelera en el centro con el sombreado
void PantallaPrincipal::abrirPapelera()
{
    if (papeleraAbierta || panelAbierto || cuentaAbierta || exportarAbierto)
    {
        return;
    }

    papeleraAbierta = true;

    velo->setGeometry(rect());
    velo->show();
    velo->raise();

    papelera->cargar();
    papelera->show();
    papelera->raise();
    papelera->setFocus();
}

// cierra la papelera y quita el sombreado
void PantallaPrincipal::cerrarPapelera()
{
    papeleraAbierta = false;
    papelera->hide();
    velo->hide();
}

// BOTON EXPORTAR  ->  carpeta "Exportacion"

// abre exportar en el centro con el sombreado
void PantallaPrincipal::abrirExportar()
{
    if (exportarAbierto || panelAbierto || papeleraAbierta || cuentaAbierta)
    {
        return;
    }

    exportarAbierto = true;

    velo->setGeometry(rect());
    velo->show();
    velo->raise();

    exportador->reiniciar();
    exportador->acomodar(size());
    exportador->show();
    exportador->raise();
    exportador->setFocus();
}

// cierra exportar y quita el sombreado
void PantallaPrincipal::cerrarExportar()
{
    exportarAbierto = false;
    exportador->hide();
    velo->hide();
}


// 5. TAMAÑO DE LA VENTANA
// si la ventana es chica, el tablero se achica para que quepa
// (aEscala y estiloAEscala estan en Main/herramientas.cpp)

// al cambiar el tamaño de la ventana se reacomoda todo
void PantallaPrincipal::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);

    escalar(calcularEscala());

    if (panelAbierto)
    {
        acomodarPanel();
    }

    if (papeleraAbierta)
    {
        velo->setGeometry(rect());
        papelera->acomodar(size());
    }

    if (exportarAbierto)
    {
        velo->setGeometry(rect());
        exportador->acomodar(size());
    }

    if (cuentaAbierta)
    {
        acomodarCuenta();
    }
}

// guarda los tamaños originales del .ui
void PantallaPrincipal::guardarMedidasBase()
{
    for (QWidget *w : findChildren<QWidget*>())
    {
        minimosBase[w] = w->minimumSize();
        maximosBase[w] = w->maximumSize();
    }

    for (QLayout *layout : findChildren<QLayout*>())
    {
        margenesBase[layout] = layout->contentsMargins();
        espaciosBase[layout] = layout->spacing();

        for (int i = 0; i < layout->count(); i++)
        {
            if (QSpacerItem *separador = layout->itemAt(i)->spacerItem())
            {
                separadoresBase[separador] = separador->sizeHint();
            }
        }
    }

    for (QAbstractButton *boton : findChildren<QAbstractButton*>())
    {
        iconosBase[boton] = boton->iconSize();
    }
}

// escala 1 si cabe; si no, lo necesario para que quepa
double PantallaPrincipal::calcularEscala() const
{
    int anchoDisponible = width();

    if (panelAbierto)
    {
        anchoDisponible -= PanelAnadirTarea::ANCHO;
    }

    if (cuentaAbierta)
    {
        anchoDisponible -= PanelMiCuenta::ANCHO;
    }

    double porAncho = static_cast<double>(anchoDisponible) / ANCHO_TABLERO;
    double porAlto = static_cast<double>(height()) / ALTO_TABLERO;

    return qBound(ESCALA_MINIMA, qMin(porAncho, porAlto), 1.0);
}

// ¿esta dentro de alguna columna?
bool PantallaPrincipal::estaEnColumnas(QObject *objeto) const
{
    for (QObject *o = objeto; o; o = o->parent())
    {
        if (o == ui->columnaPendiente || o == ui->columnaEnProceso || o == ui->columnaCompletado)
        {
            return true;
        }
    }

    return false;
}

// achica o agranda letras, espacios y tarjetas
void PantallaPrincipal::escalar(double factor)
{
    // ¿es el acomodo de una columna?
    auto esColumna = [this](QLayout *layout)
    {
        return layout == ui->layoutColumnaPendiente
            || layout == ui->layoutColumnaEnProceso
            || layout == ui->layoutColumnaCompletado;
    };

    double porAlto = qMin(1.0, static_cast<double>(height()) / ALTO_TABLERO);
    double columnas = qMin(porAlto, factor * 1.06);
    double alto = qMin(porAlto, qMax(columnas, 0.92));

    bool cambio = qAbs(factor - escala) > 0.005
               || qAbs(columnas - escalaColumnas) > 0.005
               || qAbs(alto - escalaAlto) > 0.005
               || qAbs(porAlto - escalaVertical) > 0.005;

    if (cambio)
    {
        escala = factor;
        escalaColumnas = columnas;
        escalaAlto = alto;
        escalaVertical = porAlto;

        // la hoja de estilo a escala (las columnas y tarjetas con su propia escala)
        setStyleSheet(
            estiloAEscala(estiloEncabezado(), escala)
            + estiloAEscala(estiloColumnas(), escalaColumnas)
            + estiloAEscala(estiloResumen(), escala)
        );

        for (auto it = minimosBase.begin(); it != minimosBase.end(); ++it)
        {
            double f = estaEnColumnas(it.key()) ? escalaColumnas : escala;
            it.key()->setMinimumSize(aEscala(it.value(), f));
        }

        for (auto it = maximosBase.begin(); it != maximosBase.end(); ++it)
        {
            double f = estaEnColumnas(it.key()) ? escalaColumnas : escala;
            it.key()->setMaximumSize(aEscala(it.value(), f));
        }

        QLayout *listas[] = { ui->listaPendiente, ui->listaEnProceso, ui->listaCompletado };

        for (auto it = espaciosBase.begin(); it != espaciosBase.end(); ++it)
        {
            QLayout *layout = it.key();
            double f = estaEnColumnas(layout->parentWidget()) ? escalaColumnas : escala;

            if (layout == listas[0] || layout == listas[1] || layout == listas[2]
                || esColumna(layout))
            {
                f = escalaAlto;
            }

            layout->setSpacing(aEscala(it.value(), f));
        }

        for (auto it = separadoresBase.begin(); it != separadoresBase.end(); ++it)
        {
            QSizePolicy politica = it.key()->sizePolicy();
            it.key()->changeSize(
                aEscala(it.value().width(), escala), aEscala(it.value().height(), escalaVertical),
                politica.horizontalPolicy(), politica.verticalPolicy()
            );
        }

        for (auto it = iconosBase.begin(); it != iconosBase.end(); ++it)
        {
            it.key()->setIconSize(aEscala(it.value(), escala));
        }

        // cada columna muestra TARJETAS_VISIBLES tarjetas completas (con mas, aparece la barra)
        int altoColumna = TARJETAS_VISIBLES * TarjetaTarea::alto(escalaAlto)
                        + (TARJETAS_VISIBLES - 1) * aEscala(espaciosBase[ui->listaPendiente], escalaAlto)
                        + 4;

        QScrollArea *areas[] = {
            ui->desplazamientoPendiente,
            ui->desplazamientoEnProceso,
            ui->desplazamientoCompletado
        };

        for (QScrollArea *area : areas)
        {
            area->setFixedHeight(altoColumna);
        }

        refrescar();
    }

    // margenes a escala (con espacio para el panel o "Mi cuenta" si estan abiertos)
    for (auto it = margenesBase.begin(); it != margenesBase.end(); ++it)
    {
        QLayout *layout = it.key();
        double f = estaEnColumnas(layout->parentWidget()) ? escalaColumnas : escala;
        double fVertical = f;

        if (layout == ui->layoutPrincipal)
        {
            fVertical = escalaVertical;
        }
        else if (esColumna(layout))
        {
            fVertical = escalaAlto;
        }

        double fLados = esColumna(layout) ? escala : f;

        QMargins m = it.value();
        QMargins nuevos(aEscala(m.left(), fLados), aEscala(m.top(), fVertical),
                        aEscala(m.right(), fLados), aEscala(m.bottom(), fVertical));

        if (layout == ui->layoutPrincipal && panelAbierto)
        {
            nuevos.setRight(nuevos.right() + PanelAnadirTarea::ANCHO);
        }

        if (layout == ui->layoutPrincipal && cuentaAbierta)
        {
            nuevos.setLeft(nuevos.left() + PanelMiCuenta::ANCHO);
        }

        layout->setContentsMargins(nuevos);
    }
}
