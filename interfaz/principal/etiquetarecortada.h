#pragma once

#include <QLabel>
#include <QString>

// QLabel que recorta el texto con "..." cuando no cabe.
// Asi las tarjetas mantienen la misma altura aunque el texto sea largo.
class EtiquetaRecortada : public QLabel
{
public:
    explicit EtiquetaRecortada(const QString& texto, QWidget *parent = nullptr);

    // Para poder usarla en Design (widget "promovido" desde QLabel).
    // El texto se pone despues con cambiarTexto().
    explicit EtiquetaRecortada(QWidget *parent = nullptr);

    void cambiarTexto(const QString& texto);

    // Permite que la etiqueta se haga mas angosta que su texto.
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QString textoCompleto;

    void recortar();
};
