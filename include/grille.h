#ifndef GRILLE_H
#define GRILLE_H

typedef enum {
    CELL_LIBRE = 0,
    CELL_OBSTACLE = 1
} TypeCellule;

typedef struct {
    int N;
    TypeCellule *cells;   /* N*N */
    int *robot_id;        /* N*N, -1 si aucun robot */
} Grille;

/* Alloue et initialise une grille NxN (toutes libres, pas de robot) */
Grille *grille_creer(int N);
void    grille_detruire(Grille *g);

/* Accès indexé */
int     grille_index(const Grille *g, int x, int y);
int     grille_dans_bornes(const Grille *g, int x, int y);
int     grille_est_libre(const Grille *g, int x, int y);
int     grille_robot_en(const Grille *g, int x, int y); /* -1 si aucun */

/* Génération d'obstacles aléatoires (graine fixe) */
void    grille_generer_obstacles(Grille *g, int nb_obstacles, unsigned int graine);

/* Affichage (petits cas uniquement) */
void    grille_afficher(const Grille *g);

#endif
