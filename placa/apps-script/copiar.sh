#!/bin/sh
# Copia Code.gs al portapapeles con la clave de include/secrets.h ya puesta.
cd "$(dirname "$0")/.." || exit 1
key=$(sed -nE 's/^#define SHEETS_KEY "(.+)"/\1/p' include/secrets.h)
[ -n "$key" ] || { echo "Falta SHEETS_KEY en include/secrets.h"; exit 1; }
sed "s/PEGAR_CLAVE/$key/" apps-script/Code.gs | pbcopy && echo "Listo: pegalo en el editor de Apps Script"
