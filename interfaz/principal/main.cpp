// =========================================================
// PROGRAMA CON INTERFAZ (Qt) Y BASE DE DATOS (MariaDB / MySQL)
//
// - Las cuentas se guardan en la tabla "usuario" (UsuarioDAO).
// - Las tareas de cada cuenta se guardan en "tarea" (TareaDAO).
// - Los datos de conexion salen del archivo .env (ver .env.example).
// - La logica es la misma que usa la consola (GestorTareas, ListaTareas...).
// =========================================================

// ---------- Qt ----------
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QMessageBox>
#include <QStyle>
#include <QStyleFactory>
#include <QTimer>

// ---------- Pantallas ----------
#include "ventanaprincipal.h"
#include "pantallasesion.h"
#include "pantallaregistro.h"

// ---------- Logica del To-Do List ----------
#include "Gestor/GestorTareas.h"   // INTERFAZ
#include "Usuarios/Usuario.h"   // INTERFAZ

// ---------- Base de datos ----------
#include <dotenv.h>                          // INTERFAZ: lee el archivo .env
#include "Base de datos/basedao.h"               // INTERFAZ: conexion (libreria MariaDB: mysql.h)
#include "Base de datos/TareaDAO/tareadao.h"   // INTERFAZ
#include "Base de datos/UsuarioDAO/usuariodao.h"   // INTERFAZ

#include <memory>
#include <stdexcept>

// Busca el archivo .env: primero en la carpeta desde donde se abrio el
// programa y luego subiendo desde la carpeta del ejecutable
// (interfaz/build/interfaz -> interfaz/build -> interfaz -> proyecto).
// Regresa la ruta, o "" si no lo encuentra.
static QString buscarArchivoEnv()
{
    QStringList carpetas;
    carpetas << QDir::currentPath();

    QDir carpeta(QCoreApplication::applicationDirPath());
    for (int nivel = 0; nivel < 5; nivel++)
    {
        carpetas << carpeta.absolutePath();
        if (!carpeta.cdUp())
        {
            break;
        }
    }

    for (const QString& ruta : carpetas)
    {
        QFileInfo env(QDir(ruta).filePath(".env"));
        if (env.isFile())
        {
            return env.absoluteFilePath();
        }
    }

    return QString();
}

// Aviso cuando no se puede hablar con la base de datos.
static void avisarSinBase(QWidget *padre, const std::string& error)
{
    QMessageBox aviso(padre);
    aviso.setWindowTitle("Base de datos");
    aviso.setText("No se pudo conectar con la base de datos.");
    aviso.setInformativeText(
        "Revisa que MariaDB esté encendido y que el archivo .env tenga "
        "los datos correctos.\n\nDetalle: " + QString::fromStdString(error)
    );
    aviso.setIcon(QMessageBox::NoIcon);
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);
    aviso.exec();
}

