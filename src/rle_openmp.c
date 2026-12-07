#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include "rle.h"

/*
 * Compression RLE parallèle par blocs.
 *
 * Principe :
 *   - On découpe l'entrée en nb_blocs blocs de taille ~égale.
 *   - Chaque thread compresse son bloc indépendamment.
 *   - Chaque bloc produit un tableau de couples + sa taille.
 *   - On concatène les résultats dans l'ordre des blocs.
 *
 * Limite (assumée) : si une suite de pixels identiques est coupée
 * à la frontière entre deux blocs, elle produit deux couples au lieu
 * d'un. La sortie est donc légèrement moins compacte, mais la
 * décompression reste EXACTE (on reconstruit les blocs dans l'ordre).
 */
int rle_compresser_openmp(const unsigned char *entree, int taille_entree,
                          RLE_Couple *sortie, int nb_threads) {

    int nb_blocs = nb_threads;
    int taille_bloc = (taille_entree + nb_blocs - 1) / nb_blocs;

    /* Pour chaque bloc : pointeur de début dans le tableau de sortie final */
    int *debut_sortie = malloc((size_t)nb_blocs * sizeof(int));
    int *nb_couples_bloc = malloc((size_t)nb_blocs * sizeof(int));

    if (!debut_sortie || !nb_couples_bloc) {
        free(debut_sortie);
        free(nb_couples_bloc);
        return -1;
    }

    /* Étape 1 : chaque thread compresse son bloc dans un tampon temporaire
       stocké directement dans la zone finale (on réserve la place max). */
    #pragma omp parallel for schedule(static) num_threads(nb_threads)
    for (int b = 0; b < nb_blocs; b++) {
        int debut = b * taille_bloc;
        int fin = debut + taille_bloc;
        if (fin > taille_entree) fin = taille_entree;
        if (debut >= taille_entree) { nb_couples_bloc[b] = 0; continue; }

        int n = 0;
        int i = debut;
        while (i < fin) {
            unsigned char valeur = entree[i];
            int count = 1;
            while (i + count < fin && entree[i + count] == valeur && count < 255) {
                count++;
            }
            /* On écrit dans un tampon temporaire local au bloc */
            /* On utilise une zone réservée : max (fin-debut) couples */
            sortie[(size_t)debut + n].valeur = valeur;
            sortie[(size_t)debut + n].repetitions = (unsigned char)count;
            n++;
            i += count;
        }
        nb_couples_bloc[b] = n;
    }

    /* Étape 2 : calcul des positions d'écriture (somme préfixe) */
    int total = 0;
    for (int b = 0; b < nb_blocs; b++) {
        debut_sortie[b] = total;
        total += nb_couples_bloc[b];
    }

    /* Étape 3 : compactage dans le tableau final.
       On copie chaque bloc à sa position finale (déplacement vers la gauche). */
    RLE_Couple *final = malloc((size_t)total * sizeof(RLE_Couple));
    if (!final) { free(debut_sortie); free(nb_couples_bloc); return -1; }

    for (int b = 0; b < nb_blocs; b++) {
        int debut = b * taille_bloc;
        for (int k = 0; k < nb_couples_bloc[b]; k++) {
            final[debut_sortie[b] + k] = sortie[(size_t)debut + k];
        }
    }

    /* Recopie dans le tableau de sortie fourni par l'appelant */
    memcpy(sortie, final, (size_t)total * sizeof(RLE_Couple));

    free(final);
    free(debut_sortie);
    free(nb_couples_bloc);
    return total;
}
