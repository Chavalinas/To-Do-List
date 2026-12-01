#include "etiquetarecortada.h"

#include <QFontMetrics>
#include <QResizeEvent>

EtiquetaRecortada::EtiquetaRecortada(const QString& texto, QWidget *parent)
    : QLabel(parent), textoCompleto(texto)
{
    setText(texto);

    // El texto completo se ve al pasar el cursor.
    setToolTip(texto);
}

EtiquetaRecortada::EtiquetaRecortada(QWidget *parent)
    : QLabel(parent)
{
}

void EtiquetaRecortada::cambiarTexto(const QString& texto)
{
    textoCompleto = texto;
    setToolTip(texto);
    recortar();
}

QSize EtiquetaRecortada::minimumSizeHint() const
{
    return QSize(0, QLabel::minimumSizeHint().height());
}

void EtiquetaRecortada::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    recortar();
}

void EtiquetaRecortada::recortar()
{
    QFontMetrics medidas(font());

    setText(medidas.elidedText(textoCompleto, Qt::ElideRight, width()));
}
