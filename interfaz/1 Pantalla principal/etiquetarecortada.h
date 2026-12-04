#pragma once

#include <QLabel>
#include <QString>

// --- ETIQUETA QUE RECORTA EL TEXTO --- 
// DISEÑO: si el texto no cabe se corta con ... (asi las tarjetas miden lo mismo)
    class EtiquetaRecortada : public QLabel
{
public:
    explicit EtiquetaRecortada(const QString& texto, QWidget *parent = nullptr);   // constructor con texto

    explicit EtiquetaRecortada(QWidget *parent = nullptr);   // constructor para usarla desde el .ui

    void cambiarTexto(const QString& texto);   // cambia el texto

    QSize minimumSizeHint() const override;   // puede hacerse mas angosta que su texto

protected:
    void resizeEvent(QResizeEvent *event) override;   // se llama al cambiar de tamaño

private:
    QString textoCompleto;   // el texto entero

    void recortar();   // pone el "..."
};
