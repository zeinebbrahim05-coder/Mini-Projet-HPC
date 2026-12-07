#include <stdlib.h>
#include "robot.h"

void robot_init(Robot *r, int id, int x, int y, int cx, int cy) {
    r->id = id;
    r->x = x;
    r->y = y;
    r->cible_x = cx;
    r->cible_y = cy;
    r->etat = EN_ROUTE;
    r->immobile = 0;
    r->iter_arrivee = -1;
}

/* Voisins dans l'ordre : haut, bas, gauche, droite */
static const int DX[4] = { 0,  0, -1, 1 };
static const int DY[4] = {-1,  1,  0, 0 };

Proposition robot_proposer(const Robot *r, const int *robot_id,
                           const unsigned char *obstacles, int N) {
    Proposition p = { r->x, r->y, 0 };

    /* Deja arrive : ne bouge pas */
    if (r->etat == ARRIVE) return p;

    int dx = (r->cible_x > r->x) - (r->cible_x < r->x);
    int dy = (r->cible_y > r->y) - (r->cible_y < r->y);

    int cx[6], cy[6], n = 0;

    /* 1. Directions vers la cible (x d'abord, puis y) */
    if (dx != 0) { cx[n] = r->x + dx; cy[n] = r->y;      n++; }
    if (dy != 0) { cx[n] = r->x;      cy[n] = r->y + dy; n++; }

    /* 2. Alternatives : les 4 voisins, sans doublon */
    for (int k = 0; k < 4; k++) {
        int nx = r->x + DX[k], ny = r->y + DY[k];
        int deja = 0;
        for (int j = 0; j < n; j++)
            if (cx[j] == nx && cy[j] == ny) { deja = 1; break; }
        if (!deja) { cx[n] = nx; cy[n] = ny; n++; }
    }

    for (int k = 0; k < n; k++) {
        int nx = cx[k], ny = cy[k];
        if (nx < 0 || nx >= N || ny < 0 || ny >= N) continue;
        int idx = ny * N + nx;
        if (obstacles[idx]) continue;
        if (robot_id[idx] != -1 && robot_id[idx] != r->id) continue;
        p.x = nx; p.y = ny;
        p.bouge = (nx != r->x || ny != r->y);
        return p;
    }
    return p; /* reste sur place */
}

void robot_mettre_a_jour(Robot *r, int nx, int ny, int seuil_blocage, int iteration) {
    if (r->etat == ARRIVE) return;

    if (nx == r->x && ny == r->y) {
        r->immobile++;
        if (r->immobile > seuil_blocage) r->etat = BLOQUE;
    } else {
        r->x = nx;
        r->y = ny;
        r->immobile = 0;
        r->etat = EN_ROUTE;   /* un robot qui bouge n'est plus bloque */
    }

    if (r->x == r->cible_x && r->y == r->cible_y) {
        r->etat = ARRIVE;
        r->immobile = 0;
        r->iter_arrivee = iteration;
    }
}
