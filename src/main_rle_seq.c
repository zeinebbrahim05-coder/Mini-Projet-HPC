#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rle.h"

void generer_image_test(unsigned char *image, int taille) {
    for (int i = 0; i < taille; i++) {
        image[i] = (unsigned char)(i / 100);
    }
}

int main() {
    int taille_image = 100000; 
    unsigned char *image_originale = malloc(taille_image);
    unsigned char *image_decompressee = malloc(taille_image);
    RLE_Couple *image_compressee = malloc(taille_image * sizeof(RLE_Couple));

    if (!image_originale || !image_decompressee || !image_compressee) {
        fprintf(stderr, "Erreur d'allocation\n");
        return 1;
    }

    generer_image_test(image_originale, taille_image);

    int nb_couples = rle_compresser(image_originale, taille_image, image_compressee);
    printf("Taille originale : %d octets\n", taille_image);
    printf("Taille compressee : %d couples\n", nb_couples);

    int taille_decompressee = rle_decompresser(image_compressee, nb_couples, image_decompressee);

    if (taille_decompressee != taille_image) {
        printf("ERREUR : Taille incorrecte\n");
    } else if (memcmp(image_originale, image_decompressee, taille_image) == 0) {
        printf("SUCCES : Image identique !\n");
    } else {
        printf("ERREUR : Image differente\n");
    }

    free(image_originale);
    free(image_decompressee);
    free(image_compressee);
    return 0;
}
