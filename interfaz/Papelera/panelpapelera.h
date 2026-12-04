#pragma once

#include <QWidget>
#include <QList>
#include <vector>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class ElementoPapelera;   // una fila de la papelera (esta en el .cpp)

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelPapelera;
}
QT_END_NAMESPACE

//VENTANA DE LA PAPELERA
// ventana del centro que se abre con el boton Papelera del tablero.
// El .ui solo dice donde va cada cosa; los colores, textos y tamaños
// estan en panelpapelera.cpp (comentarios DISEÑO)
class PanelPapelera : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    explicit PanelPapelera(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ: constructor (recibe el gestor)
    ~PanelPapelera() override;   // destructor

    void cargar();   // vuelve a leer las tareas de la papelera

    void acomodar(const QSize& tablero);   // la centra en el tablero

signals:
    void cerrarPedido();   // clic en la X o Esc

    void tareasCambiadas();   // se recupero o elimino algo: el tablero se refresca

private:
    Ui::PanelPapelera *ui;   // acceso a lo que esta en el .ui
    GestorTareas& gestor;   // INTERFAZ: el gestor de toda la app
    QList<ElementoPapelera*> elementos;   // las filas que se ven

    void aplicarDiseno();   // 1. DISEÑO
    void conectarBotones();   // 3. CONEXIONES

    std::vector<int> seleccionadas() const;   // IDs de las tareas marcadas

    void actualizarSeleccion();   // "N tareas seleccionadas" y botones

    void recuperarSeleccionadas();   // boton "Recuperar"
    void eliminarSeleccionadas();   // boton "Eliminar"
};
