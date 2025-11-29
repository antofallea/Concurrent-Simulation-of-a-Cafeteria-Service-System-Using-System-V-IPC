#!/bin/bash

echo "=== TEST COMPLETO PROGETTO MENSA ==="
echo

echo "1. Test configurazione TIMEOUT:"
./run_simulation.sh

echo
echo "2. Test configurazione OVERLOAD:"
make clean
make
./bin/responsabile config/config_overload.conf

echo
echo "=== TEST COMPLETATI ==="