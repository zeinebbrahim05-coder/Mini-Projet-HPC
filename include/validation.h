#ifndef VALIDATION_H
#define VALIDATION_H

#include "robot.h"

/* Phase de validation (coordinateur / robot-chef), enonce 4.2.
   Complexite O(R) par passe grace a des tableaux indexes par case.

   Entrees :
     robots[i].id == i, positions courantes
     prop[i]          proposition du robot i
     robot_id         grille N*N (id du robot present ou -1), etat AVANT mouvement
   Sortie :
     accepte[i] = 1 si le mouvement du robot i est valide

   Tableaux de travail fournis par l'appelant (alloues une seule fois) :
     dest[N*N]  initialise a -1 par l'appelant ; restaure a -1 en sortie.

   Reutilisable a l'identique par les versions OpenMP et MPI (robot-chef). */
void valider(const Robot *robots, const Proposition *prop, int *accepte,
             int nb_robots, const int *robot_id, int *dest, int N);

#endif
