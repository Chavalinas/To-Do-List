#!/usr/bin/env bash
# =========================================================
# Deja lista la base de datos del To-Do List (Linux con MariaDB).
# Se corre UNA vez, en una terminal, desde la carpeta del proyecto:
#
#     bash "Base de datos/configurar_mariadb.sh"
#
# Pide la contraseña de sudo. Hace:
#   1. Prepara MariaDB si nunca se ha usado (mariadb-install-db).
#   2. Lo enciende y lo deja encendido al prender la computadora.
#   3. Crea la base "todolist", sus tablas y el usuario del .env.
#
# Se puede correr otra vez sin problema: no borra nada que ya exista.
# =========================================================
set -euo pipefail

CARPETA="$(cd "$(dirname "$0")/.." && pwd)"
ENV="$CARPETA/.env"
SQL="$CARPETA/Base de datos/todolist.sql"

if [[ ! -f "$ENV" ]]; then
    echo "No existe $ENV. Copia .env.example como .env y pon una contraseña."
    exit 1
fi

# Lee DB_USER, DB_PASSWORD y DB_NAME del .env
leer() { grep -E "^$1=" "$ENV" | head -n1 | cut -d= -f2- | sed -e 's/^"//' -e 's/"$//'; }
DB_USER="$(leer DB_USER)"
DB_PASSWORD="$(leer DB_PASSWORD)"
DB_NAME="$(leer DB_NAME)"

if [[ -z "$DB_USER" || -z "$DB_PASSWORD" || -z "$DB_NAME" ]]; then
    echo "Faltan DB_USER, DB_PASSWORD o DB_NAME en $ENV"
    exit 1
fi

# 1. Primera vez: crea los archivos internos de MariaDB.
if ! sudo test -d /var/lib/mysql/mysql; then
    echo "==> Preparando MariaDB por primera vez..."
    sudo mariadb-install-db --user=mysql --basedir=/usr --datadir=/var/lib/mysql
fi

# 2. Encender (y dejarlo encendido al iniciar la computadora).
echo "==> Encendiendo MariaDB..."
sudo systemctl enable --now mariadb

# 3. Base, tablas y usuario.
echo "==> Creando la base '$DB_NAME' y el usuario '$DB_USER'..."
CLAVE_SQL="${DB_PASSWORD//\'/\'\'}"

sudo mariadb <<SQL
CREATE DATABASE IF NOT EXISTS \`$DB_NAME\` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE USER IF NOT EXISTS '$DB_USER'@'localhost' IDENTIFIED BY '$CLAVE_SQL';
ALTER USER '$DB_USER'@'localhost' IDENTIFIED BY '$CLAVE_SQL';
GRANT ALL PRIVILEGES ON \`$DB_NAME\`.* TO '$DB_USER'@'localhost';
FLUSH PRIVILEGES;
SQL

sed "s/todolist/$DB_NAME/g" "$SQL" | sudo mariadb

echo
echo "Listo. La base '$DB_NAME' tiene estas tablas:"
sudo mariadb -e "SHOW TABLES FROM \`$DB_NAME\`;"
