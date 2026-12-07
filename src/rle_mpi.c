#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include "rle.h"

/*
 * Compression RLE parallèle avec MPI.
 *
 * Principe :
 *   - Le rang 0 découpe l'entrée en nb_processus blocs.
 *   - Chaque processus reçoit son bloc via MPI_Scatterv.
 *   - Chaque processus compresse son bloc localement.
 *   - Les résultats de taille variable sont rassemblés via MPI_Gatherv.
 *   - Le rang 0 concatène les blocs dans l'ordre.
 *
 * Limite assumée : coupure aux frontières → sortie légèrement moins
 * compacte, mais décompression exacte.
 */
int rle_compresser_mpi(const unsigned char *entree, int taille_entree,
                       RLE_Couple *sortie, int rang, int nb_processus) {

    /* Taille de chaque bloc (répartie uniformément) */
    int taille_bloc = (taille_entree + nb_processus - 1) / nb_processus;

    /* Tableaux pour Scatterv : counts et displs en octets */
    int *counts_octets = NULL;
    int *displs_octets = NULL;

    if (rang == 0) {
        counts_octets = malloc((size_t)nb_processus * sizeof(int));
        displs_octets = malloc((size_t)nb_processus * sizeof(int));
        for (int p = 0; p < nb_processus; p++) {
            int debut = p * taille_bloc;
            int fin = debut + taille_bloc;
            if (fin > taille_entree) fin = taille_entree;
            counts_octets[p] = (debut < taille_entree) ? (fin - debut) : 0;
            displs_octets[p] = debut;
        }
    }

    /* Chaque processus reçoit la taille de son bloc */
    int mon_count = 0;
    MPI_Scatter(counts_octets, 1, MPI_INT, &mon_count, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Buffer local pour recevoir le bloc */
    unsigned char *bloc_local = malloc((size_t)(mon_count > 0 ? mon_count : 1));
    if (!bloc_local) { MPI_Abort(MPI_COMM_WORLD, 1); }

    /* Distribution des blocs */
    MPI_Scatterv((void*)entree, counts_octets, displs_octets, MPI_UNSIGNED_CHAR,
                 bloc_local, mon_count, MPI_UNSIGNED_CHAR,
                 0, MPI_COMM_WORLD);

    /* Compression locale */
    RLE_Couple *couples_locaux = malloc((size_t)(mon_count > 0 ? mon_count : 1) * sizeof(RLE_Couple));
    if (!couples_locaux) { MPI_Abort(MPI_COMM_WORLD, 1); }

    int nb_couples_local = 0;
    if (mon_count > 0) {
        int i = 0;
        while (i < mon_count) {
            unsigned char valeur = bloc_local[i];
            int count = 1;
            while (i + count < mon_count && bloc_local[i + count] == valeur && count < 255) {
                count++;
            }
            couples_locaux[nb_couples_local].valeur = valeur;
            couples_locaux[nb_couples_local].repetitions = (unsigned char)count;
            nb_couples_local++;
            i += count;
        }
    }

    /* Rassembler toutes les tailles de blocs compressés sur le rang 0 */
    int *recv_counts = NULL;
    int *recv_displs = NULL;

    if (rang == 0) {
        recv_counts = malloc((size_t)nb_processus * sizeof(int));
    }

    MPI_Gather(&nb_couples_local, 1, MPI_INT,
               recv_counts, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int total_couples = 0;
    if (rang == 0) {
        recv_displs = malloc((size_t)nb_processus * sizeof(int));
        int offset = 0;
        for (int p = 0; p < nb_processus; p++) {
            recv_displs[p] = offset;
            offset += recv_counts[p];
        }
        total_couples = offset;
    }

    /* Rassembler les couples (taille variable) */
    RLE_Couple *tous_couples = NULL;
    if (rang == 0) {
        tous_couples = malloc((size_t)(total_couples > 0 ? total_couples : 1) * sizeof(RLE_Couple));
    }

    /* On doit convertir les counts/displs en unités de RLE_Couple.
       MPI_Gatherv travaille en nombre d'éléments, pas en octets. */
    MPI_Datatype type_couple;
    MPI_Type_contiguous(2, MPI_UNSIGNED_CHAR, &type_couple);
    MPI_Type_commit(&type_couple);

    MPI_Gatherv(couples_locaux, nb_couples_local, type_couple,
                tous_couples, recv_counts, recv_displs, type_couple,
                0, MPI_COMM_WORLD);

    /* Le rang 0 recopie dans le tableau de sortie fourni */
    if (rang == 0) {
        memcpy(sortie, tous_couples, (size_t)total_couples * sizeof(RLE_Couple));
    }

    /* Diffusion du nombre total de couples pour que tout le monde sache */
    MPI_Bcast(&total_couples, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Libération */
    free(bloc_local);
    free(couples_locaux);
    if (rang == 0) {
        free(counts_octets);
        free(displs_octets);
        free(recv_counts);
        free(recv_displs);
        free(tous_couples);
    }
    MPI_Type_free(&type_couple);

    return total_couples;
}
