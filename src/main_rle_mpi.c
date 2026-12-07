#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include "rle.h"

int rle_compresser_mpi(const unsigned char *entree, int taille_entree,
                       RLE_Couple *sortie, int rang, int nb_processus);

void generer_image_test(unsigned char *image, int taille) {
    for (int i = 0; i < taille; i++) {
        image[i] = (unsigned char)(i / 100);
    }
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rang, nb_processus;
    MPI_Comm_rank(MPI_COMM_WORLD, &rang);
    MPI_Comm_size(MPI_COMM_WORLD, &nb_processus);

    int taille_image = 4096 * 4096;

    unsigned char *image_originale = NULL;
    unsigned char *image_decompressee = NULL;
    RLE_Couple *image_compressee = NULL;

    if (rang == 0) {
        image_originale = malloc((size_t)taille_image);
        image_decompressee = malloc((size_t)taille_image);
        image_compressee = malloc((size_t)taille_image * sizeof(RLE_Couple));
        if (!image_originale || !image_decompressee || !image_compressee) {
            fprintf(stderr, "Erreur d'allocation\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        generer_image_test(image_originale, taille_image);
    }

    /* Barrière pour synchroniser le début de la mesure */
    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    int nb_couples = rle_compresser_mpi(image_originale, taille_image,
                                        image_compressee, rang, nb_processus);

    MPI_Barrier(MPI_COMM_WORLD);
    double t1 = MPI_Wtime();

    if (rang == 0) {
        printf("=== Compression RLE MPI ===\n");
        printf("Processus             : %d\n", nb_processus);
        printf("Taille originale      : %d octets\n", taille_image);
        printf("Couples compresses    : %d\n", nb_couples);
        printf("Temps MPI             : %.6f s\n", t1 - t0);

        /* Validation : décompression et comparaison */
        int taille_decompressee = rle_decompresser(image_compressee, nb_couples,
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
    }

    MPI_Finalize();
    return 0;
}
