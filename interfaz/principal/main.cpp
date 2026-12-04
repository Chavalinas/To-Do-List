// PROGRAMA CON INTERFAZ (Qt) Y BASE DE DATOS (MariaDB / MySQL)

// --- Qt ---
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

// --- Pantallas ---
#include "ventanaprincipal.h"
#include "pantallasesion.h"
#include "pantallaregistro.h"

// --- Logica del To-Do List ---
#include "Gestor/GestorTareas.h"   
#include "Usuarios/Usuario.h"   

// --- Base de datos ---
#include <dotenv.h>   // lee el archivo .env
#include "Base de datos/basedao.h"            
#include "Base de datos/TareaDAO/tareadao.h" 
#include "Base de datos/UsuarioDAO/usuariodao.h"

#include <memory>
#include <stdexcept>

// --- BUSCAR EL ARCHIVO .env --- //
// busca el .env (datos de conexion) en la carpeta actual y subiendo desde el ejecutable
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

// --- MINI VENTANAS DE AVISO --- //
// DISEÑO: aviso cuando no hay conexion con la base de datos (QMessageBox)
static void avisarSinBase(QWidget *padre, const std::string& error)
{
    QMessageBox aviso(padre);
    aviso.setWindowTitle("Base de datos");   // titulo de la mini ventana
    aviso.setText("No se pudo conectar con la base de datos.");   // texto principal
    // texto chico de abajo (con el detalle del error)
    aviso.setInformativeText(
        "Revisa que MariaDB esté encendido y que el archivo .env tenga "
        "los datos correctos.\n\nDetalle: " + QString::fromStdString(error)
    );
    aviso.setIcon(QMessageBox::NoIcon);   // sin icono
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);   // un solo boton
    aviso.exec();   // la muestra y espera a que den Aceptar
}

// DISEÑO: aviso general de un solo boton
static void avisar(QWidget *padre, const QString& titulo, const QString& texto)
{
    QMessageBox aviso(padre);
    aviso.setWindowTitle(titulo);
    aviso.setText(texto);
    aviso.setIcon(QMessageBox::NoIcon);
    aviso.addButton("Aceptar", QMessageBox::AcceptRole);
    aviso.exec();
}

// --- PROGRAMA PRINCIPAL --- //
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);   // motor de Qt (siempre va primero)
    // DISEÑO: estilo Fusion con colores claros (se ve igual aunque la compu tenga tema oscuro)
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setPalette(QApplication::style()->standardPalette());

    // DISEÑO: estilos de escritura (letra Outfit en sus 4 grosores)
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

    app.setFont(QFont("Outfit"));   // la letra de toda la app

    // DISEÑO: globito que sale al pasar el cursor (tooltip)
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

    // --- CONEXION A LA BASE DE DATOS --- //
    QString rutaEnv = buscarArchivoEnv();
    if (!rutaEnv.isEmpty())
    {
        dotenv::init(QFile::encodeName(rutaEnv).constData());   // carga los datos del .env
    }

    BaseDAO db;   // la conexion
    TareaDAO tareas(db);   // guarda y lee tareas
    UsuarioDAO usuarios(db);   // guarda y lee usuarios

    bool conectadoAlInicio = db.conf_conexion();   // intenta conectarse desde el inicio

    // --- PANTALLAS --- //
    GestorTareas gestor;   // un solo gestor para toda la app

    // Tamaño de ventana
    VentanaPrincipal ventana(gestor);   // el tablero recibe el gestor
    ventana.resize(1672, 940);

    // Tamaño de inicio de la pantalla de inicio de sesion
    PantallaSesion sesion;
    sesion.resize(1672, 940);

    PantallaRegistro registro;   // toma el tamaño de la pantalla anterior

    // Pasa de una pantalla a otra en el mismo lugar y tamaño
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

    // Entra al tablero con las tareas de esa cuenta
    auto entrar = [&](QWidget& desde, const Usuario& usuario)
    {
        gestor.iniciarSesion(&tareas, usuario.obtenerId());   // el gestor usa la base y el usuario que entro

        if (!gestor.cargar())   // trae sus tareas (tablero y papelera)
        {
            avisar(&desde, "Base de datos", "No se pudieron cargar tus tareas.");
        }

        ventana.ponerUsuario(usuario);   // nombre y correo para "Mi cuenta"
        ventana.refrescar();   // dibuja las tarjetas
        cambiarPantalla(desde, ventana);
    };

    // --- INICIAR SESION --- //
    // clic en "Iniciar sesion"
    QObject::connect(&sesion, &PantallaSesion::inicioPedido,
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
    QObject::connect(&sesion, &PantallaSesion::registroPedido, [&]()
    {
        registro.limpiar();
        cambiarPantalla(sesion, registro);
    });

    // --- REGISTRATE --- //
    // clic en "Crear cuenta": la cuenta se guarda en la base y entra al tablero
    QObject::connect(&registro, &PantallaRegistro::registroPedido,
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
    QObject::connect(&registro, &PantallaRegistro::inicioSesionPedido, [&]()
    {
        sesion.limpiar();
        cambiarPantalla(registro, sesion);
    });

    // --- CERRAR SESION --- //
    // "Cerrar sesion" en "Mi cuenta": se borran los datos y regresa al login
    ventana.alCerrarSesion = [&]()
    {
        gestor.cerrarSesion();   // INTERFAZ: vacia la lista y olvida al usuario
        ventana.refrescar();
        sesion.limpiar();
        cambiarPantalla(ventana, sesion);
    };

    // --- ARRANQUE --- //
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
