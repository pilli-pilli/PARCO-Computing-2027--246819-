#!/bin/bash
# Uso: ./benchmark.sh <dataset.edges> <chunk> <num_runs> <output_prefix>
DATASET=$1
CHUNK=$2
RUNS=$3
PREFIX=$4

if [ -z "$DATASET" ] || [ -z "$CHUNK" ] || [ -z "$RUNS" ] || [ -z "$PREFIX" ]; then
    echo "Use: $0 <dataset.edges> <chunk> <num_runs> <output_prefix>"
    exit 1
fi

OUTDIR="results"
mkdir -p "$OUTDIR"

echo "Warm-up for $DATASET ..."
for w in 1 2; do
    ./tri "$DATASET" "$CHUNK" > /dev/null 2>&1
done

echo "Raccolta $RUNS run ..."
for r in $(seq 1 "$RUNS"); do
    ./tri "$DATASET" "$CHUNK" \
        > "$OUTDIR/${PREFIX}_run${r}.csv" \
        2> "$OUTDIR/${PREFIX}_run${r}.log"
    echo "  run $r / $RUNS"
done

echo "Done: $OUTDIR/${PREFIX}_run*.csv"
