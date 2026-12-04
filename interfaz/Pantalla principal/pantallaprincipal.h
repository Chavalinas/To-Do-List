#pragma once

#include <QWidget>
#include <QMap>
#include <QMargins>
#include <QPoint>
#include <QSize>
#include <QEasingCurve>
#include <functional>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class QLabel;
class QLayout;
class QSpacerItem;
class QAbstractButton;
class QVBoxLayout;
class PanelAnadirTarea;
class PanelPapelera;
class PanelMiCuenta;
class PanelExportar;
class Usuario;

QT_BEGIN_NAMESPACE
namespace Ui {
class PantallaPrincipal;
}
QT_END_NAMESPACE

//PANTALLA PRINCIPAL (TABLERO)
// el .ui solo dice donde va cada cosa; los colores, textos y tamaños
// estan en pantallaprincipal.cpp (comentarios DISEÑO)
class PantallaPrincipal : public QWidget
{
public:
    explicit PantallaPrincipal(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ: constructor (recibe el gestor)
    ~PantallaPrincipal() override;   // destructor

    void refrescar();   // redibuja columnas, contadores, progreso y resumen

    void ponerUsuario(const Usuario& usuario);   // INTERFAZ: datos para "Mi cuenta"

    std::function<void()> alCerrarSesion;   // "Cerrar sesion" (main.cpp regresa al login)

protected:
    void resizeEvent(QResizeEvent *event) override;   // al cambiar de tamaño se reacomoda

    bool eventFilter(QObject *objeto, QEvent *evento) override;   // recibe el arrastre de tarjetas

private:
    Ui::PantallaPrincipal *ui;   // acceso a lo que esta en el .ui
    GestorTareas& gestor;   // INTERFAZ: el gestor de toda la app

    void aplicarDiseno();   // hoja de estilo, sombras y fondos

    // 2. ANIMACIONES
    int idAnimar;   // tarjeta que se anima al cambiar de columna (-1 = ninguna)
    bool animarTachado;   // ¿tachar o destachar?

    // panel que entra o sale deslizandose
    void deslizar(QWidget *panel, QPoint desde, QPoint hasta, QEasingCurve::Type curva,
                  std::function<void()> alTerminar = nullptr);

    void marcarDestino(QObject *columna, bool activo);   // ilumina la columna destino

    // 3. CONEXIONES (botones)
    QWidget *velo;   // sombreado sobre el tablero
    PanelMiCuenta *cuenta;   // boton Mi cuenta
    PanelAnadirTarea *panel;   // boton Nueva tarea
    PanelPapelera *papelera;   // boton Papelera
    PanelExportar *exportador;   // boton Exportar

    void crearPaneles();   // velo y paneles (empiezan escondidos)
    void conectarBotones();

    // 4. FUNCIONES DE CADA BOTON

    //Tablero
    void llenarColumna(QVBoxLayout *lista, QLabel *contador, Estado estado);   // tarjetas de una columna y su contador

    void presionarCasilla(int id);   // casilla de una tarjeta
    void cambiarEstado(int id, Estado nuevoEstado);   // mover de columna

    bool estadoDeColumna(QObject *columna, Estado& estado) const;   // estado de cada columna

    void mandarAPapelera(int id);   // icono de basura de la tarjeta

    //Mi cuenta
    bool cuentaAbierta;

    void abrirCuenta();
    void cerrarCuenta(bool animar = true);
    void acomodarCuenta();

    //Nueva tarea (y editar)
    bool panelAbierto;
    int idEditando;   // tarea que se edita (-1 = nueva)

    void abrirPanel(int idTarea = -1);   // sin ID: añadir; con ID: editar
    void pedirCerrarPanel();   // pregunta si hay cambios
    void cerrarPanel();
    void acomodarPanel();
    void guardarTarea();   // boton "Guardar" del panel

    //Papelera
    bool papeleraAbierta;

    void abrirPapelera();
    void cerrarPapelera();

    //Exportar
    bool exportarAbierto;

    void abrirExportar();
    void cerrarExportar();

    // 5. TAMAÑO DE LA VENTANA (el tablero se achica si no cabe)
    double escala;   // encabezado
    double escalaColumnas;   // columnas y tarjetas
    double escalaAlto;   // altura de las tarjetas
    double escalaVertical;   // espacios entre filas
    QMap<QWidget*, QSize> minimosBase;   // tamaños originales del .ui
    QMap<QWidget*, QSize> maximosBase;
    QMap<QLayout*, QMargins> margenesBase;
    QMap<QLayout*, int> espaciosBase;
    QMap<QSpacerItem*, QSize> separadoresBase;
    QMap<QAbstractButton*, QSize> iconosBase;

    void guardarMedidasBase();
    double calcularEscala() const;
    bool estaEnColumnas(QObject *objeto) const;
    void escalar(double factor);
};
