#!/bin/bash

# Nombre d'exécutions par configuration
NB_RUNS=5

# Tailles à tester (on garde 4096x4096 pour l'instant)
echo "=========================================="
echo "  MESURES DE PERFORMANCE - RLE"
echo "=========================================="
echo ""

# --- Version séquentielle ---
echo "--- RLE Séquentiel ---"
total=0
for i in $(seq 1 $NB_RUNS); do
    temps=$(./main_rle_seq | grep "Temps" | awk '{print $3}')
    # Note : main_rle_seq n'affiche pas le temps, on va le modifier après
    echo "  Run $i : $temps s"
done
echo ""

# --- Version OpenMP ---
echo "--- RLE OpenMP ---"
for threads in 1 2 4 8; do
    echo "  Threads = $threads"
    temps_total=0
    temps_liste=""
    for i in $(seq 1 $NB_RUNS); do
        temps=$(./main_rle_openmp $threads | grep "Temps OpenMP" | awk '{print $4}')
        temps_liste="$temps_liste $temps"
        temps_total=$(echo "$temps_total + $temps" | bc -l)
        echo "    Run $i : $temps s"
    done
    moyenne=$(echo "$temps_total / $NB_RUNS" | bc -l)
    echo "    Moyenne : $moyenne s"
    
    # Écart-type
    somme_carres=0
    for t in $temps_liste; do
        diff=$(echo "$t - $moyenne" | bc -l)
        carre=$(echo "$diff * $diff" | bc -l)
        somme_carres=$(echo "$somme_carres + $carre" | bc -l)
    done
    variance=$(echo "$somme_carres / $NB_RUNS" | bc -l)
    ecart_type=$(echo "sqrt($variance)" | bc -l)
    echo "    Écart-type : $ecart_type s"
    echo ""
done

# --- Version MPI ---
echo "--- RLE MPI ---"
for processus in 1 2 4 8; do
    echo "  Processus = $processus"
    temps_total=0
    temps_liste=""
    for i in $(seq 1 $NB_RUNS); do
        temps=$(mpirun -np $processus ./main_rle_mpi | grep "Temps MPI" | awk '{print $4}')
        temps_liste="$temps_liste $temps"
        temps_total=$(echo "$temps_total + $temps" | bc -l)
        echo "    Run $i : $temps s"
    done
    moyenne=$(echo "$temps_total / $NB_RUNS" | bc -l)
    echo "    Moyenne : $moyenne s"
    
    somme_carres=0
    for t in $temps_liste; do
        diff=$(echo "$t - $moyenne" | bc -l)
        carre=$(echo "$diff * $diff" | bc -l)
        somme_carres=$(echo "$somme_carres + $carre" | bc -l)
    done
    variance=$(echo "$somme_carres / $NB_RUNS" | bc -l)
    ecart_type=$(echo "sqrt($variance)" | bc -l)
    echo "    Écart-type : $ecart_type s"
    echo ""
done

echo "=========================================="
echo "  FIN DES MESURES"
echo "=========================================="
