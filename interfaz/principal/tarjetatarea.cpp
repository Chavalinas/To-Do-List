#include "tarjetatarea.h"

#include "etiquetarecortada.h"

#include "Clases Tareas/Tarea.h"   // INTERFAZ

#include <QApplication>
#include <QDrag>
#include <QEasingCurve>
#include <QFontMetricsF>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVariantAnimation>
#include <QVBoxLayout>

const char *const TarjetaTarea::TIPO_ARRASTRE = "application/x-todolist-id-tarea";

// Duraciones de las animaciones (milisegundos).
static const int DURACION_DESVANECER = 200;
static const int DURACION_APARECER = 220;
static const int DURACION_TACHADO = 650;
static const int ESPERA_TACHADO = 120;   // empieza cuando la tarjeta ya se ve

// Colores de la casilla (los mismos que tenia el estilo del .ui).
static const QColor COLOR_CASILLA_VACIA(0xFC, 0xF6, 0xF1);
static const QColor COLOR_CASILLA_BORDE(0xA8, 0x8A, 0x77);
static const QColor COLOR_CASILLA_VERDE(0x95, 0x9C, 0x74);

// Recorta un valor al rango 0..1.
static double entre0y1(double valor)
{
    return qBound(0.0, valor, 1.0);
}

// Mezcla dos colores: avance 0 = de, avance 1 = a.
static QColor mezclar(const QColor& de, const QColor& a, double avance)
{
    return QColor::fromRgbF(
        de.redF() + (a.redF() - de.redF()) * avance,
        de.greenF() + (a.greenF() - de.greenF()) * avance,
        de.blueF() + (a.blueF() - de.blueF()) * avance
    );
}

// =================== CASILLA ===================
// Se dibuja con codigo para poder animar el paso de vacia a verde.
// avance 0 = vacia con borde, avance 1 = verde con palomita.
class CasillaTarjeta : public QWidget
{
public:
    CasillaTarjeta(double escala, QWidget *parent)
        : QWidget(parent), escala(escala), avance(0.0)
    {
        setObjectName("casilla");
        setFixedSize(medida(36), medida(36));
        setCursor(Qt::PointingHandCursor);
    }

    void ponerAvance(double nuevo)
    {
        avance = entre0y1(nuevo);
        setToolTip(avance >= 0.5 ? "Desmarcar (regresa a En proceso)"
                                 : "Marcar como completada");
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter pintor(this);
        pintor.setRenderHint(QPainter::Antialiasing);

        double grosor = qMax(1.0, 2.0 * escala);
        double radio = 7.0 * escala;
        QRectF caja = QRectF(rect()).adjusted(grosor / 2, grosor / 2, -grosor / 2, -grosor / 2);

        // Fondo: de crema a verde.
        pintor.setBrush(mezclar(COLOR_CASILLA_VACIA, COLOR_CASILLA_VERDE, avance));

        // Borde: se desvanece conforme se pone verde.
        QColor borde = COLOR_CASILLA_BORDE;
        borde.setAlphaF(1.0 - avance);
        pintor.setPen(QPen(borde, grosor));

        pintor.drawRoundedRect(caja, radio, radio);

        // Palomita: aparece y crece un poco.
        if (avance > 0.0)
        {
            int lado = medida(30);
            double tam = lado * (0.6 + 0.4 * avance);
            QRectF zona(0, 0, tam, tam);
            zona.moveCenter(QRectF(rect()).center());

            pintor.setOpacity(avance);
            QIcon(":/iconos/palomita.svg").paint(&pintor, zona.toAlignedRect());
        }
    }

private:
    double escala;
    double avance;

    int medida(int valor) const
    {
        return qMax(1, qRound(valor * escala));
    }
};

// =================== TITULO ===================
// La raya del tachado se dibuja con codigo para poder animarla
// de izquierda a derecha. tachado 0 = sin raya, 1 = raya completa.
class TituloTarjeta : public EtiquetaRecortada
{
public:
    TituloTarjeta(const QString& texto, QWidget *parent)
        : EtiquetaRecortada(texto, parent), tachado(0.0)
    {
        setObjectName("tituloTarjeta");
    }

