// PROGRAMA CON INTERFAZ (Qt) Y BASE DE DATOS (MariaDB / MySQL) ---------------
// las herramientas que usan todas las pantallas estan en herramientas.cpp

//Qt
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QStyle>
#include <QStyleFactory>
#include <QTimer>

//Pantallas
#include "pantallaprincipal.h"   // carpeta "Pantalla principal"
#include "sesion.h"   // carpeta "Inicio y registro de sesion"
#include "herramientas.h"

//Logica del To-Do List
#include "Gestor/GestorTareas.h"
#include "Usuarios/Usuario.h"

//Base de datos
#include <dotenv.h>   // lee el archivo .env
#include "Base de datos/basedao.h"
#include "Base de datos/TareaDAO/tareadao.h"
#include "Base de datos/UsuarioDAO/usuariodao.h"

#include <memory>
#include <stdexcept>


// 1. DISEÑO DE TODA LA APP

// DISEÑO: fuentes descargadas
static const char *FUENTES[] = {
    ":/fuentes/Outfit-Regular.ttf",
    ":/fuentes/Outfit-Medium.ttf",
    ":/fuentes/Outfit-SemiBold.ttf",
    ":/fuentes/Outfit-Bold.ttf"
};

// DISEÑO: Mini ventana de el contenido de una tarea al pasar el cursor
static const char *ESTILO_GLOBITO =
    "QToolTip {"
    "  font-family: \"Outfit\";"   // texto: letra
    "  color: #3B1E16;"   // colores: texto cafe oscuro
    "  background: #FFF9F4;"   // colores: fondo crema
    "  border: 1px solid #E2CDBE;"   // tamaño y forma: borde beige
    "  padding: 6px 8px;"   // tamaño y forma: espacio entre el borde y el texto
    "  font-size: 16px;"   // texto: tamaño
    "}";

// DISEÑO: tamaño de la ventana al abrir
static const int ANCHO_VENTANA = 1672;
static const int ALTO_VENTANA = 940;

static void aplicarDisenoGeneral(QApplication& app)
{
    // DISEÑO: funciones para que el estilo sea igual en Windows, Linux y Mac
    QApplication::setStyle(QStyleFactory::create("Fusion")); //fusion = estilo
    QApplication::setPalette(QApplication::style()->standardPalette());

    // letra de toda la app
    for (const char* fuente : FUENTES)
    {
        QFontDatabase::addApplicationFont(fuente);
    }

    app.setFont(QFont("Outfit"));

    // globito (tooltip)
    app.setStyleSheet(ESTILO_GLOBITO);
}


// 2. HERRAMIENTAS DE CONEXION (base de datos)

//busca el archivo de la conexion con la base de datos
static QString buscarArchivoEnv()
{
    QStringList carpetas;
    carpetas << QDir::currentPath();   // primero, la carpeta desde donde se abrio la app

    QDir carpeta(QCoreApplication::applicationDirPath());   // carpeta donde esta el ejecutable
    for (int nivel = 0; nivel < 5; nivel++)
    {
        carpetas << carpeta.absolutePath();
        if (!carpeta.cdUp())   // sube una carpeta (si ya no se puede, para)
        {
            break;
        }
    }

    for (const QString& ruta : carpetas)
    {
        QFileInfo env(QDir(ruta).filePath(".env"));
        if (env.isFile())   // si existe, regresa su ruta completa
        {
            return env.absoluteFilePath();
        }
    }

    return QString();   // no lo encontro: regresa vacio
}

// carga los datos del .env (si existe)
static void cargarArchivoEnv()
{
    QString rutaEnv = buscarArchivoEnv();
    if (!rutaEnv.isEmpty())
    {
        dotenv::init(QFile::encodeName(rutaEnv).constData());
    }
}

// DISEÑO: aviso cuando no hay conexion con la base de datos
static void avisarSinBase(QWidget *padre, const std::string& error)
{
    avisar(padre, "Base de datos", "No se pudo conectar con la base de datos.",
           "Revisa que MariaDB esté encendido y que el archivo .env tenga "
           "los datos correctos.\n\nDetalle: " + QString::fromStdString(error));
}


// 3. CAMBIO DE PANTALLAS

// pasa de una pantalla a otra en el mismo lugar y tamaño
// (parece una sola ventana que cambia de contenido)
static void cambiarPantalla(QWidget& desde, QWidget& hacia)
{
    hacia.setGeometry(desde.geometry());   // misma posicion y tamaño

    if (desde.isMaximized())
    {
        hacia.showMaximized();
    }
    else
    {
        hacia.show();
    }

    desde.hide();
}


