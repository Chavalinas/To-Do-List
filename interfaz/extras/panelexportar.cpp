#include "panelexportar.h"
#include "ui_panelexportar.h"

#include "Exportar/Exportador.h"   // INTERFAZ

#include <QButtonGroup>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QStandardPaths>
#include <QStyle>

#include <vector>

// Ancho de la ventana cuando cabe completa.
static const int ANCHO_EXPORTAR = 760;

// Filtro de cada opcion, en el orden en que aparecen.
static const FiltroTareas FILTROS[4] = {
    FiltroTareas::TODAS,
    FiltroTareas::PRIORITARIAS,
    FiltroTareas::CON_FECHA,
    FiltroTareas::PRIORITARIAS_CON_FECHA
};

PanelExportar::PanelExportar(GestorTareas& gestor, QWidget *parent)   // INTERFAZ
    : QWidget(parent), ui(new Ui::PanelExportar), gestor(gestor)   // INTERFAZ
{
    ui->setupUi(this);

    // Necesario para que el fondo del estilo se pinte en un QWidget.
    setAttribute(Qt::WA_StyledBackground, true);

    // Para que Esc funcione en cuanto se abre.
    setFocusPolicy(Qt::StrongFocus);

    ui->iconoTitulo->setPixmap(QIcon(":/iconos/exportar.svg").pixmap(44, 44));
    ui->iconoTitulo->setAlignment(Qt::AlignCenter);

    // Sombra alrededor de la ventana.
    auto *sombra = new QGraphicsDropShadowEffect(this);
    sombra->setColor(QColor(60, 30, 20, 80));
    sombra->setBlurRadius(48);
    sombra->setOffset(0, 8);
    setGraphicsEffect(sombra);

    // ---------- Opciones ----------
    opciones[0] = ui->opcionTodas;
    opciones[1] = ui->opcionPrioritarias;
    opciones[2] = ui->opcionConFecha;
    opciones[3] = ui->opcionPrioritariasConFecha;

    radios[0] = ui->radioTodas;
    radios[1] = ui->radioPrioritarias;
    radios[2] = ui->radioConFecha;
    radios[3] = ui->radioPrioritariasConFecha;

    // Solo una opcion a la vez.
    auto *grupo = new QButtonGroup(this);

    for (int i = 0; i < 4; i++)
    {
        grupo->addButton(radios[i], i);
        opciones[i]->installEventFilter(this);

        // La descripcion tambien responde al clic.
        for (QWidget *hijo : opciones[i]->findChildren<QWidget*>())
        {
            if (hijo != radios[i])
            {
                hijo->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            }
        }
    }

    connect(grupo, &QButtonGroup::idToggled, this, [this](int, bool marcada)
    {
        if (marcada)
        {
            actualizarOpciones();
        }
    });

    // ---------- Botones ----------
    connect(ui->botonCerrar, &QPushButton::clicked, this, &PanelExportar::cerrarPedido);
    connect(ui->botonCancelar, &QPushButton::clicked, this, &PanelExportar::cerrarPedido);
    connect(ui->botonExportar, &QPushButton::clicked, this, [this]() { exportar(); });

    // Esc tambien cierra la ventana.
    auto *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QShortcut::activated, this, &PanelExportar::cerrarPedido);

    // El aviso ocupa su lugar aunque este oculto (la ventana no brinca).
    QSizePolicy politica = ui->textoSinTareas->sizePolicy();
    politica.setRetainSizeWhenHidden(true);
    ui->textoSinTareas->setSizePolicy(politica);

    reiniciar();
}

PanelExportar::~PanelExportar()
{
    delete ui;
}

void PanelExportar::ponerUsuario(const QString& nombre)
{
    nombreUsuario = nombre;
}

void PanelExportar::reiniciar()
{
    radios[0]->setChecked(true);
    actualizarOpciones();
}

void PanelExportar::acomodar(const QSize& tablero)
{
    int ancho = qMin(ANCHO_EXPORTAR, tablero.width() - 60);
    int alto = layout()->sizeHint().height();

    setGeometry((tablero.width() - ancho) / 2, (tablero.height() - alto) / 2, ancho, alto);
}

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

