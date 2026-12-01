#include "ventanaprincipal.h"
#include "ui_ventanaprincipal.h"
#include "tarjetatarea.h"
#include "paneltarea.h"
#include "panelpapelera.h"
#include "panelcuenta.h"
#include "panelexportar.h"

#include <QAbstractButton>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QPointer>
#include <QStyle>
#include <QTimer>
#include <QEasingCurve>
#include <QGraphicsDropShadowEffect>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSpacerItem>
#include <QVBoxLayout>

#include "Usuarios/Usuario.h"   // INTERFAZ

#include <functional>
#include <stdexcept>

// Tamaño para el que esta diseñado el tablero (escala 1).
// ANCHO_BASE es lo minimo que necesita la fila de arriba sin achicarse.
static const int ANCHO_BASE = 1400;
static const int ALTO_BASE = 943;

// Duracion de la animacion del panel (milisegundos).
static const int DURACION_PANEL = 260;

// Capa semitransparente sobre el tablero mientras el panel esta abierto.
// Al hacer clic en ella se intenta cerrar el panel.
class Velo : public QWidget
{
public:
    std::function<void()> alHacerClic;

    explicit Velo(QWidget *parent) : QWidget(parent)
    {
        setObjectName("velo");
        setAttribute(Qt::WA_StyledBackground, true);
        setStyleSheet("#velo { background: rgba(45, 22, 15, 48); }");
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        event->accept();

        if (alHacerClic)
        {
            alHacerClic();
        }
    }
};

VentanaPrincipal::VentanaPrincipal(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::VentanaPrincipal), gestor(gestor),   // INTERFAZ
      panelAbierto(false), idEditando(-1), papeleraAbierta(false), exportarAbierto(false), cuentaAbierta(false), escala(1.0), escalaColumnas(1.0), escalaAlto(1.0),
      escalaVertical(1.0), idAnimar(-1), animarTachado(false)
{
    // Crea todo lo que esta en ventanaprincipal.ui.
    ui->setupUi(this);

    // Necesario para que el fondo del estilo se pinte en un QWidget.
    setAttribute(Qt::WA_StyledBackground, true);

    // El area con desplazamiento obliga a su contenido a pintar un fondo
    // propio (gris). Se desactiva para que se vea el color de la columna.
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

    // Las columnas reciben las tarjetas que se arrastran.
    QWidget *columnas[] = {
        ui->columnaPendiente,
        ui->columnaEnProceso,
        ui->columnaCompletado
    };

    for (QWidget *columna : columnas)
    {
        columna->setAcceptDrops(true);
        columna->installEventFilter(this);
    }

    // Se guardan las medidas del .ui antes de crear el panel,
    // asi la escala solo afecta al tablero.
    guardarMedidasBase();
    aplicarSombras();

    // ---------- Panel "Añadir tarea" y velo ----------
    velo = new Velo(this);
    // Clic fuera: cierra la cuenta o la papelera, o intenta cerrar el panel.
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
    velo->hide();

    panel = new PanelTarea(this);
    panel->hide();

    connect(ui->botonNuevaTarea, &QPushButton::clicked, this, [this]() { abrirPanel(); });
    connect(panel, &PanelTarea::cerrarPedido, this, [this]() { pedirCerrarPanel(); });
    connect(panel, &PanelTarea::guardarPedido, this, [this]() { guardarTarea(); });

    // ---------- Papelera ----------
    papelera = new PanelPapelera(gestor, this);   // INTERFAZ
    papelera->hide();

    connect(ui->botonPapelera, &QPushButton::clicked, this, [this]() { abrirPapelera(); });
    connect(papelera, &PanelPapelera::cerrarPedido, this, [this]() { cerrarPapelera(); });
    connect(papelera, &PanelPapelera::tareasCambiadas, this, [this]() { refrescar(); });

    // ---------- Exportar ----------
    exportador = new PanelExportar(gestor, this);   // INTERFAZ
    exportador->hide();

    connect(ui->botonExportar, &QPushButton::clicked, this, [this]() { abrirExportar(); });
    connect(exportador, &PanelExportar::cerrarPedido, this, [this]() { cerrarExportar(); });

    // ---------- Mi cuenta ----------
    cuenta = new PanelCuenta(this);
    cuenta->hide();

    connect(ui->botonCuenta, &QPushButton::clicked, this, [this]() { abrirCuenta(); });
    connect(cuenta, &PanelCuenta::cerrarPedido, this, [this]() { cerrarCuenta(); });
    connect(cuenta, &PanelCuenta::cerrarSesionPedido, this, [this]()
    {
        // El panel se quita de inmediato para que el tablero quede
        // limpio la proxima vez que se entre.
        cerrarCuenta(false);

        if (alCerrarSesion)
        {
            alCerrarSesion();
        }
    });

    refrescar();
}

