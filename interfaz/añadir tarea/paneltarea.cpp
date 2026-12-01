#include "paneltarea.h"
#include "ui_paneltarea.h"

#include "Validaciones y Mensajes/Validaciones.h"   // INTERFAZ
#include "Clases Tareas/Tarea.h"   // INTERFAZ
#include "Clases Tareas/TareaConFecha.h"   // INTERFAZ

#include <QHBoxLayout>
#include <QToolButton>
#include <QCalendarWidget>
#include <QTextCharFormat>
#include <QDate>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QShortcut>
#include <QStyle>
#include <QTextCursor>
#include <QVBoxLayout>

#include <stdexcept>

PanelTarea::PanelTarea(QWidget *parent)
    : QWidget(parent), ui(new Ui::PanelTarea)
{
    ui->setupUi(this);

    // Necesario para que el fondo del estilo se pinte en un QWidget.
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(ANCHO);

    // Sombra en el borde izquierdo del panel.
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(QColor(60, 30, 20, 70));
    sombra->setBlurRadius(40);
    sombra->setOffset(-6, 0);
    setGraphicsEffect(sombra);

    // ---------- Campo de fecha ----------
    // Solo deja escribir numeros y "/" (maximo dd/mm/aaaa).
    ui->campoFecha->setValidator(new QRegularExpressionValidator(
        QRegularExpression("[0-9/]{0,10}"), ui->campoFecha
    ));

    // Boton del calendario dentro del campo, a la derecha.
    auto *botonCalendario = new QToolButton(ui->campoFecha);
    botonCalendario->setObjectName("botonCalendario");
    botonCalendario->setIcon(QIcon(":/iconos/calendario.svg"));
    botonCalendario->setIconSize(QSize(30, 30));
    botonCalendario->setFixedSize(42, 42);
    botonCalendario->setCursor(Qt::PointingHandCursor);
    botonCalendario->setToolTip("Elegir fecha");

    auto *acomodoFecha = new QHBoxLayout(ui->campoFecha);
    acomodoFecha->setContentsMargins(0, 0, 10, 0);
    acomodoFecha->addStretch();
    acomodoFecha->addWidget(botonCalendario);

    // Que el texto no quede debajo del boton.
    ui->campoFecha->setTextMargins(0, 0, 44, 0);

    connect(botonCalendario, &QToolButton::clicked, this, &PanelTarea::abrirCalendario);

    // Calendario emergente para elegir la fecha con el mouse.
    calendario = new QCalendarWidget(this);
    calendario->setWindowFlags(Qt::Popup);
    calendario->setGridVisible(false);
    calendario->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    calendario->setFirstDayOfWeek(Qt::Monday);

    // Fila de los dias (lun, mar...): fondo blanco y letra cafe.
    // Sabado y domingo conservan su color rojo.
    QTextCharFormat encabezado;
    encabezado.setBackground(QColor("#FFFFFF"));
    encabezado.setForeground(QColor("#6B4A3A"));
    encabezado.setFontWeight(QFont::DemiBold);
    calendario->setHeaderTextFormat(encabezado);
    calendario->hide();

    connect(calendario, &QCalendarWidget::clicked, this, [this](const QDate& fecha)
    {
        ui->campoFecha->setText(fecha.toString("dd/MM/yyyy"));
        calendario->hide();
    });

    // La fecha solo se puede escribir si se marca "Fecha limite".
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

    // ---------- Quitar el aviso rojo al corregir ----------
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

    // Descripcion: maximo 1,000 caracteres, sin avisos.
    connect(ui->campoDescripcion, &QPlainTextEdit::textChanged,
            this, &PanelTarea::limitarDescripcion);

    // ---------- Botones ----------
    connect(ui->botonGuardar, &QPushButton::clicked, this, &PanelTarea::guardarPedido);
    connect(ui->campoTitulo, &QLineEdit::returnPressed, this, &PanelTarea::guardarPedido);
    connect(ui->botonCancelar, &QPushButton::clicked, this, &PanelTarea::cerrarPedido);
    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelTarea::cerrarPedido);

    // Esc tambien cierra el panel.
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelTarea::cerrarPedido);

    limpiar();
}

PanelTarea::~PanelTarea()
{
    delete ui;
}

void PanelTarea::limpiar()
{
    ui->tituloPanel->setText("Añadir tarea");
    ui->notaPendiente->show();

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

    inicial = datosActuales();
}