// Aviso de un solo boton.
static void avisar(QWidget *padre, const QString& titulo, const QString& texto)
{
    QMessageBox aviso(padre);
    aviso.setWindowTitle(titulo);
    aviso.setText(texto);
    aviso.setIcon(QMessageBox::NoIcon);
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);
    aviso.exec();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Estilo "Fusion" con colores claros: asi la interfaz se ve igual en
    // cualquier compu, aunque el sistema tenga un tema oscuro (como Darkly).
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(QApplication::style()->standardPalette());

    // Letra Outfit (incluida en el proyecto, se ve igual en cualquier compu).
    // Un archivo por cada grosor que usa el estilo (400, 500, 600 y 700).
    const char* fuentes[] = {
        ":/fuentes/Outfit-Regular.ttf",
        ":/fuentes/Outfit-Medium.ttf",
        ":/fuentes/Outfit-SemiBold.ttf",
        ":/fuentes/Outfit-Bold.ttf"
    };

    for (const char* fuente : fuentes)
    {
        QFontDatabase::addApplicationFont(fuente);
    }

    app.setFont(QFont("Outfit"));

    // Los colores y tamaños estan en ventanaprincipal.ui (hoja de estilo).
    // Aqui solo va el globo de ayuda, porque es una ventanita aparte.
    app.setStyleSheet(
        "QToolTip {"
        "  font-family: \"Outfit\";"
        "  color: #3B1E16;"
        "  background: #FFF9F4;"
        "  border: 1px solid #E2CDBE;"
        "  padding: 6px 8px;"
        "  font-size: 16px;"
        "}"
    );

    // ---------- Base de datos ----------
    // Variables DB_HOST, DB_USER, DB_PASSWORD, DB_NAME y DB_PORT.
    QString rutaEnv = buscarArchivoEnv();
    if (!rutaEnv.isEmpty())
    {
        dotenv::init(QFile::encodeName(rutaEnv).constData());   // INTERFAZ
    }

    BaseDAO db;   // INTERFAZ
    TareaDAO tareas(db);   // INTERFAZ
    UsuarioDAO usuarios(db);   // INTERFAZ

    // Se intenta conectar desde el inicio; si MariaDB todavia no esta
    // encendido, se vuelve a intentar al iniciar sesion o registrarse.
    bool conectadoAlInicio = db.conf_conexion();   // INTERFAZ

    // Un solo gestor para todo el programa: al iniciar sesion se cambia
    // a la cuenta que entro y se cargan sus tareas de la base.
    GestorTareas gestor;   // INTERFAZ

    VentanaPrincipal ventana(gestor);   // INTERFAZ
    ventana.resize(1672, 940);

    // Primero se inicia sesion; sin sesion no se entra al tablero.
    PantallaSesion sesion;
    sesion.resize(1672, 940);

    PantallaRegistro registro;

    // Pasa de una pantalla a otra en el mismo lugar y tamaño.
    auto cambiarPantalla = [](QWidget& desde, QWidget& hacia)
    {
        hacia.setGeometry(desde.geometry());
        if (desde.isMaximized())
        {
            hacia.showMaximized();
        }
        else
        {
            hacia.show();
        }
        desde.hide();
    };

    // Entra al tablero con las tareas de esa cuenta (tablero y papelera).
    auto entrar = [&](QWidget& desde, const Usuario& usuario)
    {
        gestor.iniciarSesion(&tareas, usuario.obtenerId());   // INTERFAZ

        if (!gestor.cargar())   // INTERFAZ
        {
            avisar(&desde, "Base de datos", "No se pudieron cargar tus tareas.");
        }

        ventana.ponerUsuario(usuario);
        ventana.refrescar();
        cambiarPantalla(desde, ventana);
    };

    // ---------- Iniciar sesion ----------
    // Solo entran las cuentas que estan en la base de datos.
    QObject::connect(&sesion, &PantallaSesion::inicioPedido,
                     [&](const QString& correo, const QString& contrasena)
    {
        if (!db.asegurarConexion())   // INTERFAZ
        {
            avisarSinBase(&sesion, db.ultimoError());   // INTERFAZ
            return;
        }

        std::unique_ptr<Usuario> usuario = usuarios.iniciarSesion(   // INTERFAZ
            correo.toStdString(), contrasena.toStdString()
        );

        if (!usuario)
        {
            sesion.mostrarErrorSesion("Correo o contraseña incorrectos");
            return;
        }

        entrar(sesion, *usuario);
    });

    QObject::connect(&sesion, &PantallaSesion::registroPedido, [&]()
    {
        registro.limpiar();
        cambiarPantalla(sesion, registro);
    });

    // ---------- Registrate ----------
    // La cuenta nueva se guarda en la base de datos y entra al tablero.
    QObject::connect(&registro, &PantallaRegistro::registroPedido,
                     [&](const QString& nombre, const QString& correo,
                         const QString& contrasena)
    {
        if (!db.asegurarConexion())   // INTERFAZ
        {
            avisarSinBase(&registro, db.ultimoError());   // INTERFAZ
            return;
        }

        // No puede haber dos cuentas con el mismo correo.
        if (usuarios.existeCorreo(correo.toStdString()))   // INTERFAZ
        {
            registro.mostrarErrorCorreo("Correo ya existente");
            return;
        }

        int id = usuarios.registrar(   // INTERFAZ
            nombre.toStdString(), correo.toStdString(), contrasena.toStdString()
        );

        if (id == -1)
        {
            avisar(&registro, "Crear cuenta",
                   "No se pudo crear la cuenta. Inténtalo de nuevo.");
            return;
        }

        try
        {
            entrar(registro, Usuario(id, nombre.trimmed().toStdString(),   // INTERFAZ
                                     correo.trimmed().toStdString()));
        }
        catch (const std::invalid_argument& e)
        {
            avisar(&registro, "Crear cuenta", QString::fromStdString(e.what()));
        }
    });

    QObject::connect(&registro, &PantallaRegistro::inicioSesionPedido, [&]()
    {
        sesion.limpiar();
        cambiarPantalla(registro, sesion);
    });

    // ---------- Cerrar sesion ----------
    // "Cerrar sesión" en el panel "Mi cuenta": se sueltan los datos de la
    // cuenta y se regresa a la pantalla de inicio de sesion.
    ventana.alCerrarSesion = [&]()
    {
        gestor.cerrarSesion();   // INTERFAZ
        ventana.refrescar();
        sesion.limpiar();
        cambiarPantalla(ventana, sesion);
    };

    sesion.show();

    // Si no se pudo conectar al abrir, se avisa una vez.
    if (!conectadoAlInicio)
    {
        QTimer::singleShot(0, &sesion, [&]()
        {
            avisarSinBase(&sesion, db.ultimoError());   // INTERFAZ
        });
    }

    int resultado = app.exec();

    db.desconectar();   // INTERFAZ

    return resultado;
}
