#include "validation.h"

/* Les trois regles sont appliquees en boucle jusqu'a stabilite :
   annuler un mouvement peut en invalider un autre.
   Les accepte[] ne passent que de 1 a 0 -> terminaison garantie (<= R passes de changement). */
void valider(const Robot *robots, const Proposition *prop, int *accepte,
             int nb_robots, const int *robot_id, int *dest, int N) {
    for (int i = 0; i < nb_robots; i++) accepte[i] = prop[i].bouge ? 1 : 0;

    int changement = 1;
    while (changement) {
        changement = 0;

        /* Regle 1 : conflit de destination (nombre quelconque de robots)
           -> seul le plus petit id avance. dest[case] = plus petit id visant la case. */
        for (int i = 0; i < nb_robots; i++) {
            if (!accepte[i]) continue;
            int idx = prop[i].y * N + prop[i].x;
            if (dest[idx] == -1 || i < dest[idx]) dest[idx] = i;
        }
        for (int i = 0; i < nb_robots; i++) {
            if (!accepte[i]) continue;
            int idx = prop[i].y * N + prop[i].x;
            if (dest[idx] != i) { accepte[i] = 0; changement = 1; }
        }
        /* restauration de dest (seules les cases visees ont ete touchees) */
        for (int i = 0; i < nb_robots; i++) {
            int idx = prop[i].y * N + prop[i].x;
            dest[idx] = -1;
        }

        /* Regle 2 : echange interdit -> le plus grand id reste.
           Le robot j a qui i veut prendre la place est robot_id[case visee par i]. */
        for (int i = 0; i < nb_robots; i++) {
            if (!accepte[i]) continue;
            int j = robot_id[prop[i].y * N + prop[i].x];
            if (j < 0 || j == i || !accepte[j]) continue;
            if (prop[j].x == robots[i].x && prop[j].y == robots[i].y && i > j) {
                accepte[i] = 0; changement = 1;
            }
        }

        /* Regle 3 : case occupee par un robot qui ne la quitte pas. */
        for (int i = 0; i < nb_robots; i++) {
            if (!accepte[i]) continue;
            int occ = robot_id[prop[i].y * N + prop[i].x];
            if (occ != -1 && occ != i && !accepte[occ]) {
                accepte[i] = 0; changement = 1;
            }
        }
    }
}
