import matplotlib.pyplot as plt

# --- REMPLACE CES VALEURS PAR TES VRAIES MESURES ---
threads = [1, 2, 4, 8]

# Temps OpenMP (moyennes en secondes)
temps_openmp = [0.0396, 0.0201, 0.0122, 0.0184]

# Temps MPI (moyennes en secondes)
temps_mpi = [0.0500, 0.0650, 0.0860, 0.1200]

# Temps séquentiel (référence)
temps_seq = 0.0355

# --- Graphique 1 : Temps d'exécution ---
plt.figure(figsize=(10, 6))
plt.plot(threads, temps_openmp, 'o-', label='OpenMP', linewidth=2, markersize=8)
plt.plot(threads, temps_mpi, 's-', label='MPI', linewidth=2, markersize=8)
plt.axhline(y=temps_seq, color='red', linestyle='--', label='Séquentiel')
plt.xlabel('Nombre de threads / processus', fontsize=12)
plt.ylabel('Temps d\'exécution (s)', fontsize=12)
plt.title('Temps d\'exécution du RLE', fontsize=14)
plt.legend(fontsize=11)
plt.grid(True, alpha=0.3)
plt.xticks(threads)
plt.savefig('results/graphs/temps_rle.png', dpi=150, bbox_inches='tight')
print("Graphique 1 sauvegardé : results/graphs/temps_rle.png")

# --- Graphique 2 : Speedup ---
speedup_openmp = [temps_seq / t for t in temps_openmp]
speedup_mpi = [temps_seq / t for t in temps_mpi]

plt.figure(figsize=(10, 6))
plt.plot(threads, speedup_openmp, 'o-', label='OpenMP', linewidth=2, markersize=8)
plt.plot(threads, speedup_mpi, 's-', label='MPI', linewidth=2, markersize=8)
plt.plot(threads, threads, 'k--', label='Speedup idéal', linewidth=1)
plt.xlabel('Nombre de threads / processus', fontsize=12)
plt.ylabel('Speedup', fontsize=12)
plt.title('Speedup du RLE', fontsize=14)
plt.legend(fontsize=11)
plt.grid(True, alpha=0.3)
plt.xticks(threads)
plt.savefig('results/graphs/speedup_rle.png', dpi=150, bbox_inches='tight')
print("Graphique 2 sauvegardé : results/graphs/speedup_rle.png")
