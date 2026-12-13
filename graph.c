/* graph.c — benchmark of the three structures; writes mesures.dat/.gp. */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "annuaire.h"
#include "graph.h"

#define REPS 100             /* operations timed per measurement */
#define NB_POINTS 5          /* sampled sizes */
#define FICHIER_DONNEES "mesures.dat"
#define FICHIER_SCRIPT  "mesures.gp"

/* timings in ms/op ([operation][structure]) and memory in KiB, for one size */
typedef struct {
    int n;
    double temps[3][3];
    double memoire[3];
} Mesure;

/* qsort comparator, ascending average */
static int comparer_moyennes(const void *a, const void *b) {
    float x = moyenne_etudiant((etudiant *)a);
    float y = moyenne_etudiant((etudiant *)b);
    return (x > y) - (x < y);
}

/* elapsed ms since debut */
static double ms(clock_t debut) {
    return (double)(clock() - debut) * 1000.0 / (double)CLOCKS_PER_SEC;
}

/* time REPS ops per structure at size k; setup is untimed */
static void mesurer_point(etudiant *jeu, int n, int k, Mesure *m) {
    Annuaire an;
    etudiant *sous;
    clock_t t0;
    int i, s;

    /* sorted copy for the array */
    sous = malloc((size_t)k * sizeof *sous);
    if (sous == NULL) return;
    for (i = 0; i < k; i++) sous[i] = jeu[i];
    qsort(sous, (size_t)k, sizeof *sous, comparer_moyennes);

    /* untimed setup */
    ann_init(&an);
    ann_charge(&an, STR_LISTE, jeu, k);
    ann_charge(&an, STR_TABLEAU, sous, k);
    ann_charge(&an, STR_ABR, jeu, k);
    free(sous);

    m->n = k;
    for (s = 0; s < 3; s++) {
        /* insertions */
        t0 = clock();
        for (i = 0; i < REPS; i++) ann_ajoute(&an, (Structure)s, jeu[i % n]);
        m->temps[0][s] = ms(t0) / REPS;

        /* searches on known-present averages */
        t0 = clock();
        for (i = 0; i < REPS; i++)
            (void)ann_trouve(&an, (Structure)s, moyenne_etudiant(&jeu[i % k]));
        m->temps[1][s] = ms(t0) / REPS;

        /* deletions */
        t0 = clock();
        for (i = 0; i < REPS; i++)
            ann_supprime(&an, (Structure)s, moyenne_etudiant(&jeu[i % k]));
        m->temps[2][s] = ms(t0) / REPS;
    }

    /* theoretical memory, KiB */
    m->memoire[0] = (double)k * (sizeof(liste) + sizeof(etudiant)) / 1024.0;
    m->memoire[1] = (double)k * sizeof(etudiant) / 1024.0;
    m->memoire[2] = (double)k * sizeof(NoeudABR) / 1024.0;

    ann_libere(&an);
}

/* one row: n, 9 timings, 3 memory values */
static void ecrire_ligne(FILE *f, const Mesure *m) {
    int op, s;

    fprintf(f, "%d", m->n);
    for (op = 0; op < 3; op++)
        for (s = 0; s < 3; s++)
            fprintf(f, " %.6f", m->temps[op][s]);
    for (s = 0; s < 3; s++)
        fprintf(f, " %.1f", m->memoire[s]);
    fputc('\n', f);
}

/* gnuplot script, 4 panels */
static void ecrire_script(void) {
    static const char *titres[4] = {
        "Insertion (ms)", "Recherche (ms)", "Suppression (ms)", "Memoire (Ko)"
    };
    static const int colonnes[4] = {2, 5, 8, 11};
    FILE *f = fopen(FICHIER_SCRIPT, "w");
    int i;

    if (f == NULL) return;
    fprintf(f, "set terminal pngcairo size 1200,900\n"
               "set output 'comparaison.png'\n"
               "set grid\n"
               "set key top left\n"
               "set multiplot layout 2,2\n");
    for (i = 0; i < 4; i++) {
        fprintf(f, "set title '%s'\n"
                   "plot '%s' using 1:%d with lines title 'Liste', "
                   "'' using 1:%d with lines title 'Tableau', "
                   "'' using 1:%d with lines title 'Arbre'\n",
                titres[i], FICHIER_DONNEES, colonnes[i], colonnes[i] + 1,
                colonnes[i] + 2);
    }
    fprintf(f, "unset multiplot\n");
    fclose(f);
}

/* run the whole benchmark for max size n */
void afficher_graphes(int n) {
    etudiant *jeu;
    Mesure mesures[NB_POINTS];
    FILE *f;
    int i, p;

    if (n < 1) return;
    if (n > MAX_ETUDIANTS) n = MAX_ETUDIANTS;

    jeu = malloc((size_t)n * sizeof *jeu);
    if (jeu == NULL) return;
    for (i = 0; i < n; i++) {
        etudiant *e = generer_etudiant();
        if (e == NULL) { free(jeu); return; }
        jeu[i] = *e;
        free(e);
    }

    for (p = 0; p < NB_POINTS; p++) {
        int k = (int)((long long)(p + 1) * n / NB_POINTS);
        if (k < 1) k = 1;
        mesurer_point(jeu, n, k, &mesures[p]);
    }
    free(jeu);

    f = fopen(FICHIER_DONNEES, "w");
    if (f != NULL) {
        fprintf(f, "# n puis temps en ms/op (insertion, recherche, suppression) "
                   "pour liste, tableau, arbre, puis memoires en Ko\n");
        for (p = 0; p < NB_POINTS; p++) ecrire_ligne(f, &mesures[p]);
        fclose(f);
        ecrire_script();
    }
}
