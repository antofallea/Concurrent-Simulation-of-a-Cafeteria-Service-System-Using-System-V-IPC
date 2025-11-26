#!/bin/bash
set -e
echo "Building project..."
make
echo "Running manager (demo). This will spawn processes and create sim_day_01.csv when finished."
./manager
echo "Done. Check sim_day_01.csv and sim_day_*.csv files."
