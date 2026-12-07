#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <omp.h>
#include "grille.h"
#include "robot.h"
#include "validation.h"

/* ---------- Config ---------- */
typedef struct {
    int N;
    int NB_ROBOTS;
    int NB_ITERATIONS;
    int NB_OBSTACLES;
    int SEUIL_BLOCAGE;
    unsigned int GRAINE;
    int AFFICHAGE;
} Config;

static int lire_config(const char *chemin, Config *c) {
    c->N = 20;
    c->NB_ROBOTS = 5;
    c->NB_ITERATIONS = 50;
    c->NB_OBSTACLES = 15;
    c->SEUIL_BLOCAGE = 5;
    c->GRAINE = 42;
    c->AFFICHAGE = 1;

    FILE *f = fopen(chemin, "r");
    if (!f) { perror("fopen config"); return 0; }
    char ligne[256];
    while (fgets(ligne, sizeof(ligne), f)) {
        char *p = strchr(ligne, '=');
        if (!p) continue;
        *p = '\0';
        char *cle = ligne, *val = p + 1;
        while (*cle == ' ' || *cle == '\t') cle++;
        int lc = (int)strlen(cle);
        while (lc > 0 && (cle[lc-1] == ' ' || cle[lc-1] == '\t')) cle[--lc] = '\0';
        while (*val == ' ' || *val == '\t') val++;
        int n = (int)strlen(val);
        while (n > 0 && (val[n-1] == '\n' || val[n-1] == '\r' || val[n-1] == ' ' || val[n-1] == '\t')) val[--n] = '\0';

        if      (!strcmp(cle, "N"))              c->N = atoi(val);
        else if (!strcmp(cle, "NB_ROBOTS"))      c->NB_ROBOTS = atoi(val);
        else if (!strcmp(cle, "NB_ITERATIONS"))  c->NB_ITERATIONS = atoi(val);
        else if (!strcmp(cle, "NB_OBSTACLES"))   c->NB_OBSTACLES = atoi(val);
        else if (!strcmp(cle, "SEUIL_BLOCAGE"))  c->SEUIL_BLOCAGE = atoi(val);
        else if (!strcmp(cle, "GRAINE"))         c->GRAINE = (unsigned int)atoi(val);
        else if (!strcmp(cle, "AFFICHAGE"))      c->AFFICHAGE = atoi(val);
    }
    fclose(f);
    return 1;
}

/* Verifie la coherence de la configuration (evite les boucles infinies de placement). */
static int config_valide(const Config *c) {
    if (c->N <= 0 || c->NB_ROBOTS <= 0 || c->NB_ITERATIONS < 0 ||
        c->NB_OBSTACLES < 0 || c->SEUIL_BLOCAGE < 0) {
        fprintf(stderr, "Configuration invalide : valeurs negatives ou nulles.\n");
        return 0;
    }
    long cases = (long)c->N * c->N;
    /* il faut assez de cases libres pour les positions de depart ET des cibles distinctes */
    if ((long)c->NB_ROBOTS + c->NB_OBSTACLES >= cases) {
        fprintf(stderr, "Configuration invalide : NB_ROBOTS + NB_OBSTACLES doit etre < N*N (%ld).\n", cases);
        return 0;
    }
    return 1;
}

/* ---------- Placement initial (sequentiel : utilise rand()) ---------- */
static int placer_robots(Grille *g, Robot *robots, int nb, unsigned int graine) {
    unsigned char *cible_prise = calloc((size_t)g->N * g->N, 1);
    if (!cible_prise) return 0;
    srand(graine);
    for (int i = 0; i < nb; i++) {
        int x, y;
        do {
            x = rand() % g->N;
            y = rand() % g->N;
        } while (!grille_est_libre(g, x, y));
        g->robot_id[grille_index(g, x, y)] = i;

        /* cible distincte (propre a ce robot), libre d'obstacle, differente de la position de depart */
        int cx, cy;
        do {
            cx = rand() % g->N;
            cy = rand() % g->N;
        } while ((cx == x && cy == y) ||
                 g->cells[grille_index(g, cx, cy)] == CELL_OBSTACLE ||
                 cible_prise[grille_index(g, cx, cy)]);
        cible_prise[grille_index(g, cx, cy)] = 1;
        robot_init(&robots[i], i, x, y, cx, cy);
    }
    free(cible_prise);
    return 1;
}

/* ---------- Espace de travail alloue UNE seule fois ---------- */
typedef struct {
    unsigned char *obstacles;   /* N*N, construit une fois */
    int *dest;                  /* N*N, -1 partout (utilise par valider) */
    Proposition *prop;          /* nb_robots */
    int *accepte;               /* nb_robots */
} Travail;

static int travail_creer(Travail *t, const Grille *g, int nb_robots) {
    size_t nn = (size_t)g->N * g->N;
    t->obstacles = malloc(nn);
    t->dest = malloc(nn * sizeof(int));
    t->prop = malloc((size_t)nb_robots * sizeof(Proposition));
    t->accepte = malloc((size_t)nb_robots * sizeof(int));
    if (!t->obstacles || !t->dest || !t->prop || !t->accepte) return 0;
    for (size_t i = 0; i < nn; i++) {
        t->obstacles[i] = (g->cells[i] == CELL_OBSTACLE);
        t->dest[i] = -1;
    }
    return 1;
}

static void travail_detruire(Travail *t) {
    free(t->obstacles); free(t->dest); free(t->prop); free(t->accepte);
}

