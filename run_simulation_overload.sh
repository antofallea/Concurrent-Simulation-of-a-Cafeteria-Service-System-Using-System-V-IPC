#!/bin/bash

echo "=== PULIZIA RISORSE IPC ESISTENTI ==="
ipcs -s | awk '{print $2}' | xargs -I {} ipcrm sem {} 2>/dev/null
ipcs -m | awk '{print $2}' | xargs -I {} ipcrm shm {} 2>/dev/null
ipcs -q | awk '{print $2}' | xargs -I {} ipcrm msg {} 2>/dev/null

echo "=== COMPILAZIONE PROGETTO ==="
make clean
make

echo "=== VERIFICA ESEGUIBILI ==="
make check

echo "=== VERIFICA PERMESSI ==="
ls -la bin/

echo "=== AVVIO SIMULAZIONE ==="
if [ -f "./bin/responsabile" ]; then
    ./bin/responsabile config/config_overload.conf
else
    echo "❌ ERRORE: Eseguibile responsabile non trovato!"
    echo "Contenuto della directory bin/:"
    ls -la bin/
fi