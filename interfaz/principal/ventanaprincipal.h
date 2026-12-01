#pragma once

#include <QWidget>
#include <QMap>
#include <QMargins>
#include <QSize>
#include <vector>
#include <functional>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class QLabel;
class QLayout;
class QSpacerItem;
class QAbstractButton;
class QVBoxLayout;
class PanelTarea;
class PanelPapelera;
class PanelCuenta;
class PanelExportar;
class Usuario;

QT_BEGIN_NAMESPACE
namespace Ui {
class VentanaPrincipal;
}
QT_END_NAMESPACE

// Ventana principal: el tablero con las tres columnas.
// El acomodo y los colores estan en ventanaprincipal.ui (se edita en Design).
// Las tarjetas se crean con codigo porque dependen de las tareas que haya.
// Toda la informacion sale de GestorTareas (la misma logica que la consola).
class VentanaPrincipal : public QWidget
{
public:
    explicit VentanaPrincipal(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ
    ~VentanaPrincipal() override;

    // Vuelve a dibujar columnas, contadores, progreso y resumen.
    void refrescar();

    // Pone los datos de quien inicio sesion en el panel "Mi cuenta".
    void ponerUsuario(const Usuario& usuario);   // INTERFAZ

    // Se llama al presionar "Cerrar sesión" (main.cpp regresa a la
    // pantalla de inicio de sesion).
    std::function<void()> alCerrarSesion;

protected:
    void resizeEvent(QResizeEvent *event) override;

    // Recibe el arrastre de tarjetas sobre las columnas.
    bool eventFilter(QObject *objeto, QEvent *evento) override;

private:
    Ui::VentanaPrincipal *ui;
    GestorTareas& gestor;   // INTERFAZ

    // ---------- Panel "Añadir tarea" ----------
    PanelTarea *panel;
    QWidget *velo;          // capa oscura sobre el tablero
    bool panelAbierto;
    int idEditando;         // tarea que se esta editando, o -1 si es nueva

    // Sin ID: "Añadir tarea". Con ID: "Editar tarea" con sus datos.
    void abrirPanel(int idTarea = -1);
    void pedirCerrarPanel();     // pregunta si hay cambios
    void cerrarPanel();
    void guardarTarea();
    void acomodarPanel();

    // ---------- Papelera ----------
    PanelPapelera *papelera;
    bool papeleraAbierta;

    void abrirPapelera();
    void cerrarPapelera();
    void mandarAPapelera(int id);

    // ---------- Exportar ----------
    PanelExportar *exportador;
    bool exportarAbierto;

    void abrirExportar();
    void cerrarExportar();

    // ---------- Mi cuenta ----------
    PanelCuenta *cuenta;
    bool cuentaAbierta;

    void abrirCuenta();
    void cerrarCuenta(bool animar = true);
    void acomodarCuenta();

    // ---------- Escala ----------
    // El tablero se achica cuando no cabe (por ejemplo, con el panel abierto).
    double escala;           // encabezado (titulo, botones, progreso)
    double escalaColumnas;   // letra y espacios de columnas y tarjetas
    double escalaAlto;       // altura de las tarjetas
    double escalaVertical;   // espacios verticales entre filas
    QString estiloBase;
    QMap<QWidget*, QSize> minimosBase;
    QMap<QWidget*, QSize> maximosBase;
    QMap<QLayout*, QMargins> margenesBase;
    QMap<QLayout*, int> espaciosBase;
    QMap<QSpacerItem*, QSize> separadoresBase;
    QMap<QAbstractButton*, QSize> iconosBase;

    void guardarMedidasBase();
    double calcularEscala() const;
    bool estaEnColumnas(QObject *objeto) const;
    void escalar(double factor);

    // Pone las tarjetas de una columna y actualiza su contador.
    void llenarColumna(QVBoxLayout *lista, QLabel *contador, Estado estado);

    // ---------- Mover tareas ----------
    // Tarea que acaba de cambiar de columna: su tarjeta nueva se anima.
    int idAnimar;            // -1 si no hay ninguna
    bool animarTachado;      // paso entre completada y no completada

    // Casilla: sin completar -> Completado; completada -> En proceso.
    void presionarCasilla(int id);

    // Mueve la tarea a otra columna (con GestorTareas) y anima su tarjeta.
    void cambiarEstado(int id, Estado nuevoEstado);

    // Columna (QFrame) que corresponde a cada estado, y al reves.
    bool estadoDeColumna(QObject *columna, Estado& estado) const;
    void marcarDestino(QObject *columna, bool activo);

    void aplicarSombras();
};
