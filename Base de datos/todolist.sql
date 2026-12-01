-- =========================================================
-- BASE DE DATOS DEL TO-DO LIST
-- Coincide con las consultas de TareaDAO y UsuarioDAO.
--
-- Se carga con:  mariadb -u <usuario> -p todolist < Base de datos/todolist.sql
-- (o con Base de datos/configurar_mariadb.sh, que tambien crea el usuario)
--
-- utf8mb4: guarda acentos, ñ y cualquier caracter especial.
-- =========================================================

CREATE DATABASE IF NOT EXISTS todolist
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE todolist;

-- ---------- Cuentas ----------
-- La contrasena se guarda como hash SHA-256 (64 caracteres), nunca en texto.
-- El correo es UNIQUE: no puede haber dos cuentas con el mismo correo.
CREATE TABLE IF NOT EXISTS usuario (
    id_usuario  INT           NOT NULL AUTO_INCREMENT,
    nombre_usuario   VARCHAR(100)  NOT NULL,
    correo      VARCHAR(255)  NOT NULL,
    contrasena_hash  VARCHAR(255)  NOT NULL,
    PRIMARY KEY (id_usuario),
    UNIQUE KEY uq_usuario_correo (correo)
) ENGINE = InnoDB;

-- ---------- Tareas ----------
-- estado: 0 = Pendiente, 1 = En proceso, 2 = Completado
-- prioridad: ALTA = prioritaria, BAJA = no prioritaria
-- tipo: "Sin fecha limite" o "Con fecha limite" (la clase hija)
-- fecha_eliminacion: NULL = en el tablero; con fecha = en la papelera
CREATE TABLE IF NOT EXISTS tarea (
    id_tarea           INT            NOT NULL AUTO_INCREMENT,
    nombre             VARCHAR(100)   NOT NULL,
    descripcion        VARCHAR(1000)  NOT NULL DEFAULT '',
    fecha_creacion     DATE           NOT NULL,
    fecha_limite       DATE           NULL,
    prioridad          ENUM('ALTA', 'BAJA') NOT NULL DEFAULT 'BAJA',
    estado             TINYINT        NOT NULL DEFAULT 0,
    tipo               VARCHAR(30)    NOT NULL,
    fecha_eliminacion  DATETIME       NULL,
    PRIMARY KEY (id_tarea),
    CONSTRAINT ck_tarea_estado CHECK (estado BETWEEN 0 AND 2)
) ENGINE = InnoDB;

-- ---------- De quien es cada tarea ----------
-- Cada usuario solo ve y modifica sus propias tareas.
CREATE TABLE IF NOT EXISTS tarea_usuario (
    id_tarea    INT NOT NULL,
    id_usuario  INT NOT NULL,
    PRIMARY KEY (id_tarea, id_usuario),
    CONSTRAINT fk_tu_tarea   FOREIGN KEY (id_tarea)
        REFERENCES tarea (id_tarea) ON DELETE CASCADE,
    CONSTRAINT fk_tu_usuario FOREIGN KEY (id_usuario)
        REFERENCES usuario (id_usuario) ON DELETE CASCADE
) ENGINE = InnoDB;
