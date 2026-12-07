#ifndef RLE_H
#define RLE_H

typedef struct {
    unsigned char valeur;
    unsigned char repetitions;
} RLE_Couple;

int rle_compresser(const unsigned char *entree, int taille_entree, RLE_Couple *sortie);
int rle_decompresser(const RLE_Couple *entree, int nb_couples, unsigned char *sortie);

#endif
