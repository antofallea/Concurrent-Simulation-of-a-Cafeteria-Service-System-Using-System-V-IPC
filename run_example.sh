#!/bin/bash
set -e
echo "Building..."
make
echo "Run manager (will spawn processes and generate sim_day_01.csv)"
./manager
echo "Done."
