#pragma once

#include <QLabel>
#include <QSize>
#include <QString>

class QWidget;

// HERRAMIENTAS QUE USAN TODAS LAS PANTALLAS ---------------
// recortar textos, mini ventanas de aviso, tamaño de la ventana y repintar


//1. ETIQUETA QUE RECORTA EL TEXTO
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


//2. MINI VENTANAS DE AVISO (QMessageBox)

// aviso con un solo boton "Aceptar" (detalle = texto chico de abajo)
void avisar(QWidget *padre, const QString& titulo, const QString& texto,
            const QString& detalle = QString());

// pregunta con dos botones; regresa true si se eligio textoSi
bool preguntar(QWidget *padre, const QString& titulo, const QString& texto,
               const QString& detalle, const QString& textoSi, const QString& textoNo);


//3. TAMAÑO DE LA VENTANA (todo se achica si la ventana es chica)

int aEscala(int valor, double factor);   // multiplica una medida por la escala

QSize aEscala(const QSize& tamano, double factor);   // lo mismo para un tamaño

QString estiloAEscala(const QString& estilo, double factor);   // cambia cada "NNpx" del estilo


//4. VOLVER A APLICAR EL ESTILO

// se usa despues de cambiar una propiedad (por ejemplo "error" o "elegida")
void repintar(QWidget *widget);
