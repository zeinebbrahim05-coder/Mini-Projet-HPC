#ifndef ROBOT_H
#define ROBOT_H

typedef enum {
    EN_ROUTE = 0,
    ARRIVE   = 1,
    BLOQUE   = 2
} EtatRobot;

typedef struct {
    int id;
    int x, y;             /* position courante */
    int cible_x, cible_y;
    EtatRobot etat;
    int immobile;         /* nb d'iterations consecutives sans bouger */
    int iter_arrivee;     /* iteration d'arrivee (-1 si pas arrive) : sert a la capture d'image (section 6) */
} Robot;

typedef struct {
    int x, y;             /* position proposee */
    int bouge;            /* 1 si le robot propose de bouger, 0 sinon */
} Proposition;

/* Initialisation d'un robot */
void robot_init(Robot *r, int id, int x, int y, int cx, int cy);

/* Phase de proposition : lecture seule de la grille (robot_id) et des obstacles.
   Thread-safe : aucune ecriture globale, pas de rand(). */
Proposition robot_proposer(const Robot *r, const int *robot_id,
                           const unsigned char *obstacles, int N);

/* Mise a jour de l'etat apres validation (regle stricte de l'enonce 4.3 :
   BLOQUE si immobile plus de K iterations consecutives). */
void robot_mettre_a_jour(Robot *r, int nouvelle_x, int nouvelle_y,
                         int seuil_blocage, int iteration);

#endif