void PanelTarea::cargar(const Tarea& tarea)
{
    limpiar();

    ui->tituloPanel->setText("Editar tarea");

    // "Se creará como pendiente" solo aplica a tareas nuevas:
    // al editar, la tarea se queda en su columna.
    ui->notaPendiente->hide();

    ui->campoTitulo->setText(QString::fromStdString(tarea.obtenerTitulo()));   // INTERFAZ
    ui->campoDescripcion->setPlainText(QString::fromStdString(tarea.obtenerDescripcion()));   // INTERFAZ
    ui->casillaPrioritaria->setChecked(tarea.esPrioritaria());   // INTERFAZ

    // Solo las tareas con fecha limite tienen fecha (TareaConFecha).
    if (const auto *conFecha = dynamic_cast<const TareaConFecha*>(&tarea))   // INTERFAZ
    {
        ui->casillaFecha->setChecked(true);
        ui->campoFecha->setText(QString::fromStdString(conFecha->obtenerFechaLimite()));   // INTERFAZ
    }

    // El cursor queda al final del titulo, listo para corregirlo.
    ui->campoTitulo->setFocus();
    ui->campoTitulo->end(false);

    inicial = datosActuales();
}

PanelTarea::Datos PanelTarea::datosActuales() const
{
    Datos datos;
    datos.titulo = ui->campoTitulo->text();
    datos.descripcion = ui->campoDescripcion->toPlainText();
    datos.conFecha = ui->casillaFecha->isChecked();
    datos.fecha = datos.conFecha ? ui->campoFecha->text() : QString();
    datos.prioritaria = ui->casillaPrioritaria->isChecked();
    return datos;
}

QString PanelTarea::titulo() const
{
    return ui->campoTitulo->text();
}

QString PanelTarea::descripcion() const
{
    return ui->campoDescripcion->toPlainText();
}

bool PanelTarea::tieneFechaLimite() const
{
    return ui->casillaFecha->isChecked();
}

QString PanelTarea::fechaLimite() const
{
    if (!tieneFechaLimite())
    {
        return "";
    }

    return ui->campoFecha->text().trimmed();
}

bool PanelTarea::esPrioritaria() const
{
    return ui->casillaPrioritaria->isChecked();
}

bool PanelTarea::hayCambios() const
{
    const Datos ahora = datosActuales();

    return ahora.titulo != inicial.titulo
        || ahora.descripcion != inicial.descripcion
        || ahora.conFecha != inicial.conFecha
        || ahora.fecha != inicial.fecha
        || ahora.prioritaria != inicial.prioritaria;
}

// Usa las mismas validaciones que la consola.
bool PanelTarea::validar()
{
    bool valido = true;

    // Titulo obligatorio (no vacio ni solo espacios, maximo 100).
    try
    {
        validarTitulo(titulo().toStdString());   // INTERFAZ
        mostrarError(ui->campoTitulo, ui->errorTitulo, false);
    }
    catch (const std::invalid_argument&)
    {
        ui->errorTitulo->setText("La tarea necesita un título");
        mostrarError(ui->campoTitulo, ui->errorTitulo, true);
        valido = false;
    }

    // Fecha limite: si la casilla esta marcada, debe existir.
    // Se aceptan fechas pasadas.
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

    // Lleva el cursor al primer campo con error.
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

void PanelTarea::ponerGuardando(bool guardando)
{
    ui->botonGuardar->setEnabled(!guardando);
    ui->botonGuardar->setText(guardando ? "Guardando..." : "Guardar");
}

void PanelTarea::mostrarErrorGuardar()
{
    ui->errorGuardar->show();
}

bool PanelTarea::confirmarCierre()
{
    if (!hayCambios())
    {
        return true;
    }

    QMessageBox pregunta(this);
    pregunta.setWindowTitle(ui->tituloPanel->text());
    pregunta.setText("¿Descartar los cambios?");
    pregunta.setIcon(QMessageBox::NoIcon);

    QPushButton *si = pregunta.addButton("Sí", QMessageBox::AcceptRole);
    pregunta.addButton("No", QMessageBox::RejectRole);
    pregunta.exec();

    return pregunta.clickedButton() == si;
}

// Borde rojo + mensaje debajo del campo.
void PanelTarea::mostrarError(QWidget *campo, QWidget *mensaje, bool hayError)
{
    campo->setProperty("error", hayError);

    // Vuelve a aplicar el estilo con la propiedad nueva.
    campo->style()->unpolish(campo);
    campo->style()->polish(campo);

    mensaje->setVisible(hayError);
}

void PanelTarea::abrirCalendario()
{
    // Si ya hay una fecha valida escrita, el calendario abre en ella.
    QDate escrita = QDate::fromString(ui->campoFecha->text(), "dd/MM/yyyy");
    calendario->setSelectedDate(escrita.isValid() ? escrita : QDate::currentDate());

    // Aparece debajo del campo, alineado a la derecha.
    QPoint abajo = ui->campoFecha->mapToGlobal(
        QPoint(ui->campoFecha->width(), ui->campoFecha->height() + 6)
    );
    calendario->adjustSize();
    calendario->move(abajo.x() - calendario->width(), abajo.y());
    calendario->show();
}

// Impide escribir o pegar mas de 1,000 caracteres, sin mostrar avisos.
void PanelTarea::limitarDescripcion()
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