    void ponerTachado(double nuevo)
    {
        tachado = entre0y1(nuevo);
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        EtiquetaRecortada::paintEvent(event);

        if (tachado <= 0.0 || text().isEmpty())
        {
            return;
        }

        QFontMetricsF medidas(font());
        QRectF zona = contentsRect();

        // El texto esta centrado a lo alto y pegado a la izquierda.
        double arriba = zona.top() + (zona.height() - medidas.height()) / 2;
        double y = arriba + medidas.ascent() - medidas.strikeOutPos();
        double ancho = qMin(medidas.horizontalAdvance(text()), zona.width());

        QPainter pintor(this);
        pintor.setRenderHint(QPainter::Antialiasing);
        pintor.setPen(QPen(palette().color(foregroundRole()),
                           qMax(1.5, medidas.lineWidth()), Qt::SolidLine, Qt::RoundCap));
        pintor.drawLine(QPointF(zona.left(), y), QPointF(zona.left() + ancho * tachado, y));
    }

private:
    double tachado;
};

// =================== TARJETA ===================

int TarjetaTarea::alto(double escala)
{
    return qRound(ALTO_BASE * escala);
}

TarjetaTarea::TarjetaTarea(const Tarea& tarea, double escala, double escalaAlto,
                           double escalaEspacios, QWidget *parent)
    : QFrame(parent), id(tarea.obtenerId()), escala(escala),   // INTERFAZ
      completada(tarea.obtenerEstado() == Estado::COMPLETADO),   // INTERFAZ
      sombra(nullptr), presionada(false)
{
    // Convierte una medida de escala 1 a la escala actual.
    auto medida = [escala](int valor)
    {
        return qMax(1, qRound(valor * escala));
    };

    // Margenes y separaciones a lo ancho (se achican mas que la letra
    // para que el texto quepa cuando las columnas son angostas).
    auto espacio = [escalaEspacios](int valor)
    {
        return qMax(1, qRound(valor * escalaEspacios));
    };

    setObjectName("tarjeta");
    setFixedHeight(alto(escalaAlto));
    setCursor(Qt::PointingHandCursor);

    // ---------- Casilla ----------
    // Verde con palomita si la tarea esta completada.
    casilla = new CasillaTarjeta(escala, this);

    // ---------- Titulo ----------
    // Tachado si esta completada.
    titulo = new TituloTarjeta(QString::fromStdString(tarea.obtenerTitulo()), this);   // INTERFAZ

    // Estrella para las tareas prioritarias.
    auto *filaTitulo = new QHBoxLayout();
    filaTitulo->setSpacing(medida(8));
    filaTitulo->addWidget(titulo, 1);

    if (tarea.esPrioritaria())   // INTERFAZ
    {
        auto *estrella = new QLabel(this);
        estrella->setPixmap(QIcon(":/iconos/estrella.svg").pixmap(medida(22), medida(22)));
        filaTitulo->addWidget(estrella);
    }

    // Boton para mandar la tarea a la papelera.
    // Solo se ve al pasar el cursor, pero siempre ocupa su lugar
    // (asi el titulo no se mueve al aparecer).
    botonPapelera = new QToolButton(this);
    botonPapelera->setObjectName("botonPapeleraTarjeta");
    botonPapelera->setIcon(QIcon(":/iconos/papelera_tarjeta.svg"));
    botonPapelera->setIconSize(QSize(medida(26), medida(26)));
    botonPapelera->setFixedSize(medida(38), medida(38));
    botonPapelera->setCursor(Qt::PointingHandCursor);
    botonPapelera->setToolTip("Mandar a la papelera");

    QSizePolicy politica = botonPapelera->sizePolicy();
    politica.setRetainSizeWhenHidden(true);
    botonPapelera->setSizePolicy(politica);
    botonPapelera->hide();

    filaTitulo->addWidget(botonPapelera, 0, Qt::AlignTop);

    connect(botonPapelera, &QToolButton::clicked, this, [this]()
    {
        if (alMandarAPapelera)
        {
            alMandarAPapelera();
        }
    });

    // ---------- Descripcion ----------
    auto *descripcion = new EtiquetaRecortada(
        QString::fromStdString(tarea.obtenerDescripcion()), this   // INTERFAZ
    );
    descripcion->setObjectName("descripcionTarjeta");

    // ---------- Fecha limite ----------
    // Polimorfismo: cada tipo de tarea responde si tiene fecha.
    // La fecha va roja si se ve vencida (las completadas nunca se ven vencidas).
    // Se recorta con "..." si no cabe, para no ensanchar la tarjeta.
    auto *filaFecha = new QHBoxLayout();
    filaFecha->setSpacing(0);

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

    // ---------- Acomodo ----------
    auto *textos = new QVBoxLayout();
    textos->setSpacing(medida(2));
    textos->addLayout(filaTitulo);
    textos->addWidget(descripcion);
    textos->addLayout(filaFecha);

    auto *columnaCasilla = new QVBoxLayout();
    columnaCasilla->setContentsMargins(0, medida(12), 0, 0);
    columnaCasilla->addWidget(casilla);
    columnaCasilla->addStretch();

    auto *fila = new QHBoxLayout(this);
    fila->setContentsMargins(espacio(28), medida(14), espacio(24), medida(14));
    fila->setSpacing(espacio(30));
    fila->addLayout(columnaCasilla);
    fila->addLayout(textos, 1);

    ponerAvance(completada ? 1.0 : 0.0);

    // ---------- Globo con toda la tarea ----------
    // Al pasar el cursor por la tarjeta se ve todo su contenido.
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

    // La tarjeta y sus textos muestran el mismo globo (la casilla y el
    // boton de la papelera conservan el suyo, que dice lo que hacen).
    setToolTip(detalle);
    for (QLabel *etiqueta : findChildren<QLabel*>())
    {
        etiqueta->setToolTip(detalle);
    }

    // Sombra suave debajo de la tarjeta.
    ponerSombra();
}