VentanaPrincipal::~VentanaPrincipal()
{
    delete ui;
}

// Brillo caramelo debajo del boton "Nueva tarea".
// (Las sombras no se pueden poner desde Design, por eso van aqui.)
void VentanaPrincipal::aplicarSombras()
{
    auto *brillo = new QGraphicsDropShadowEffect(this);
    brillo->setColor(QColor(200, 140, 95, 70));
    brillo->setBlurRadius(18);
    brillo->setOffset(0, 4);
    ui->botonNuevaTarea->setGraphicsEffect(brillo);
}

// =================== TABLERO ===================

void VentanaPrincipal::refrescar()
{
    const ListaTareas& lista = gestor.obtenerLista();   // INTERFAZ

    llenarColumna(ui->listaPendiente, ui->contadorPendiente, Estado::PENDIENTE);
    llenarColumna(ui->listaEnProceso, ui->contadorEnProceso, Estado::EN_PROCESO);
    llenarColumna(ui->listaCompletado, ui->contadorCompletado, Estado::COMPLETADO);

    // Progreso: completadas / total * 100 (0 % si no hay tareas).
    ui->barraProgreso->setValue(lista.porcentajeProgreso());

    ui->textoProgreso->setText(
        QString("%1 de %2 completadas")
            .arg(lista.cantidadCompletadas())
            .arg(lista.cantidad())
    );

    // "X tareas · Y completadas" (sin contar la papelera).
    ui->resumen->setText(QString::fromStdString(lista.textoResumen()));
}

