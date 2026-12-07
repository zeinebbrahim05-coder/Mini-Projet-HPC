#include <stdio.h>
#include <stdlib.h>
#include "grille.h"

int grille_index(const Grille *g, int x, int y) {
    return y * g->N + x;
}

int grille_dans_bornes(const Grille *g, int x, int y) {
    return x >= 0 && x < g->N && y >= 0 && y < g->N;
}

Grille *grille_creer(int N) {
    if (N <= 0) return NULL;
    Grille *g = malloc(sizeof(Grille));
    if (!g) return NULL;
    g->N = N;
    g->cells = calloc((size_t)N * N, sizeof(TypeCellule));
    g->robot_id = malloc((size_t)N * N * sizeof(int));
    if (!g->cells || !g->robot_id) {
        free(g->cells); free(g->robot_id); free(g);
        return NULL;
    }
    for (size_t i = 0; i < (size_t)N * N; i++) g->robot_id[i] = -1;
    return g;
}

void grille_detruire(Grille *g) {
    if (!g) return;
    free(g->cells);
    free(g->robot_id);
    free(g);
}

int grille_est_libre(const Grille *g, int x, int y) {
    if (!grille_dans_bornes(g, x, y)) return 0;
    int idx = grille_index(g, x, y);
    return g->cells[idx] == CELL_LIBRE && g->robot_id[idx] == -1;
}

int grille_robot_en(const Grille *g, int x, int y) {
    if (!grille_dans_bornes(g, x, y)) return -1;
    return g->robot_id[grille_index(g, x, y)];
}

/* Séquentiel uniquement : rand() n'est pas thread-safe. */
void grille_generer_obstacles(Grille *g, int nb_obstacles, unsigned int graine) {
    srand(graine);
    int places = 0;
    while (places < nb_obstacles) {
        int x = rand() % g->N;
        int y = rand() % g->N;
        int idx = grille_index(g, x, y);
        if (g->cells[idx] == CELL_LIBRE) {
            g->cells[idx] = CELL_OBSTACLE;
            places++;
        }
    }
}

void grille_afficher(const Grille *g) {
    for (int y = 0; y < g->N; y++) {
        for (int x = 0; x < g->N; x++) {
            int idx = grille_index(g, x, y);
            if (g->robot_id[idx] >= 0) printf(" R%X ", g->robot_id[idx] & 0xF);
            else if (g->cells[idx] == CELL_OBSTACLE) printf(" ## ");
            else printf(" .  ");
        }
        printf("\n");
    }
}
