#pragma once

#include <QFrame>
#include <QPoint>
#include <functional>

class Tarea;
class QGraphicsDropShadowEffect;
class QToolButton;
class QVariantAnimation;
class CasillaTarjeta;
class TituloTarjeta;

// Tarjeta de una tarea: casilla, titulo, descripcion y fecha limite.
// Al pasar el cursor aparece el boton para mandarla a la papelera.
// Todas las tarjetas miden lo mismo; el texto largo se recorta con "...".
//
// - Clic en la casilla: marca o desmarca la tarea como completada.
// - Clic en el resto: abre "Editar tarea".
// - Arrastrar: mueve la tarea a otra columna.
class TarjetaTarea : public QFrame
{
public:
    // Altura de todas las tarjetas a escala 1.
    static const int ALTO_BASE = 123;

    // Tipo de dato que lleva la tarjeta mientras se arrastra (su ID).
    static const char *const TIPO_ARRASTRE;

    // Altura de la tarjeta segun la escala del tablero.
    static int alto(double escala);

    // escala: letra y casilla; escalaAlto: altura de la tarjeta;
    // escalaEspacios: margenes y separaciones a lo ancho.
    TarjetaTarea(const Tarea& tarea, double escala, double escalaAlto,
                 double escalaEspacios, QWidget *parent = nullptr);

    int idTarea() const;

    // Se llama al presionar el boton de la papelera de la tarjeta.
    std::function<void()> alMandarAPapelera;

    // Se llama al hacer clic en la tarjeta (abre "Editar tarea").
    std::function<void()> alAbrir;

    // Se llama al hacer clic en la casilla.
    std::function<void()> alPresionarCasilla;

    // La tarjeta se desvanece y despues llama a alTerminar
    // (se usa antes de pasarla a otra columna).
    void desvanecer(std::function<void()> alTerminar);

    // La tarjeta aparece poco a poco en su columna nueva.
    // Si cambio entre completada y no completada, tambien se anima:
    //   se completo   -> la casilla se pone verde y el titulo se tacha
    //   se descompleto -> se quita lo verde y lo tachado
    void aparecer(bool animarTachado);

protected:
    // Se ilumina al pasar el cursor.
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

    // Clic y arrastre.
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int id;
    double escala;
    bool completada;

    QGraphicsDropShadowEffect *sombra;   // nullptr mientras se desvanece o aparece
    QToolButton *botonPapelera;
    CasillaTarjeta *casilla;
    TituloTarjeta *titulo;

    // Clic presionado sobre la tarjeta (todavia no es arrastre).
    bool presionada;
    QPoint puntoPresionado;

    void resaltar(bool activa);
    void ponerSombra();

    // Arrastre: mientras dura, la tarjeta queda como un hueco punteado.
    void arrastrar();
    void mostrarComoHueco(bool hueco);

    // 0 = sin completar, 1 = completada (valores intermedios al animar).
    void ponerAvance(double avance);
};