int TarjetaTarea::idTarea() const
{
    return id;
}

void TarjetaTarea::ponerAvance(double avance)
{
    casilla->ponerAvance(avance);
    titulo->ponerTachado(avance);
}

void TarjetaTarea::ponerSombra()
{
    // setGraphicsEffect borra el efecto anterior (por ejemplo, el de opacidad).
    sombra = new QGraphicsDropShadowEffect(this);
    sombra->setOffset(0, qMax(1, qRound(3 * escala)));
    setGraphicsEffect(sombra);

    resaltar(underMouse());
}

// =================== ANIMACIONES ===================

void TarjetaTarea::desvanecer(std::function<void()> alTerminar)
{
    // Una tarjeta solo puede tener un efecto: la sombra se cambia por opacidad.
    auto *opacidad = new QGraphicsOpacityEffect(this);
    sombra = nullptr;
    setGraphicsEffect(opacidad);

    // Mientras se desvanece ya no responde al mouse.
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    auto *animacion = new QVariantAnimation(this);
    animacion->setDuration(DURACION_DESVANECER);
    animacion->setStartValue(1.0);
    animacion->setEndValue(0.0);
    animacion->setEasingCurve(QEasingCurve::InCubic);

    connect(animacion, &QVariantAnimation::valueChanged, opacidad, [opacidad](const QVariant& valor)
    {
        opacidad->setOpacity(valor.toDouble());
    });

    connect(animacion, &QVariantAnimation::finished, this, [alTerminar]()
    {
        if (alTerminar)
        {
            alTerminar();
        }
    });

    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

void TarjetaTarea::aparecer(bool animarTachado)
{
    // ---------- Aparece poco a poco ----------
    auto *opacidad = new QGraphicsOpacityEffect(this);
    opacidad->setOpacity(0.0);
    sombra = nullptr;
    setGraphicsEffect(opacidad);

    auto *entrada = new QVariantAnimation(this);
    entrada->setDuration(DURACION_APARECER);
    entrada->setStartValue(0.0);
    entrada->setEndValue(1.0);
    entrada->setEasingCurve(QEasingCurve::OutCubic);

    connect(entrada, &QVariantAnimation::valueChanged, opacidad, [opacidad](const QVariant& valor)
    {
        opacidad->setOpacity(valor.toDouble());
    });

    // Al terminar regresa la sombra (se hace "despues" para no borrar
    // el efecto de opacidad mientras la animacion todavia lo usa).
    connect(entrada, &QVariantAnimation::finished, this, [this]()
    {
        QTimer::singleShot(0, this, [this]() { ponerSombra(); });
    });

    entrada->start(QAbstractAnimation::DeleteWhenStopped);

    if (!animarTachado)
    {
        return;
    }

    // ---------- Casilla y tachado ----------
    // Empieza como se veia en su columna anterior.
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

        if (seCompleto)
        {
            // Primero se pone verde la casilla y luego se tacha el titulo.
            casilla->ponerAvance(curva.valueForProgress(entre0y1(t / 0.45)));
            titulo->ponerTachado(curva.valueForProgress(entre0y1((t - 0.25) / 0.75)));
        }
        else
        {
            // Primero se quita el tachado y luego lo verde.
            titulo->ponerTachado(1.0 - curva.valueForProgress(entre0y1(t / 0.6)));
            casilla->ponerAvance(1.0 - curva.valueForProgress(entre0y1((t - 0.4) / 0.6)));
        }
    });

    QTimer::singleShot(ESPERA_TACHADO, cambio, [cambio]()
    {
        cambio->start(QAbstractAnimation::DeleteWhenStopped);
    });
}