void VentanaPrincipal::llenarColumna(QVBoxLayout *lista, QLabel *contador, Estado estado)
{
    // Borra las tarjetas anteriores.
    // El ultimo elemento es el espaciador del .ui y se conserva.
    while (lista->count() > 1)
    {
        QLayoutItem *item = lista->takeAt(0);

        // Se borra "despues" porque la tarjeta puede ser la que pidio
        // el cambio (por ejemplo, con su boton de papelera).
        if (QWidget *tarjeta = item->widget())
        {
            tarjeta->hide();
            tarjeta->deleteLater();
        }

        delete item;
    }

    // Columna vacia: queda del mismo tamaño y sin mensajes.
    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerPorEstado(estado);   // INTERFAZ

    for (size_t i = 0; i < tareas.size(); i++)
    {
        auto *tarjeta = new TarjetaTarea(*tareas[i], escalaColumnas, escalaAlto, escala,
                                         lista->parentWidget());
        lista->insertWidget(static_cast<int>(i), tarjeta);

        int id = tareas[i]->obtenerId();   // INTERFAZ
        tarjeta->alMandarAPapelera = [this, id]() { mandarAPapelera(id); };
        tarjeta->alAbrir = [this, id]() { abrirPanel(id); };
        tarjeta->alPresionarCasilla = [this, id]() { presionarCasilla(id); };

        // La tarea que acaba de llegar a esta columna se anima.
        if (id == idAnimar)
        {
            tarjeta->aparecer(animarTachado);

            // Si la columna tiene desplazamiento, se lleva hasta la tarjeta.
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

    // El contador incluye las tareas que requieren desplazamiento.
    contador->setText(QString::number(tareas.size()));
}

// =================== PANEL "AÑADIR TAREA" ===================

void VentanaPrincipal::abrirPanel(int idTarea)
{
    if (panelAbierto || papeleraAbierta || cuentaAbierta || exportarAbierto)
    {
        return;
    }

    // Si se pidio una tarea, el panel se llena con sus datos.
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

    // El tablero se acomoda en el espacio que deja el panel.
    escalar(calcularEscala());
    acomodarPanel();

    velo->show();
    velo->raise();
    panel->show();
    panel->raise();

    // El panel entra deslizandose desde la derecha.
    auto *animacion = new QPropertyAnimation(panel, "pos", this);
    animacion->setDuration(DURACION_PANEL);
    animacion->setStartValue(QPoint(width(), 0));
    animacion->setEndValue(QPoint(width() - PanelTarea::ANCHO, 0));
    animacion->setEasingCurve(QEasingCurve::OutCubic);
    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

// Cerrar con Cancelar, la X, Esc o clic fuera:
// si hay algo escrito pregunta "¿Descartar los cambios?".
void VentanaPrincipal::pedirCerrarPanel()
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

void VentanaPrincipal::cerrarPanel()
{
    panelAbierto = false;
    idEditando = -1;
    velo->hide();

    // El panel sale deslizandose hacia la derecha.
    auto *animacion = new QPropertyAnimation(panel, "pos", this);
    animacion->setDuration(DURACION_PANEL);
    animacion->setStartValue(panel->pos());
    animacion->setEndValue(QPoint(width(), 0));
    animacion->setEasingCurve(QEasingCurve::InCubic);

    connect(animacion, &QPropertyAnimation::finished, this, [this]()
    {
        panel->hide();
        panel->limpiar();
    });

    animacion->start(QAbstractAnimation::DeleteWhenStopped);

    // El tablero vuelve a usar todo el ancho.
    escalar(calcularEscala());
}

void VentanaPrincipal::guardarTarea()
{
    // Titulo vacio o fecha que no existe: se marca en rojo y no se guarda.
    if (!panel->validar())
    {
        return;
    }

    // Evita guardados repetidos mientras se procesa.
    panel->ponerGuardando(true);

    int id = -1;

    try
    {
        if (idEditando != -1)
        {
            // Editar: la tarea conserva su ID y su columna.
            bool editada = gestor.editar(   // INTERFAZ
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
            // Toda tarea nueva se crea como Pendiente.
            id = gestor.crear(   // INTERFAZ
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

    if (id == -1)
    {
        // Se conservan los datos escritos para intentarlo otra vez.
        panel->mostrarErrorGuardar();
        return;
    }

    // Se actualizan columnas, contadores y progreso.
    refrescar();
    cerrarPanel();
}

// =================== PAPELERA ===================

// La tarea sale del tablero y queda en la papelera (se puede recuperar).
void VentanaPrincipal::mandarAPapelera(int id)
{
    if (!gestor.mandarAPapelera(id))   // INTERFAZ
    {
        QMessageBox aviso(this);
        aviso.setWindowTitle("Papelera");
        aviso.setText("No se pudo mandar la tarea a la papelera. Inténtalo de nuevo");
        aviso.setIcon(QMessageBox::NoIcon);
        aviso.addButton("Aceptar", QMessageBox::AcceptRole);
        aviso.exec();
        return;
    }

    // Se actualizan columnas, contadores y progreso.
    refrescar();
}

// =================== MOVER TAREAS ===================

void VentanaPrincipal::presionarCasilla(int id)
{
    const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ
    if (!tarea)
    {
        return;
    }

    // Completada -> regresa a En proceso. Si no -> pasa a Completado.
    Estado nuevoEstado = Estado::COMPLETADO;
    if (tarea->obtenerEstado() == Estado::COMPLETADO)   // INTERFAZ
    {
        nuevoEstado = Estado::EN_PROCESO;
    }

    // Busca la tarjeta para desvanecerla antes de moverla.
    // (TarjetaTarea no usa Q_OBJECT, por eso se buscan los QFrame.)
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

void VentanaPrincipal::cambiarEstado(int id, Estado nuevoEstado)
{
    const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ
    if (!tarea)
    {
        return;
    }

    Estado anterior = tarea->obtenerEstado();   // INTERFAZ

    if (!gestor.mover(id, nuevoEstado))   // INTERFAZ
    {
        // La tarea se queda donde estaba.
        refrescar();

        QMessageBox aviso(this);
        aviso.setWindowTitle("Mover tarea");
        aviso.setText("No se pudo mover la tarea. Inténtalo de nuevo");
        aviso.setIcon(QMessageBox::NoIcon);
        aviso.addButton("Aceptar", QMessageBox::AcceptRole);
        aviso.exec();
        return;
    }

    // Se tacha o se destacha solo si entra o sale de Completado.
    bool estabaCompletada = (anterior == Estado::COMPLETADO);
    bool quedaCompletada = (nuevoEstado == Estado::COMPLETADO);

    idAnimar = (anterior != nuevoEstado) ? id : -1;
    animarTachado = (estabaCompletada != quedaCompletada);

    // Se actualizan columnas, contadores y progreso.
    refrescar();

    idAnimar = -1;
}

bool VentanaPrincipal::estadoDeColumna(QObject *columna, Estado& estado) const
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

// Ilumina (o apaga) la columna donde se soltaria la tarjeta.
void VentanaPrincipal::marcarDestino(QObject *columna, bool activo)
{
    auto *widget = qobject_cast<QWidget*>(columna);
    if (!widget)
    {
        return;
    }

    widget->setProperty("destino", activo);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
    widget->update();
}

bool VentanaPrincipal::eventFilter(QObject *objeto, QEvent *evento)
{
    Estado estadoColumna;

    if (!estadoDeColumna(objeto, estadoColumna))
    {
        return QWidget::eventFilter(objeto, evento);
    }

    switch (evento->type())
    {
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

            // Solo se ilumina si es otra columna.
            sePuede = tarea && tarea->obtenerEstado() != estadoColumna;   // INTERFAZ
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

    case QEvent::DragLeave:
        marcarDestino(objeto, false);
        return true;

    case QEvent::Drop:
    {
        auto *soltar = static_cast<QDropEvent*>(evento);
        marcarDestino(objeto, false);

        int id = soltar->mimeData()->data(TarjetaTarea::TIPO_ARRASTRE).toInt();
        const Tarea *tarea = gestor.obtenerLista().buscarTarea(id);   // INTERFAZ

        // En su misma columna no se mueve: la tarjeta regresa a su lugar.
        if (!tarea || tarea->obtenerEstado() == estadoColumna)   // INTERFAZ
        {
            soltar->ignore();
            return true;
        }

        soltar->setDropAction(Qt::MoveAction);
        soltar->accept();

        // Se mueve "despues", cuando el arrastre ya termino
        // (asi la tarjeta que se arrastraba no se borra a medias).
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

void VentanaPrincipal::abrirPapelera()
{
    if (papeleraAbierta || panelAbierto || cuentaAbierta || exportarAbierto)
    {
        return;
    }

    papeleraAbierta = true;

    // El velo cubre todo el tablero y la ventana queda en medio.
    velo->setGeometry(rect());
    velo->show();
    velo->raise();

    papelera->cargar();
    papelera->show();
    papelera->raise();
    papelera->setFocus();
}

void VentanaPrincipal::cerrarPapelera()
{
    papeleraAbierta = false;
    papelera->hide();
    velo->hide();
}

// Coloca el velo sobre el tablero y el panel pegado a la derecha.
void VentanaPrincipal::acomodarPanel()
{
    int anchoTablero = width() - PanelTarea::ANCHO;

    velo->setGeometry(0, 0, anchoTablero, height());
    panel->setGeometry(anchoTablero, 0, PanelTarea::ANCHO, height());
}

void VentanaPrincipal::resizeEvent(QResizeEvent *event)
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

// =================== MI CUENTA ===================

void VentanaPrincipal::ponerUsuario(const Usuario& usuario)
{
    cuenta->mostrar(usuario);

    // El nombre va dentro del archivo exportado.
    exportador->ponerUsuario(QString::fromStdString(usuario.obtenerNombre()));   // INTERFAZ
}

// =================== EXPORTAR ===================

void VentanaPrincipal::abrirExportar()
{
    if (exportarAbierto || panelAbierto || papeleraAbierta || cuentaAbierta)
    {
        return;
    }

    exportarAbierto = true;

    // El velo cubre todo el tablero y la ventana queda en medio.
    velo->setGeometry(rect());
    velo->show();
    velo->raise();

    exportador->reiniciar();
    exportador->acomodar(size());
    exportador->show();
    exportador->raise();
    exportador->setFocus();
}

void VentanaPrincipal::cerrarExportar()
{
    exportarAbierto = false;
    exportador->hide();
    velo->hide();
}

void VentanaPrincipal::abrirCuenta()
{
    if (cuentaAbierta || panelAbierto || papeleraAbierta || exportarAbierto)
    {
        return;
    }

    cuentaAbierta = true;

    // El tablero se acomoda en el espacio que deja el panel.
    escalar(calcularEscala());
    acomodarCuenta();

    velo->show();
    velo->raise();
    cuenta->show();
    cuenta->raise();
    cuenta->setFocus();

    // El panel entra deslizandose desde la izquierda.
    auto *animacion = new QPropertyAnimation(cuenta, "pos", this);
    animacion->setDuration(DURACION_PANEL);
    animacion->setStartValue(QPoint(-PanelCuenta::ANCHO, 0));
    animacion->setEndValue(QPoint(0, 0));
    animacion->setEasingCurve(QEasingCurve::OutCubic);
    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

void VentanaPrincipal::cerrarCuenta(bool animar)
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

    // El panel sale deslizandose hacia la izquierda.
    auto *animacion = new QPropertyAnimation(cuenta, "pos", this);
    animacion->setDuration(DURACION_PANEL);
    animacion->setStartValue(cuenta->pos());
    animacion->setEndValue(QPoint(-PanelCuenta::ANCHO, 0));
    animacion->setEasingCurve(QEasingCurve::InCubic);

    connect(animacion, &QPropertyAnimation::finished, this, [this]()
    {
        if (!cuentaAbierta)
        {
            cuenta->hide();
        }
    });

    animacion->start(QAbstractAnimation::DeleteWhenStopped);
}

// Coloca el panel pegado a la izquierda y el velo sobre el tablero.
void VentanaPrincipal::acomodarCuenta()
{
    velo->setGeometry(PanelCuenta::ANCHO, 0, width() - PanelCuenta::ANCHO, height());
    cuenta->setGeometry(0, 0, PanelCuenta::ANCHO, height());
}

// =================== ESCALA ===================

// Guarda los tamaños originales del .ui (escala 1).
void VentanaPrincipal::guardarMedidasBase()
{
    estiloBase = styleSheet();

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

// Escala 1 si cabe; si no, lo necesario para que quepa.
double VentanaPrincipal::calcularEscala() const
{
    int anchoDisponible = width();

    if (panelAbierto)
    {
        anchoDisponible -= PanelTarea::ANCHO;
    }

    if (cuentaAbierta)
    {
        anchoDisponible -= PanelCuenta::ANCHO;
    }

    double porAncho = static_cast<double>(anchoDisponible) / ANCHO_BASE;
    double porAlto = static_cast<double>(height()) / ALTO_BASE;

    return qBound(0.45, qMin(porAncho, porAlto), 1.0);
}

// true si el objeto esta dentro de alguna de las tres columnas.
bool VentanaPrincipal::estaEnColumnas(QObject *objeto) const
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

// true si es el acomodo principal de una columna (encabezado + tarjetas).
static bool esColumnaLayout(QLayout *layout, QLayout *a, QLayout *b, QLayout *c)
{
    return layout == a || layout == b || layout == c;
}

// Multiplica una medida por la escala (minimo 1 px).
static int aEscala(int valor, double factor)
{
    if (valor <= 0)
    {
        return valor;
    }

    return qMax(1, qRound(valor * factor));
}

static QSize aEscala(const QSize& tamano, double factor)
{
    // 16777215 = "sin limite" en Qt; no se escala.
    int ancho = tamano.width() >= QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX : aEscala(tamano.width(), factor);
    int alto = tamano.height() >= QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX : aEscala(tamano.height(), factor);
    return QSize(ancho, alto);
}

// Cambia cada "NNpx" de un texto de estilo por NN * factor.
static QString estiloAEscala(const QString& estilo, double factor)
{
    QString resultado;
    QRegularExpression pixeles("(\\d+)px");
    int ultimo = 0;
    auto coincidencias = pixeles.globalMatch(estilo);

    while (coincidencias.hasNext())
    {
        QRegularExpressionMatch m = coincidencias.next();
        resultado += estilo.mid(ultimo, m.capturedStart() - ultimo);
        resultado += QString::number(aEscala(m.captured(1).toInt(), factor)) + "px";
        ultimo = m.capturedEnd();
    }

    return resultado + estilo.mid(ultimo);
}

// El encabezado se achica lo necesario para caber a lo ancho.
// Las columnas se achican menos (su ancho es flexible y el texto
// largo se recorta) y las tarjetas conservan casi toda su altura.
void VentanaPrincipal::escalar(double factor)
{
    auto esColumna = [this](QLayout *layout)
    {
        return esColumnaLayout(layout, ui->layoutColumnaPendiente,
                               ui->layoutColumnaEnProceso, ui->layoutColumnaCompletado);
    };

    double porAlto = qMin(1.0, static_cast<double>(height()) / ALTO_BASE);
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

        // Hoja de estilo: la seccion de columnas y tarjetas usa su propia escala.
        // (Va desde el comentario "Columnas" hasta "Resumen inferior".)
        int inicio = estiloBase.indexOf("/* ---------- Columnas");
        int fin = estiloBase.indexOf("/* ---------- Resumen inferior");

        if (inicio != -1 && fin > inicio)
        {
            setStyleSheet(
                estiloAEscala(estiloBase.left(inicio), escala)
                + estiloAEscala(estiloBase.mid(inicio, fin - inicio), escalaColumnas)
                + estiloAEscala(estiloBase.mid(fin), escala)
            );
        }
        else
        {
            setStyleSheet(estiloAEscala(estiloBase, escala));
        }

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

            // Lo vertical dentro de las columnas va con la altura de las tarjetas.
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
            // Lo ancho se achica con el encabezado; lo alto casi no cambia.
            it.key()->changeSize(
                aEscala(it.value().width(), escala), aEscala(it.value().height(), escalaVertical),
                politica.horizontalPolicy(), politica.verticalPolicy()
            );
        }

        for (auto it = iconosBase.begin(); it != iconosBase.end(); ++it)
        {
            it.key()->setIconSize(aEscala(it.value(), escala));
        }

        // Las columnas muestran exactamente 4 tarjetas completas.
        int altoColumna = 4 * TarjetaTarea::alto(escalaAlto)
                        + 3 * aEscala(espaciosBase[ui->listaPendiente], escalaAlto)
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

        // Las tarjetas se vuelven a crear con la escala nueva.
        refrescar();
    }

    // Margenes: con el panel abierto, el tablero deja libre su ancho.
    for (auto it = margenesBase.begin(); it != margenesBase.end(); ++it)
    {
        QLayout *layout = it.key();
        double f = estaEnColumnas(layout->parentWidget()) ? escalaColumnas : escala;
        // Arriba y abajo: la ventana principal usa la escala vertical
        // y las columnas la de la altura de las tarjetas.
        double fVertical = f;

        if (layout == ui->layoutPrincipal)
        {
            fVertical = escalaVertical;
        }
        else if (esColumna(layout))
        {
            fVertical = escalaAlto;
        }

        // A los lados, las columnas usan la escala del encabezado
        // (asi queda mas espacio para el texto de las tarjetas).
        double fLados = esColumna(layout) ? escala : f;

        QMargins m = it.value();
        QMargins nuevos(aEscala(m.left(), fLados), aEscala(m.top(), fVertical),
                        aEscala(m.right(), fLados), aEscala(m.bottom(), fVertical));

        if (layout == ui->layoutPrincipal && panelAbierto)
        {
            nuevos.setRight(nuevos.right() + PanelTarea::ANCHO);
        }

        if (layout == ui->layoutPrincipal && cuentaAbierta)
        {
            nuevos.setLeft(nuevos.left() + PanelCuenta::ANCHO);
        }

        layout->setContentsMargins(nuevos);
    }
}
