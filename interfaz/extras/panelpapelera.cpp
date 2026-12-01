#include "panelpapelera.h"
#include "ui_panelpapelera.h"
#include "etiquetarecortada.h"

#include "Clases Tareas/Tarea.h"   // INTERFAZ

#include <QCheckBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QStyle>
#include <QVBoxLayout>

#include <functional>

// Ancho de la ventana cuando cabe completa.
static const int ANCHO_PAPELERA = 900;

// Cuantas tareas se ven sin desplazar.
static const int VISIBLES = 4;

// Separacion entre tareas (la misma que "spacing" de listaPapelera en el .ui).
static const int SEPARACION = 14;

// =================== UNA TAREA DE LA PAPELERA ===================

// Fila con casilla, titulo, descripcion y la columna de donde viene.
// Al hacer clic en cualquier parte de la fila se marca o desmarca.
class ElementoPapelera : public QFrame
{
public:
    static constexpr int ALTO = 128;

    // Se llama cada vez que se marca o desmarca.
    std::function<void()> alCambiar;

    ElementoPapelera(const Tarea& tarea, QWidget *parent)
        : QFrame(parent), id(tarea.obtenerId())   // INTERFAZ
    {
        setObjectName("elementoPapelera");
        setFixedHeight(ALTO);
        setCursor(Qt::PointingHandCursor);

        // ---------- Casilla ----------
        casilla = new QCheckBox(this);
        casilla->setObjectName("casillaElemento");
        casilla->setCursor(Qt::PointingHandCursor);

        // ---------- Textos ----------
        auto *titulo = new EtiquetaRecortada(
            QString::fromStdString(tarea.obtenerTitulo()), this   // INTERFAZ
        );
        titulo->setObjectName("tituloElemento");

        auto *descripcion = new EtiquetaRecortada(
            QString::fromStdString(tarea.obtenerDescripcion()), this   // INTERFAZ
        );
        descripcion->setObjectName("descripcionElemento");

        // Columna en la que estaba (ahi regresa si se recupera).
        // La tarea conserva su estado aunque este en la papelera.
        int estado = static_cast<int>(tarea.obtenerEstado());   // INTERFAZ

        auto *punto = new QLabel(this);
        punto->setProperty("clase", "puntoPapelera");
        punto->setProperty("estado", estado);
        punto->setFixedSize(14, 14);

        auto *textoEstado = new QLabel(
            QString::fromStdString(estadoATexto(tarea.obtenerEstado())), this   // INTERFAZ
        );
        textoEstado->setObjectName("estadoElemento");

        auto *filaEstado = new QHBoxLayout();
        filaEstado->setSpacing(10);
        filaEstado->addWidget(punto);
        filaEstado->addWidget(textoEstado);
        filaEstado->addStretch();

        // ---------- Acomodo ----------
        auto *textos = new QVBoxLayout();
        textos->setSpacing(2);
        textos->addWidget(titulo);
        textos->addWidget(descripcion);
        textos->addLayout(filaEstado);

        auto *fila = new QHBoxLayout(this);
        fila->setContentsMargins(26, 12, 26, 12);
        fila->setSpacing(26);
        fila->addWidget(casilla);
        fila->addLayout(textos, 1);

        connect(casilla, &QCheckBox::toggled, this, [this](bool marcada)
        {
            // Borde caramelo mientras esta seleccionada.
            setProperty("seleccionado", marcada);
            style()->unpolish(this);
            style()->polish(this);

            if (alCambiar)
            {
                alCambiar();
            }
        });
    }

    int idTarea() const
    {
        return id;
    }

    bool estaSeleccionado() const
    {
        return casilla->isChecked();
    }

protected:
    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton && rect().contains(event->pos()))
        {
            casilla->toggle();
        }

        QFrame::mouseReleaseEvent(event);
    }

private:
    int id;
    QCheckBox *casilla;
};

// =================== VENTANA PAPELERA ===================

PanelPapelera::PanelPapelera(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::PanelPapelera), gestor(gestor)   // INTERFAZ
{
    ui->setupUi(this);

    // Necesario para que el fondo del estilo se pinte en un QWidget.
    setAttribute(Qt::WA_StyledBackground, true);

    // Para que Esc funcione en cuanto se abre.
    setFocusPolicy(Qt::StrongFocus);

    ui->iconoTitulo->setPixmap(QIcon(":/iconos/papelera.svg").pixmap(44, 44));
    ui->iconoTitulo->setAlignment(Qt::AlignCenter);

    // El area con desplazamiento pinta un fondo propio; se quita.
    ui->desplazamientoPapelera->viewport()->setAutoFillBackground(false);
    ui->contenedorPapelera->setAutoFillBackground(false);

    // Sombra alrededor de la ventana.
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(QColor(60, 30, 20, 80));
    sombra->setBlurRadius(48);
    sombra->setOffset(0, 8);
    setGraphicsEffect(sombra);

    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelPapelera::cerrarPedido);
    connect(ui->botonRecuperar, &QPushButton::clicked, this, [this]() { recuperarSeleccionadas(); });
    connect(ui->botonEliminar, &QPushButton::clicked, this, [this]() { eliminarSeleccionadas(); });

    // Esc tambien cierra la ventana.
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelPapelera::cerrarPedido);
}

