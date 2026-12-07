#include "rle.h"

int rle_compresser(const unsigned char *entree, int taille_entree, RLE_Couple *sortie) {
    int idx_sortie = 0;
    int i = 0;
    while (i < taille_entree) {
        unsigned char valeur = entree[i];
        int count = 1;
        while (i + count < taille_entree && entree[i + count] == valeur && count < 255) {
            count++;
        }
        sortie[idx_sortie].valeur = valeur;
        sortie[idx_sortie].repetitions = (unsigned char)count;
        idx_sortie++;
        i += count;
    }
    return idx_sortie;
}

int rle_decompresser(const RLE_Couple *entree, int nb_couples, unsigned char *sortie) {
    int idx_sortie = 0;
    for (int i = 0; i < nb_couples; i++) {
        for (int j = 0; j < entree[i].repetitions; j++) {
            sortie[idx_sortie++] = entree[i].valeur;
        }
    }
    return idx_sortie;
}