void PanelExportar::actualizarOpciones()
{
    int elegida = opcionElegida();

    for (int i = 0; i < 4; i++)
    {
        opciones[i]->setProperty("elegida", i == elegida);
        opciones[i]->style()->unpolish(opciones[i]);
        opciones[i]->style()->polish(opciones[i]);
    }

    ui->textoSinTareas->hide();
}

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

// =================== EXPORTAR ===================

void PanelExportar::exportar()
{
    FiltroTareas filtro = FILTROS[opcionElegida()];

    // Todas las del usuario que cumplen el filtro: de cualquier estado,
    // vencidas incluidas, sin las de la papelera, y tambien las que
    // no se ven por el desplazamiento de las columnas.
    std::vector<Tarea*> tareas = gestor.obtenerLista().obtenerTareas(filtro);   // INTERFAZ

    // Sin coincidencias: se avisa y no se genera el archivo.
    if (tareas.empty())
    {
        ui->textoSinTareas->show();
        return;
    }

    ui->textoSinTareas->hide();

    // ---------- Nombre y ubicacion ----------
    // Se sugiere la carpeta Descargas (se puede cambiar en el dialogo).
    QString carpeta = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    if (carpeta.isEmpty())
    {
        carpeta = QDir::homePath();
    }

    QString sugerido = QDir(carpeta).filePath(
        QString("tareas_%1.json").arg(QString::fromStdString(Exportador::textoFiltro(filtro)))   // INTERFAZ
    );

    // La confirmacion para reemplazar la hacemos nosotros (en español y
    // despues de agregar ".json" si hacia falta).
    QString ruta = QFileDialog::getSaveFileName(
        this, "Guardar tareas", sugerido, "Archivo JSON (*.json)",
        nullptr, QFileDialog::DontConfirmOverwrite
    );

    // Cancelar no es un error: no pasa nada.
    if (ruta.isEmpty())
    {
        return;
    }

    if (!ruta.endsWith(".json", Qt::CaseInsensitive))
    {
        ruta += ".json";
    }

    // ---------- Reemplazar ----------
    if (QFileInfo::exists(ruta))
    {
        QMessageBox pregunta(this);
        pregunta.setWindowTitle("Exportar tareas");
        pregunta.setText(QString("El archivo \"%1\" ya existe.").arg(QFileInfo(ruta).fileName()));
        pregunta.setInformativeText("¿Quieres reemplazarlo?");
        pregunta.setIcon(QMessageBox::NoIcon);

        QPushButton *reemplazar = pregunta.addButton("Reemplazar", QMessageBox::AcceptRole);
        pregunta.addButton("Cancelar", QMessageBox::RejectRole);
        pregunta.exec();

        if (pregunta.clickedButton() != reemplazar)
        {
            return;
        }
    }

    // ---------- Escribir ----------
    bool exportado = Exportador::exportarJSON(   // INTERFAZ
        tareas,
        nombreUsuario.toStdString(),
        filtro,
        QFile::encodeName(ruta).toStdString()
    );

    if (!exportado)
    {
        avisar("Exportar tareas", "No se pudo exportar el archivo.",
               "Revisa que la ubicación exista y que tengas permiso para guardar ahí.");
        return;
    }

    QString cantidad = tareas.size() == 1
        ? QString("Se exportó 1 tarea.")
        : QString("Se exportaron %1 tareas.").arg(tareas.size());

    avisar("Exportar tareas", "Exportación completada. " + cantidad, ruta);

    emit cerrarPedido();
}

void PanelExportar::avisar(const QString& titulo, const QString& texto, const QString& detalle)
{
    QMessageBox aviso(this);
    aviso.setWindowTitle(titulo);
    aviso.setText(texto);
    aviso.setInformativeText(detalle);
    aviso.setIcon(QMessageBox::NoIcon);
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);
    aviso.exec();
}