PanelPapelera::~PanelPapelera()
{
    delete ui;
}

void PanelPapelera::cargar()
{
    // Borra las filas anteriores.
    for (ElementoPapelera *elemento : elementos)
    {
        ui->listaPapelera->removeWidget(elemento);
        delete elemento;
    }

    elementos.clear();

    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerPapelera();   // INTERFAZ

    // Las filas van antes del mensaje "vacia" y del espaciador final.
    for (size_t i = 0; i < tareas.size(); i++)
    {
        auto *elemento = new ElementoPapelera(*tareas[i], ui->contenedorPapelera);
        elemento->alCambiar = [this]() { actualizarSeleccion(); };
        ui->listaPapelera->insertWidget(static_cast<int>(i), elemento);
        elementos.append(elemento);
    }

    ui->textoVacio->setVisible(elementos.isEmpty());
    actualizarSeleccion();

    if (parentWidget())
    {
        acomodar(parentWidget()->size());
    }
}

void PanelPapelera::acomodar(const QSize& tablero)
{
    // Ancho: el del diseño, o lo que quepa dejando un margen.
    int ancho = qMin(ANCHO_PAPELERA, tablero.width() - 60);

    // Alto de la lista: hasta 4 tareas; con mas, aparece la barra.
    int alto = ui->textoVacio->minimumHeight();

    if (!elementos.isEmpty())
    {
        int visibles = qMin(static_cast<int>(elementos.size()), VISIBLES);
        alto = visibles * ElementoPapelera::ALTO + (visibles - 1) * SEPARACION;
    }

    ui->desplazamientoPapelera->setFixedHeight(alto);

    // Si la ventana del programa es baja, la lista se achica.
    int sobra = layout()->sizeHint().height() - (tablero.height() - 60);

    if (sobra > 0)
    {
        ui->desplazamientoPapelera->setFixedHeight(qMax(ElementoPapelera::ALTO, alto - sobra));
    }

    int altoVentana = layout()->sizeHint().height();
    setGeometry((tablero.width() - ancho) / 2, (tablero.height() - altoVentana) / 2,
                ancho, altoVentana);
}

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

    // Sin nada seleccionado no hay nada que recuperar ni eliminar.
    ui->botonEliminar->setEnabled(cantidad > 0);
    ui->botonRecuperar->setEnabled(cantidad > 0);
}

void PanelPapelera::recuperarSeleccionadas()
{
    std::vector<int> ids = seleccionadas();
    int fallidas = 0;

    // Cada tarea regresa a la columna del estado que tenia.
    for (int id : ids)
    {
        if (!gestor.recuperar(id))   // INTERFAZ
        {
            fallidas++;
        }
    }

    cargar();
    emit tareasCambiadas();

    if (fallidas > 0)
    {
        avisarError("No se pudieron recuperar algunas tareas. Inténtalo de nuevo");
    }
}

void PanelPapelera::eliminarSeleccionadas()
{
    std::vector<int> ids = seleccionadas();

    if (ids.empty())
    {
        return;
    }

    // Eliminar no se puede deshacer: se pregunta antes.
    QString texto = ids.size() == 1
        ? QString("¿Eliminar 1 tarea para siempre?")
        : QString("¿Eliminar %1 tareas para siempre?").arg(ids.size());

    QMessageBox pregunta(this);
    pregunta.setWindowTitle("Papelera");
    pregunta.setText(texto);
    pregunta.setInformativeText("Esta acción no se puede deshacer.");
    pregunta.setIcon(QMessageBox::NoIcon);

    QPushButton *si = pregunta.addButton("Eliminar", QMessageBox::AcceptRole);
    pregunta.addButton("Cancelar", QMessageBox::RejectRole);
    pregunta.exec();

    if (pregunta.clickedButton() != si)
    {
        return;
    }

    int fallidas = 0;

    for (int id : ids)
    {
        if (!gestor.eliminarPermanente(id))   // INTERFAZ
        {
            fallidas++;
        }
    }

    cargar();
    emit tareasCambiadas();

    if (fallidas > 0)
    {
        avisarError("No se pudieron eliminar algunas tareas. Inténtalo de nuevo");
    }
}

void PanelPapelera::avisarError(const QString& texto)
{
    QMessageBox aviso(this);
    aviso.setWindowTitle("Papelera");
    aviso.setText(texto);
    aviso.setIcon(QMessageBox::NoIcon);
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);
    aviso.exec();
}
