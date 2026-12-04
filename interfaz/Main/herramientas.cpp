#include "herramientas.h"

#include <QFontMetrics>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QStyle>
#include <QWidget>


// 1. ETIQUETA QUE RECORTA EL TEXTO
// la usan las tarjetas, la papelera y "Mi cuenta"

// constructor: guarda el texto completo
EtiquetaRecortada::EtiquetaRecortada(const QString& texto, QWidget *parent)
    : QLabel(parent), textoCompleto(texto)
{
    setText(texto);

    setToolTip(texto);   // el texto completo sale al pasar el cursor
}

// constructor vacio (para el .ui)
EtiquetaRecortada::EtiquetaRecortada(QWidget *parent)
    : QLabel(parent)
{
}

// cambia el texto y lo recorta si hace falta
void EtiquetaRecortada::cambiarTexto(const QString& texto)
{
    textoCompleto = texto;
    setToolTip(texto);
    recortar();
}

// ancho minimo 0
QSize EtiquetaRecortada::minimumSizeHint() const
{
    return QSize(0, QLabel::minimumSizeHint().height());
}

// al cambiar de tamaño se vuelve a recortar
void EtiquetaRecortada::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    recortar();
}

// DISEÑO: mide el texto y lo corta con "..." al final
void EtiquetaRecortada::recortar()
{
    QFontMetrics medidas(font());

    setText(medidas.elidedText(textoCompleto, Qt::ElideRight, width()));
}


// 2. MINI VENTANAS DE AVISO
// DISEÑO: sin icono y con botones en español; sus colores los toma
// de la hoja de estilo de la pantalla que la abre (padre)

// aviso con un solo boton
void avisar(QWidget *padre, const QString& titulo, const QString& texto,
            const QString& detalle)
{
    QMessageBox aviso(padre);
    aviso.setWindowTitle(titulo);   // titulo de la mini ventana
    aviso.setText(texto);   // texto principal
    aviso.setInformativeText(detalle);   // texto chico de abajo (vacio = no sale)
    aviso.setIcon(QMessageBox::NoIcon);   // sin icono
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);   // un solo boton
    aviso.exec();   // la muestra y espera a que den Aceptar
}

// pregunta con dos botones (por ejemplo "Eliminar" / "Cancelar")
bool preguntar(QWidget *padre, const QString& titulo, const QString& texto,
               const QString& detalle, const QString& textoSi, const QString& textoNo)
{
    QMessageBox pregunta(padre);
    pregunta.setWindowTitle(titulo);
    pregunta.setText(texto);
    pregunta.setInformativeText(detalle);
    pregunta.setIcon(QMessageBox::NoIcon);

    QPushButton *si = pregunta.addButton(textoSi, QMessageBox::AcceptRole);
    pregunta.addButton(textoNo, QMessageBox::RejectRole);
    pregunta.exec();

    return pregunta.clickedButton() == si;
}


// 3. TAMAÑO DE LA VENTANA
// la pantalla principal se achica si la ventana no le alcanza

// multiplica una medida por la escala
int aEscala(int valor, double factor)
{
    if (valor <= 0)
    {
        return valor;
    }

    return qMax(1, qRound(valor * factor));
}

// lo mismo para un tamaño
QSize aEscala(const QSize& tamano, double factor)
{
    int ancho = tamano.width() >= QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX : aEscala(tamano.width(), factor);
    int alto = tamano.height() >= QWIDGETSIZE_MAX ? QWIDGETSIZE_MAX : aEscala(tamano.height(), factor);
    return QSize(ancho, alto);
}

// cambia cada "NNpx" del estilo por su medida a escala
QString estiloAEscala(const QString& estilo, double factor)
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


// 4. VOLVER A APLICAR EL ESTILO

// Qt no vuelve a pintar solo cuando cambia una propiedad: se le pide
void repintar(QWidget *widget)
{
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}
