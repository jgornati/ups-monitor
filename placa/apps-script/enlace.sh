#!/bin/sh
# Copia al portapapeles el enlace que hay que pegar en la app del telefono.
cd "$(dirname "$0")/.." || exit 1
url=$(sed -nE 's/^#define SHEETS_URL "(.+)"/\1/p' include/secrets.h)
key=$(sed -nE 's/^#define SHEETS_KEY "(.+)"/\1/p' include/secrets.h)
[ -n "$url" ] && [ -n "$key" ] || { echo "Falta SHEETS_URL o SHEETS_KEY en include/secrets.h"; exit 1; }
printf '%s?key=%s' "$url" "$key" | pbcopy && echo "Listo: pegalo en la app"