// =================== MOUSE ===================

void TarjetaTarea::mousePressEvent(QMouseEvent *event)
{
    // Se acepta para que el soltar el clic tambien llegue a la tarjeta.
    if (event->button() == Qt::LeftButton)
    {
        presionada = true;
        puntoPresionado = event->position().toPoint();
        event->accept();
        return;
    }

    QFrame::mousePressEvent(event);
}

void TarjetaTarea::mouseMoveEvent(QMouseEvent *event)
{
    // Si el mouse se mueve lo suficiente con el clic presionado, es arrastre.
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

void TarjetaTarea::mouseReleaseEvent(QMouseEvent *event)
{
    // Solo cuenta si el clic se suelta dentro de la tarjeta
    // (y no se convirtio en arrastre).
    if (event->button() == Qt::LeftButton && presionada)
    {
        presionada = false;
        QPoint punto = event->position().toPoint();

        if (rect().contains(punto))
        {
            // La zona de la casilla es un poco mas grande que la casilla.
            int margen = qRound(8 * escala);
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

// =================== ARRASTRE ===================

void TarjetaTarea::arrastrar()
{
    // Imagen de la tarjeta que sigue al cursor (un poco transparente).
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
        pintor.setOpacity(0.92);
        pintor.drawPixmap(0, 0, imagen);
    }

    // El dato que viaja es el ID de la tarea.
    auto *datos = new QMimeData();
    datos->setData(TIPO_ARRASTRE, QByteArray::number(id));

    auto *arrastre = new QDrag(this);
    arrastre->setMimeData(datos);
    arrastre->setPixmap(translucida);
    arrastre->setHotSpot(puntoPresionado);

    // En su lugar queda un hueco punteado mientras se arrastra.
    mostrarComoHueco(true);

    QPointer<TarjetaTarea> yo(this);
    Qt::DropAction resultado = arrastre->exec(Qt::MoveAction);

    if (!yo)
    {
        return;
    }

    // Si se solto fuera de otra columna, la tarjeta regresa a como estaba.
    // Si se movio, el tablero se vuelve a dibujar y esta tarjeta se borra.
    if (resultado != Qt::MoveAction)
    {
        mostrarComoHueco(false);
    }
}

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

// =================== RESALTADO ===================

void TarjetaTarea::enterEvent(QEnterEvent *event)
{
    QFrame::enterEvent(event);
    resaltar(true);
}

void TarjetaTarea::leaveEvent(QEvent *event)
{
    QFrame::leaveEvent(event);
    resaltar(false);
}

// Al pasar el cursor: borde caramelo y sombra mas marcada.
void TarjetaTarea::resaltar(bool activa)
{
    bool hueco = property("hueco").toBool();

    // El hueco del arrastre no se ilumina.
    if (hueco)
    {
        activa = false;
    }

    setProperty("resaltada", activa);
    botonPapelera->setVisible(activa);

    // Vuelve a aplicar el estilo con la propiedad nueva.
    style()->unpolish(this);
    style()->polish(this);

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
        sombra->setColor(QColor(190, 130, 85, 90));
        sombra->setBlurRadius(26 * escala);
    }
    else
    {
        sombra->setColor(QColor(150, 105, 75, 35));
        sombra->setBlurRadius(16 * escala);
    }
}