// 4. PROGRAMA PRINCIPAL
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);   // motor de Qt

    aplicarDisenoGeneral(app);   // 1. DISEÑO DE TODA LA APP

    //CONEXION A LA BASE DE DATOS
    cargarArchivoEnv();

    BaseDAO db;   // la conexion
    TareaDAO tareas(db);   // guarda y lee tareas
    UsuarioDAO usuarios(db);   // guarda y lee usuarios

    bool conectadoAlInicio = db.conf_conexion();   // intenta conectarse desde el inicio

    //PANTALLAS
    GestorTareas gestor;   // un solo gestor para toda la app

    PantallaPrincipal ventana(gestor);   // el tablero recibe el gestor
    ventana.resize(ANCHO_VENTANA, ALTO_VENTANA);

    PantallaIniciarSesion sesion;
    sesion.resize(ANCHO_VENTANA, ALTO_VENTANA);

    PantallaRegistrarse registro;   // toma el tamaño de la pantalla anterior

    // PANTALLA PRINCIPAL  (carpeta "Pantalla principal") ---------------
    // entra al tablero con las tareas de esa cuenta
    auto entrar = [&](QWidget& desde, const Usuario& usuario)
    {
        gestor.iniciarSesion(&tareas, usuario.obtenerId());   // INTERFAZ: el gestor usa la base y el usuario que entro

        if (!gestor.cargar())   // INTERFAZ: trae sus tareas (tablero y papelera)
        {
            avisar(&desde, "Base de datos", "No se pudieron cargar tus tareas.");
        }

        ventana.ponerUsuario(usuario);   // nombre y correo para "Mi cuenta"
        ventana.refrescar();   // dibuja las tarjetas
        cambiarPantalla(desde, ventana);
    };

    // MI CUENTA  (carpeta "Mi cuenta")
    // "Cerrar sesion": se borran los datos y regresa al login
    ventana.alCerrarSesion = [&]()
    {
        gestor.cerrarSesion();   // INTERFAZ: vacia la lista y olvida al usuario
        ventana.refrescar();
        sesion.limpiar();
        cambiarPantalla(ventana, sesion);
    };

    // AÑADIR TAREA, PAPELERA Y EXPORTACION
    // no se conectan aqui: viven dentro del tablero
    // y sus botones se conectan en pantallaprincipal.cpp

    // INICIAR SESION  (carpeta "Inicio y registro de sesion")
    // clic en "Iniciar sesion"
    QObject::connect(&sesion, &PantallaIniciarSesion::inicioPedido,
                     [&](const QString& correo, const QString& contrasena)
    {
        if (!db.asegurarConexion())   // revisa la conexion (si se cayo, reconecta)
        {
            avisarSinBase(&sesion, db.ultimoError());
            return;
        }

        std::unique_ptr<Usuario> usuario = usuarios.iniciarSesion(   // busca la cuenta en la base
            correo.toStdString(), contrasena.toStdString()
        );

        if (!usuario)   // no existe o la contraseña esta mal
        {
            sesion.mostrarErrorSesion("Correo o contraseña incorrectos");
            return;
        }

        entrar(sesion, *usuario);   // correcto: entra al tablero
    });

    // clic en "Registrate": pasa a la pantalla de registro
    QObject::connect(&sesion, &PantallaIniciarSesion::registroPedido, [&]()
    {
        registro.limpiar();
        cambiarPantalla(sesion, registro);
    });

    // REGISTRARSE  (carpeta "Inicio y registro de sesion")
    // clic en "Crear cuenta": la cuenta se guarda en la base y entra al tablero
    QObject::connect(&registro, &PantallaRegistrarse::registroPedido,
                     [&](const QString& nombre, const QString& correo,
                         const QString& contrasena)
    {
        if (!db.asegurarConexion())   // INTERFAZ
        {
            avisarSinBase(&registro, db.ultimoError());   // INTERFAZ
            return;
        }

        if (usuarios.existeCorreo(correo.toStdString()))   // INTERFAZ: no puede haber dos cuentas con el mismo correo
        {
            registro.mostrarErrorCorreo("Correo ya existente");
            return;
        }

        int id = usuarios.registrar(   // INTERFAZ: guarda la cuenta nueva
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
            entrar(registro, Usuario(id, nombre.trimmed().toStdString(),   // INTERFAZ: entra directo al tablero
                                     correo.trimmed().toStdString()));
        }
        catch (const std::invalid_argument& e)
        {
            avisar(&registro, "Crear cuenta", QString::fromStdString(e.what()));
        }
    });

    // clic en "Inicia sesion": regresa al login
    QObject::connect(&registro, &PantallaRegistrarse::inicioSesionPedido, [&]()
    {
        sesion.limpiar();
        cambiarPantalla(registro, sesion);
    });

    //ARRANQUE
    sesion.show();   // lo primero que se ve es el login

    // si no se pudo conectar al abrir, se avisa una vez
    if (!conectadoAlInicio)
    {
        QTimer::singleShot(0, &sesion, [&]()
        {
            avisarSinBase(&sesion, db.ultimoError());   // INTERFAZ
        });
    }

    int resultado = app.exec();   // espera clics y teclas hasta que se cierra la app

    db.desconectar();   // INTERFAZ: al cerrar, se cierra la conexion

    return resultado;
}