/* ---------- Une iteration ---------- */
/* Retourne 1 si tous les robots sont arrives, 0 sinon. */
static int iteration(Grille *g, Robot *robots, int nb_robots, int seuil,
                     Travail *t, int num_iter) {
    /* Phase 1 : proposition. La grille n'est pas modifiee pendant cette phase,
       elle est donc lue directement (pas de copie). Parallelisable (#pragma omp parallel for). */
    #pragma omp parallel for schedule(static)
for (int i = 0; i < nb_robots; i++)
    t->prop[i] = robot_proposer(&robots[i], g->robot_id, t->obstacles, g->N);
    /* Phase 2 : validation jusqu'a stabilite (coordinateur) */
    valider(robots, t->prop, t->accepte, nb_robots, g->robot_id, t->dest, g->N);

    /* Phase 3 : mise a jour synchronisee de la grille.
       On ne vide que les anciennes positions des robots (pas toute la grille). */
    for (int i = 0; i < nb_robots; i++)
        g->robot_id[grille_index(g, robots[i].x, robots[i].y)] = -1;

    int tous_arrives = 1;
    for (int i = 0; i < nb_robots; i++) {
        int nx = t->accepte[i] ? t->prop[i].x : robots[i].x;
        int ny = t->accepte[i] ? t->prop[i].y : robots[i].y;
        robot_mettre_a_jour(&robots[i], nx, ny, seuil, num_iter);
        g->robot_id[grille_index(g, robots[i].x, robots[i].y)] = robots[i].id;
        if (robots[i].etat != ARRIVE) tous_arrives = 0;
    }
    return tous_arrives;
}

/* Somme de controle des positions/etats finaux : permet de prouver que
   les versions OpenMP/MPI donnent exactement le meme resultat. */
static unsigned long long somme_controle(const Robot *robots, int nb, int N) {
    unsigned long long h = 0;
    for (int i = 0; i < nb; i++) {
        unsigned long long pos = (unsigned long long)robots[i].y * N + robots[i].x + 1;
        h += (unsigned long long)(robots[i].id + 1) * (pos * 3ULL + (unsigned long long)robots[i].etat);
    }
    return h;
}

/* ---------- main ---------- */
int main(int argc, char **argv) {
    const char *config_path = "data/config.txt";
    int quiet = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--quiet")) quiet = 1;
        else if (strncmp(argv[i], "--", 2) != 0) config_path = argv[i];
    }

    Config cfg = {0};
    if (!lire_config(config_path, &cfg)) {
        fprintf(stderr, "Impossible de lire la configuration : %s\n", config_path);
        return 1;
    }
    if (quiet) cfg.AFFICHAGE = 0;
    if (!config_valide(&cfg)) return 1;

    if (cfg.AFFICHAGE)
        printf("Config lue : N=%d, NB_ROBOTS=%d, NB_ITERATIONS=%d, NB_OBSTACLES=%d, GRAINE=%u, AFFICHAGE=%d\n",
               cfg.N, cfg.NB_ROBOTS, cfg.NB_ITERATIONS, cfg.NB_OBSTACLES, cfg.GRAINE, cfg.AFFICHAGE);

    Grille *g = grille_creer(cfg.N);
    if (!g) { fprintf(stderr, "Erreur allocation grille\n"); return 1; }

    grille_generer_obstacles(g, cfg.NB_OBSTACLES, cfg.GRAINE);

    Robot *robots = malloc((size_t)cfg.NB_ROBOTS * sizeof(Robot));
    if (!robots) { grille_detruire(g); return 1; }

    if (!placer_robots(g, robots, cfg.NB_ROBOTS, cfg.GRAINE + 1)) {
        fprintf(stderr, "Erreur allocation placement\n");
        free(robots); grille_detruire(g); return 1;
    }

    Travail t = {0};
    if (!travail_creer(&t, g, cfg.NB_ROBOTS)) {
        fprintf(stderr, "Erreur allocation espace de travail\n");
        travail_detruire(&t); free(robots); grille_detruire(g); return 1;
    }

    if (cfg.AFFICHAGE) {
        printf("=== Etat initial ===\n");
        grille_afficher(g);
    }

    /* On ne chronometre que la boucle de simulation (pas l'initialisation, pas l'affichage de fin). */
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    int it = 0;
    for (; it < cfg.NB_ITERATIONS; it++) {
        int fini = iteration(g, robots, cfg.NB_ROBOTS, cfg.SEUIL_BLOCAGE, &t, it + 1);
        if (cfg.AFFICHAGE) {
            printf("=== Iteration %d ===\n", it + 1);
            grille_afficher(g);
        }
        if (fini) { it++; break; }
    }

    clock_gettime(CLOCK_MONOTONIC, &t1);
    double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;

    int arrives = 0, bloques = 0;
    for (int i = 0; i < cfg.NB_ROBOTS; i++) {
        if (robots[i].etat == ARRIVE) arrives++;
        else if (robots[i].etat == BLOQUE) bloques++;
    }

    printf("\n=== Resultat ===\n");
    printf("Iterations effectuees : %d\n", it);
    printf("Robots arrives        : %d / %d\n", arrives, cfg.NB_ROBOTS);
    printf("Robots bloques        : %d / %d\n", bloques, cfg.NB_ROBOTS);
    printf("Somme de controle     : %llu\n", somme_controle(robots, cfg.NB_ROBOTS, cfg.N));
    printf("Temps execution       : %.6f s\n", elapsed);

    travail_detruire(&t);
    free(robots);
    grille_detruire(g);
    return 0;
}
