#!/bin/bash
echo "=== PULIZIA RISORSE IPC ESISTENTI ==="
ipcs -s | awk '{print $2}' | xargs -I {} ipcrm sem {} 2>/dev/null
ipcs -m | awk '{print $2}' | xargs -I {} ipcrm shm {} 2>/dev/null
ipcs -q | awk '{print $2}' | xargs -I {} ipcrm msg {} 2>/dev/null

echo "=== TEST COMPLETO PROGETTO MENSA ==="
echo

echo "1. Test configurazione TIMEOUT:"
./run_simulation.sh
echo "=== PULIZIA RISORSE IPC ESISTENTI ==="
ipcs -s | awk '{print $2}' | xargs -I {} ipcrm sem {} 2>/dev/null
ipcs -m | awk '{print $2}' | xargs -I {} ipcrm shm {} 2>/dev/null
ipcs -q | awk '{print $2}' | xargs -I {} ipcrm msg {} 2>/dev/null
echo
echo "2. Test configurazione OVERLOAD:"
make clean
make
./run_simulation_overload.sh

echo
echo "=== TEST COMPLETATI ==="