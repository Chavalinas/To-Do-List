<div align="center">

<img src="interfaz/iconos/app/todolist.png" alt="Icono de To-Do List" width="110">

# To-Do List
### Haz espacio para tus ideas.

Organiza tus pendientes, establece prioridades y visualiza tu avance.

**C++ · Qt · MariaDB**

[Sobre el proyecto](#-sobre-el-proyecto) ·
[Funcionalidades](#-funcionalidades) ·
[Instalación](#-instalación-y-ejecución) ·
[Equipo](#-equipo)

</div>

---

## ✦ Sobre el proyecto

**To-Do List** es una aplicación de escritorio para administrar tareas mediante un tablero con tres estados: **pendiente, en proceso y completado**. Permite organizar actividades con prioridad y fecha límite, consultar el progreso y exportar información a JSON.

Desarrollada para la asignatura de **Programación Orientada a Objetos**, integra una interfaz gráfica en Qt, lógica en C++ y almacenamiento de usuarios y tareas en MariaDB. También incluye una versión de consola.

<details>
<summary><strong>Conceptos de programación aplicados</strong></summary>

- **Clases y objetos:** representación de tareas, fechas, usuarios y gestores.
- **Encapsulamiento:** acceso controlado a los datos mediante métodos.
- **Herencia:** especialización de `Tarea` en tareas con y sin fecha límite.
- **Polimorfismo:** comportamiento específico mediante métodos virtuales.
- **Sobrecarga:** constructores y operadores para trabajar con fechas y tareas.
- **Punteros inteligentes:** administración de objetos mediante `std::unique_ptr`.
- **Excepciones y validaciones:** control de entradas y situaciones de error.
- **Modularización:** separación entre interfaz, lógica y acceso a datos.
- **Archivos:** generación y almacenamiento de documentos JSON.
- **Control de versiones:** colaboración mediante Git y GitHub.

</details>

<!-- Añadir aquí una captura real:
![Tablero principal](docs/imagenes/tablero.png)
-->

---

## ✦ Funcionalidades

### ✓ Gestión de tareas

- Crear, consultar y editar tareas.
- Añadir descripción, prioridad y fecha límite.
- Mover tareas entre los tres estados mediante arrastrar y soltar.
- Identificar fechas vencidas.
- Consultar todos los datos de una tarea al seleccionarla.

### ↺ Papelera

- Enviar tareas a la papelera.
- Seleccionar y recuperar tareas conservando su estado.
- Eliminar tareas permanentemente con confirmación.

### ◷ Seguimiento

- Contadores por estado.
- Barra de progreso y resumen de tareas completadas.
- Cuatro tarjetas completas visibles por columna.
- Desplazamiento independiente para consultar las demás tareas.

### ♙ Cuenta de usuario

- Registro e inicio de sesión.
- Consulta del nombre y correo de la cuenta.
- Almacenamiento de las tareas asociadas a cada usuario.
- Cierre de sesión.

### ↓ Exportación a JSON

| Opción | Información exportada |
|---|---|
| Todas las tareas | Tareas del tablero en cualquier estado. |
| Tareas prioritarias | Tareas marcadas como prioritarias. |
| Tareas con fecha límite | Tareas que tienen una fecha límite asignada. |
| Prioritarias con fecha límite | Tareas que cumplen ambas condiciones. |

La exportación considera las tareas del usuario identificado y excluye las que están en la papelera.

---

## ✦ Validaciones

| Campo o situación | Regla |
|---|---|
| **Título** | Obligatorio; no acepta un texto vacío ni formado únicamente por espacios. |
| **Longitud del título** | Máximo de 100 caracteres. |
| **Descripción** | Opcional, con un máximo de 1,000 caracteres. |
| **Límites de escritura** | En la interfaz se impide seguir escribiendo al alcanzar el límite. |
| **Fecha límite** | Opcional; al activarla debe indicarse una fecha válida. |
| **Fechas** | Se comprueban los días del mes y los años bisiestos. Se permiten fechas pasadas. |
| **Vencimiento** | Una fecha anterior a hoy se considera vencida; una fecha de hoy todavía es válida. |
| **Prioridad** | Opcional; si no se selecciona, la tarea se guarda como no prioritaria. |
| **Registro** | Nombre, correo y contraseña obligatorios. |
| **Correo** | Debe tener un formato válido y no estar registrado previamente. |
| **Contraseña** | Mínimo de ocho caracteres. |
| **Inicio de sesión** | Se comprueban las credenciales antes de permitir el acceso. |
| **Eliminación permanente** | Requiere confirmación del usuario. |
| **Progreso** | Excluye la papelera y evita dividir entre cero cuando no hay tareas. |
| **Errores** | Se controlan fallos de entrada, conexión, almacenamiento y exportación. |

---

## ✦ Estructura del proyecto

El proyecto separa **la lógica del programa**, **el acceso a datos** y **la interfaz gráfica**.

Las tablas agrupan archivos relacionados para facilitar su consulta.

<details>
<summary><strong>📁 codigo — Lógica del programa</strong></summary>

### Clases de tareas

| Archivo | Descripción |
|---|---|
| `Clases Tareas/Tarea.h` | Declara la clase abstracta y el comportamiento común de las tareas. |
| `Clases Tareas/Tarea.cpp` | Implementa los datos, las validaciones y las operaciones comunes. |
| `Clases Tareas/TareaSinFecha.h` | Declara las tareas que no tienen fecha límite. |
| `Clases Tareas/tarea_sin_fecha.cpp` | Implementa el comportamiento de las tareas sin vencimiento. |
| `Clases Tareas/TareaConFecha.h` | Declara las tareas con fecha límite. |
| `Clases Tareas/tarea_con_fecha.cpp` | Implementa el manejo de la fecha límite y el vencimiento. |
| `Clases Tareas/fecha.h` | Declara la representación y las operaciones de una fecha. |
| `Clases Tareas/fecha.cpp` | Implementa validaciones, conversiones y comparaciones de fechas. |

### Administración y exportación

| Archivo | Descripción |
|---|---|
| `Lista de tareas/Listatareas.h` | Declara la colección y las operaciones sobre las tareas. |
| `Lista de tareas/Listatareas.cpp` | Implementa búsquedas, modificaciones, filtros y contadores. |
| `Gestor/GestorTareas.h` | Define la coordinación entre la lógica y el almacenamiento. |
| `Gestor/GestorTareas.cpp` | Implementa las operaciones solicitadas por el menú o la interfaz. |
| `Exportar/Exportador.h` | Declara las funciones de exportación. |
| `Exportar/Exportador.cpp` | Genera y guarda los archivos JSON. |

### Usuarios y consola

| Archivo | Descripción |
|---|---|
| `Usuarios/Usuario.h` | Declara los datos de la cuenta de usuario. |
| `Usuarios/Usuario.cpp` | Implementa su construcción y validación. |
| `menu/menu.h` | Declara el menú de administración de tareas. |
| `menu/Menu.cpp` | Implementa las opciones y la interacción por consola. |
| `menu/menusesion.h` | Declara el menú de acceso a cuentas. |
| `menu/menusesion.cpp` | Implementa las opciones de registro e inicio de sesión. |
| `menu/main_sin_bd.cpp` | Inicia la versión de consola que trabaja en memoria. |
| `To-do list.cpp` | Punto de entrada de la versión de consola con base de datos. |

### Validaciones, mensajes y pruebas

| Archivo | Descripción |
|---|---|
| `Validaciones y Mensajes/Validaciones.h` | Declara las funciones de validación y lectura de datos. |
| `Validaciones y Mensajes/Validaciones.cpp` | Implementa la comprobación de entradas. |
| `Validaciones y Mensajes/mensajes.h` | Declara las funciones de presentación de mensajes. |
| `Validaciones y Mensajes/mensajes.cpp` | Centraliza los mensajes de consola. |
| `Validaciones y Mensajes/Pruebas.cpp` | Contiene las comprobaciones de la lógica del programa. |

</details>

<details>
<summary><strong>📁 Base de datos — Conexión y persistencia</strong></summary>

| Archivo | Descripción |
|---|---|
| `basedao.h` | Declara la clase base de acceso a la base de datos. |
| `basedao.cpp` | Implementa el establecimiento y cierre de la conexión. |
| `config_mysql.h` | Declara la configuración de acceso al servidor. |
| `config_mysql.cpp` | Implementa la lectura y preparación de la configuración. |
| `repositoriotareas.h` | Define el contrato de almacenamiento utilizado por el gestor. |
| `TareaDAO/tareadao.h` | Declara las operaciones de acceso a los registros de tareas. |
| `TareaDAO/tareadao.cpp` | Implementa las consultas y modificaciones de tareas. |
| `UsuarioDAO/usuariodao.h` | Declara las operaciones de acceso a usuarios. |
| `UsuarioDAO/usuariodao.cpp` | Implementa las operaciones de registro y consulta de cuentas. |
| `todolist.sql` | Contiene el esquema SQL del proyecto. |
| `configurar_mariadb.sh` | Script de apoyo para preparar MariaDB en Linux. |

</details>

<details>
<summary><strong>📁 interfaz — Aplicación gráfica en Qt</strong></summary>

Cada carpeta es una parte de la interfaz. Dentro de cada `.cpp` el código va en el mismo orden: **1. Diseño** (colores, textos y tamaños de cada apartado), **2. Animaciones**, **3. Conexiones** (botones) y **4. Funciones**. Los `.ui` solo indican dónde va cada elemento; todo el diseño está en el `.cpp`.

### Main

| Archivo | Descripción |
|---|---|
| `Main/main.cpp` | Diseño general de la app, conexión con la base de datos (`.env`) y cambio entre pantallas. |
| `Main/herramientas.h` | Declara las herramientas compartidas: `EtiquetaRecortada`, avisos y escala de la ventana. |
| `Main/herramientas.cpp` | Recorta textos con "...", muestra mini ventanas de aviso y ajusta medidas al tamaño de la ventana. |

### Pantalla principal

| Archivo | Descripción |
|---|---|
| `Pantalla principal/pantallaprincipal.h` | Declara el tablero y sus botones (Mi cuenta, Nueva tarea, Papelera, Exportar). |
| `Pantalla principal/pantallaprincipal.cpp` | Diseño del tablero y de las tarjetas, sus animaciones, el movimiento de tareas y los botones. |
| `Pantalla principal/pantallaprincipal.ui` | Define la distribución del tablero. |

### Añadir tarea

| Archivo | Descripción |
|---|---|
| `Añadir tarea/panelanadirtarea.h` | Declara el formulario de creación y edición. |
| `Añadir tarea/panelanadirtarea.cpp` | Diseño del formulario y del calendario, captura y validación de los datos. |
| `Añadir tarea/panelanadirtarea.ui` | Define la distribución del formulario. |

### Inicio y registro de sesion

| Archivo | Descripción |
|---|---|
| `Inicio y registro de sesion/sesion.h` | Declara las pantallas de inicio de sesión y de registro. |
| `Inicio y registro de sesion/sesion.cpp` | Diseño compartido por las dos pantallas, sus animaciones y la validación de los campos. |
| `Inicio y registro de sesion/pantallainiciarsesion.ui` | Define la distribución del inicio de sesión. |
| `Inicio y registro de sesion/pantallaregistrarse.ui` | Define la distribución del registro. |

### Papelera

| Archivo | Descripción |
|---|---|
| `Papelera/panelpapelera.h` | Declara el panel de tareas eliminadas. |
| `Papelera/panelpapelera.cpp` | Diseño de la papelera, selección, recuperación y eliminación. |
| `Papelera/panelpapelera.ui` | Define la distribución de la papelera. |

### Exportacion

| Archivo | Descripción |
|---|---|
| `Exportacion/panelexportar.h` | Declara el panel de exportación. |
| `Exportacion/panelexportar.cpp` | Diseño de las opciones, selección del filtro y exportación a JSON. |
| `Exportacion/panelexportar.ui` | Define la distribución de las opciones. |

### Mi cuenta

| Archivo | Descripción |
|---|---|
| `Mi cuenta/panelmicuenta.h` | Declara el panel "Mi cuenta". |
| `Mi cuenta/panelmicuenta.cpp` | Diseño del panel, nombre y correo, y el botón "Cerrar sesión". |
| `Mi cuenta/panelmicuenta.ui` | Define la distribución del panel. |

### Recursos y compilación

| Archivo o carpeta | Descripción |
|---|---|
| `CMakeLists.txt` | Configura la compilación de la interfaz y sus dependencias. |
| `recursos.qrc` | Registra los recursos utilizados por Qt. |
| `iconos/` | Contiene los iconos de la interfaz y de la aplicación. |
| `fuentes/` | Contiene las fuentes utilizadas por el diseño. |

</details>

<details>
<summary><strong>📄 Archivos generales y dependencias</strong></summary>

| Archivo | Descripción |
|---|---|
| `xmake.lua` | Define los objetivos de consola y pruebas. |
| `To-do List.slnx` | Archivo de solución para Visual Studio. |
| `To-do List.vcxproj` | Configuración del proyecto de C++ para Visual Studio. |
| `.env.example` | Plantilla de las variables de configuración. |
| `.gitignore` | Define los archivos que Git debe ignorar. |
| `include/laserpants/dotenv/dotenv.h` | Dependencia para cargar variables desde un archivo `.env`. |
| `README.md` | Introducción y guía de uso del repositorio. |

El archivo `.env` se configura localmente y no debe contenerse en los archivos publicados del repositorio.

</details>

---

## ✦ Instalación y ejecución

### 1. Requisitos

- Compilador de C++ compatible con el proyecto.
- Qt y Qt Creator para trabajar con la interfaz.
- CMake para compilar la aplicación gráfica.
- Xmake para compilar la consola y las pruebas.
- MariaDB y su biblioteca de desarrollo.
- Git para descargar el repositorio.

### 2. Descargar el proyecto

La rama `MAIN` contiene la versión integrada de la aplicación.

```bash
git clone --branch MAIN https://github.com/Chavalinas/To-Do-List.git
cd To-Do-List
```

También puedes descargarla desde GitHub mediante **Code → Download ZIP**, teniendo seleccionada la rama `MAIN`.

### 3. Configurar la conexión

Copia la plantilla de configuración:

```bash
cp .env.example .env
```

Edita `.env` con los datos de tu servidor y la base de datos. Conserva los nombres de las variables definidos en la plantilla.

<details>
<summary><strong>Preparar y consultar la base de datos desde la terminal</strong></summary>

Con MariaDB instalado y en ejecución, abre el cliente:

```bash
mariadb -u <usuario> -p
```

Introduce la contraseña cuando se solicite.

Para importar el esquema del proyecto, desde el cliente de MariaDB utiliza la ruta absoluta al archivo SQL:

```sql
SOURCE /ruta/al/To-Do-List/Base de datos/todolist.sql;
```

Para consultar las bases y las tablas:

```sql
SHOW DATABASES;
USE nombre_de_la_base;
SHOW TABLES;
```

Para revisar la estructura o los registros de una tabla:

```sql
DESCRIBE nombre_de_la_tabla;
SELECT * FROM nombre_de_la_tabla LIMIT 10;
```

Para salir:

```sql
EXIT;
```

Sustituye los nombres de ejemplo por los definidos en `todolist.sql`.

</details>

<details>
<summary><strong>Compilar y ejecutar la interfaz gráfica</strong></summary>

Desde la raíz del repositorio:

```bash
cmake -S interfaz -B interfaz/build
cmake --build interfaz/build -j2
```

Para abrirla desde Qt Creator:

1. Abre **Qt Creator**.
2. Selecciona **Abrir archivo o proyecto**.
3. Elige `interfaz/CMakeLists.txt`.
4. Selecciona un kit compatible con Qt.
5. Configura, compila y ejecuta el proyecto.

También puedes ejecutar desde la terminal el binario generado dentro de la carpeta de compilación:

```bash
./interfaz/build/<nombre_del_ejecutable>
```

El nombre del ejecutable corresponde al objetivo definido en `interfaz/CMakeLists.txt`. Para abrir un ejecutable ya compilado, utiliza su ruta y conserva disponible la configuración de conexión.

</details>

<details>
<summary><strong>Compilar y ejecutar la versión de consola</strong></summary>

**Con base de datos:**

```bash
xmake build todo
xmake run todo
```

**Sin base de datos:**

```bash
xmake build todo_sin_bd
xmake run todo_sin_bd
```

La versión sin base de datos mantiene las tareas en memoria durante la ejecución.

**Pruebas:**

```bash
xmake build pruebas
xmake run pruebas
```

</details>

<details>
<summary><strong>Abrir el proyecto en un editor</strong></summary>

**Visual Studio Code**

Desde la carpeta del proyecto:

```bash
code .
```

**Qt Creator**

Abre el archivo `interfaz/CMakeLists.txt`.

**Visual Studio en Windows**

Abre la solución `To-do List.slnx`. Configura las dependencias y las rutas de MariaDB o MySQL según tu instalación antes de compilar.

</details>

---

## ✦ Tecnologías utilizadas

<p align="center">
  <img src="https://cdn.jsdelivr.net/gh/devicons/devicon@latest/icons/cplusplus/cplusplus-original.svg" width="52" height="52" alt="C++" title="C++">
  &nbsp;&nbsp;
  <img src="https://cdn.jsdelivr.net/gh/devicons/devicon@latest/icons/qt/qt-original.svg" width="52" height="52" alt="Qt" title="Qt">
  &nbsp;&nbsp;
  <img src="https://cdn.jsdelivr.net/gh/devicons/devicon@latest/icons/mariadb/mariadb-original.svg" width="52" height="52" alt="MariaDB" title="MariaDB">
  &nbsp;&nbsp;
  <img src="https://cdn.jsdelivr.net/gh/devicons/devicon@latest/icons/git/git-original.svg" width="52" height="52" alt="Git" title="Git">
  &nbsp;&nbsp;
  <img src="https://cdn.simpleicons.org/github/8B8B8B" width="52" height="52" alt="GitHub" title="GitHub">
</p>

---

## ✦ Equipo

| Integrante | Participación |
|---|---|
| **Paulina Cancino Vichi** | Diseño de la interfaz gráfica. |
| **Camila Andrea Jaimes Martínez** | Diseño de la base de datos. |
| **Ary Gabriela de la Cruz Peralta** | Manejo de excepciones, validaciones y exportación de tareas. |
| **Sofia Watts Feria** | Lógica y desarrollo del código y del programa. |

---

## 🎓 Información académica

**Universidad Autónoma de Guadalajara · Campus Tabasco**

Ingeniería en Software y Minería de Datos  
**Asignatura:** Programación Orientada a Objetos  
**Docente:** Manuel Balderas  
**Entrega:** Proyecto final del tercer parcial

---

<div align="center">

**To-Do List**  
Una tarea a la vez.

</div>
