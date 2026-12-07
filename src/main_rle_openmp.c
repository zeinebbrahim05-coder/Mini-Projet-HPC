#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>
#include "rle.h"

/* Déclaration de la fonction OpenMP (définie dans rle_openmp.c) */
int rle_compresser_openmp(const unsigned char *entree, int taille_entree,
                          RLE_Couple *sortie, int nb_threads);

void generer_image_test(unsigned char *image, int taille) {
    for (int i = 0; i < taille; i++) {
        image[i] = (unsigned char)(i / 100);
    }
}

int main(int argc, char **argv) {
    int nb_threads = (argc > 1) ? atoi(argv[1]) : 4;
    int taille_image = 4096 * 4096; /* grande image */

    unsigned char *image_originale = malloc((size_t)taille_image);
    unsigned char *image_decompressee = malloc((size_t)taille_image);
    RLE_Couple *image_compressee = malloc((size_t)taille_image * sizeof(RLE_Couple));

    if (!image_originale || !image_decompressee || !image_compressee) {
        fprintf(stderr, "Erreur d'allocation\n");
        return 1;
    }

    generer_image_test(image_originale, taille_image);

    /* --- Version séquentielle (référence) --- */
    double t0 = omp_get_wtime();
    int nb_couples_seq = rle_compresser(image_originale, taille_image, image_compressee);
    double t1 = omp_get_wtime();

    /* --- Version OpenMP --- */
    double t2 = omp_get_wtime();
    int nb_couples_omp = rle_compresser_openmp(image_originale, taille_image,
                                               image_compressee, nb_threads);
    double t3 = omp_get_wtime();

    printf("=== Compression RLE ===\n");
    printf("Taille originale      : %d octets\n", taille_image);
    printf("Couples sequentiel    : %d\n", nb_couples_seq);
    printf("Couples OpenMP (%d)   : %d\n", nb_threads, nb_couples_omp);
    printf("Temps sequentiel      : %.6f s\n", t1 - t0);
    printf("Temps OpenMP          : %.6f s\n", t3 - t2);
    printf("Speedup               : %.2f\n", (t1 - t0) / (t3 - t2));

    /* --- Validation : décompression et comparaison --- */
    int taille_decompressee = rle_decompresser(image_compressee, nb_couples_omp,
                                               image_decompressee);
    if (taille_decompressee == taille_image &&
        memcmp(image_originale, image_decompressee, (size_t)taille_image) == 0) {
        printf("SUCCES : Image decompressee identique a l'originale.\n");
    } else {
        printf("ERREUR : Image decompressee differente.\n");
    }

    free(image_originale);
    free(image_decompressee);
    free(image_compressee);
    return 0;
}
