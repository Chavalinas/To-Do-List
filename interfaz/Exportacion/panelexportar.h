#pragma once

#include <QWidget>
#include <QString>

#include "Gestor/GestorTareas.h"   // INTERFAZ

class QFrame;
class QRadioButton;

QT_BEGIN_NAMESPACE
namespace Ui {
class PanelExportar;
}
QT_END_NAMESPACE

//VENTANA DE EXPORTAR
// ventana del centro que se abre con el boton Exportar del tablero
// (exportar no modifica las tareas).
// El .ui solo dice donde va cada cosa; los colores, textos y tamaños
// estan en panelexportar.cpp (comentarios DISEÑO)
class PanelExportar : public QWidget
{
    Q_OBJECT   // necesario para tener señales

public:
    explicit PanelExportar(GestorTareas& gestor, QWidget *parent = nullptr);   // INTERFAZ: constructor (recibe el gestor)
    ~PanelExportar() override;   // destructor

    void ponerUsuario(const QString& nombre);   // nombre que va dentro del archivo

    void reiniciar();   // deja elegida "Todas las tareas"

    void acomodar(const QSize& tablero);   // la centra en el tablero

signals:
    void cerrarPedido();   // clic en la X, Cancelar o Esc

protected:
    bool eventFilter(QObject *objeto, QEvent *evento) override;   // clic en el recuadro de una opcion la elige

private:
    Ui::PanelExportar *ui;   // acceso a lo que esta en el .ui
    GestorTareas& gestor;   // INTERFAZ: el gestor de toda la app
    QString nombreUsuario;

    QFrame *opciones[4];   // los 4 recuadros de opciones
    QRadioButton *radios[4];   // sus botones redondos

    void aplicarDiseno();   // 1. DISEÑO
    void conectarBotones();   // 3. CONEXIONES

    int opcionElegida() const;   // cual esta marcada (0 a 3)

    void actualizarOpciones();   // pinta el borde de la elegida

    void exportar();   // guarda el archivo .json
};
