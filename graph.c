/* graph.c — benchmark of the three structures; writes mesures.dat/.gp. */

#ifndef _WIN32
  #define _POSIX_C_SOURCE 199309L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#ifdef _WIN32
  #include <windows.h>
#endif

#include "annuaire.h"
#include "graph.h"

#define REPS_MAX 1000        /* max operations per timed batch */
#define REPS_MIN 100         /* min operations per timed batch */
#define BUDGET 10000000L     /* ~element visits allowed per batch */
#define ESSAIS 5             /* batches per measurement, median kept */
#define NB_POINTS 10         /* sampled sizes (plus the origin) */
#define NB_OPS 4
#define K_TOPK 10            /* k used for the top-k benchmark */
#define LIMITE_TOPK_LISTE 10000  /* the O(n^2) list sort is too slow beyond this */
#define FICHIER_DONNEES "mesures.dat"
#define FICHIER_SCRIPT  "mesures.gp"

enum { OP_INS, OP_RECH, OP_SUPP, OP_TOPK };

/* timings in us/op ([operation][structure]) and memory in KiB, for one size */
typedef struct {
    int n;
    double temps[NB_OPS][3];
    double memoire[3];
} Mesure;

static etudiant neufs[REPS_MAX];      /* students inserted then removed */
static float moy_neufs[REPS_MAX];     /* their averages, computed outside timing */
static float cles[REPS_MAX];          /* absent keys for the search */
static etudiant sortie[K_TOPK];       /* top-k output buffer */
static volatile int puits;            /* keeps results "used" */

/* high-resolution clock, in microseconds */
static double maintenant_us(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1e6 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e6 + (double)ts.tv_nsec / 1e3;
#endif
}

/* median of n doubles (n is tiny): insertion sort */
static double mediane(double *v, int n) {
    int i, j;
    for (i = 1; i < n; i++) {
        double x = v[i];
        for (j = i - 1; j >= 0 && v[j] > x; j--) v[j + 1] = v[j];
        v[j + 1] = x;
    }
    return v[n / 2];
}

/* merge sort by average, O(n log n); [d, f) is the range */
static void fusion(etudiant *t, etudiant *tmp, int d, int m, int f) {
    int i = d, j = m, k = d;

    while (i < m && j < f) {
        if (moyenne_etudiant(&t[i]) <= moyenne_etudiant(&t[j])) tmp[k++] = t[i++];
        else tmp[k++] = t[j++];
    }
    while (i < m) tmp[k++] = t[i++];
    while (j < f) tmp[k++] = t[j++];
    for (k = d; k < f; k++) t[k] = tmp[k];
}

static void tri_fusion(etudiant *t, etudiant *tmp, int d, int f) {
    int m;
    if (f - d < 2) return;
    m = (d + f) / 2;
    tri_fusion(t, tmp, d, m);
    tri_fusion(t, tmp, m, f);
    fusion(t, tmp, d, m, f);
}

/* random int in [0, k): rand() is only 15 bits on Windows */
static int alea_n(int k) {
    return (int)((((long long)rand() << 15) | rand()) % k);
}

/* random student with 2-decimal grades: ~2000 distinct averages */
static int remplir(etudiant *dst) {
    etudiant *e = generer_etudiant();
    int j;

    if (e == NULL) return 0;
    for (j = 0; j < 5; j++) e->notes[j] = (float)(rand() % 2001) / 100.0f;
    *dst = *e;
    free(e);
    return 1;
}

/* operations per batch: fewer when the structure is big */
static int nb_reps(int k) {
    long r = BUDGET / (k > 0 ? k : 1);
    if (r < REPS_MIN) r = REPS_MIN;
    if (r > REPS_MAX) r = REPS_MAX;
    return (int)r;
}

/* time the four operations on each structure at size k; setup is untimed */
static int mesurer_point(etudiant *jeu, int k, Mesure *m) {
    Annuaire an;
    etudiant *sous, *tmp;
    double essais[NB_OPS][ESSAIS];
    double t0;
    int base = nb_reps(k);
    int reps_mut = k / 10;       /* keeps the size nearly constant */
    int i, s, r, reps;

    if (reps_mut > base) reps_mut = base;
    if (reps_mut < 1) reps_mut = 1;

    sous = malloc((size_t)k * sizeof *sous);
    tmp = malloc((size_t)k * sizeof *tmp);
    if (sous == NULL || tmp == NULL) { free(sous); free(tmp); return 0; }
    for (i = 0; i < k; i++) sous[i] = jeu[i];
    tri_fusion(sous, tmp, 0, k);
    free(tmp);

    ann_init(&an);
    ann_charge(&an, STR_LISTE, jeu, k);
    ann_charge(&an, STR_TABLEAU, sous, k);
    ann_charge(&an, STR_ABR, jeu, k);
    free(sous);

    /* absent keys (average + 0.005 never matches a 2-decimal average):
       worst case for the list, random position for array and tree */
    for (i = 0; i < REPS_MAX; i++)
        cles[i] = moyenne_etudiant(&jeu[alea_n(k)]) + 0.005f;

    m->n = k;
    for (s = 0; s < 3; s++) {
        double topk_liste = 0;

        /* array and tree are fast: more operations per batch */
        reps = (s == STR_LISTE) ? base : base * 10;
        if (reps > REPS_MAX) reps = REPS_MAX;

        for (r = 0; r < ESSAIS; r++) {
            /* search, size = k */
            t0 = maintenant_us();
            for (i = 0; i < reps; i++)
                puits += ann_trouve(&an, (Structure)s, cles[i]);
            essais[OP_RECH][r] = (maintenant_us() - t0) / reps;

            /* top-k, size = k */
            if (s == STR_LISTE) {
                /* the first call sorts the list in place; later calls would
                   only see an already sorted list, so it is timed once */
                if (k > LIMITE_TOPK_LISTE) {
                    essais[OP_TOPK][r] = NAN;
                } else {
                    if (r == 0) {
                        t0 = maintenant_us();
                        puits += ann_topk_n(&an, STR_LISTE, K_TOPK, sortie);
                        topk_liste = maintenant_us() - t0;
                    }
                    essais[OP_TOPK][r] = topk_liste;
                }
            } else {
                t0 = maintenant_us();
                for (i = 0; i < reps; i++)
                    puits += ann_topk_n(&an, (Structure)s, K_TOPK, sortie);
                essais[OP_TOPK][r] = (maintenant_us() - t0) / reps;
            }

            /* insertion */
            t0 = maintenant_us();
            for (i = 0; i < reps_mut; i++)
                ann_ajoute(&an, (Structure)s, neufs[i]);
            essais[OP_INS][r] = (maintenant_us() - t0) / reps_mut;

            /* deletion of the same averages: size returns to k */
            t0 = maintenant_us();
            for (i = 0; i < reps_mut; i++)
                ann_supprime(&an, (Structure)s, moy_neufs[i]);
            essais[OP_SUPP][r] = (maintenant_us() - t0) / reps_mut;
        }

        for (i = 0; i < NB_OPS; i++) {
            if (i == OP_TOPK && s == STR_LISTE && k > LIMITE_TOPK_LISTE)
                m->temps[i][s] = NAN;
            else
                m->temps[i][s] = mediane(essais[i], ESSAIS);
        }
    }

    /* theoretical memory, KiB */
    m->memoire[0] = (double)k * (sizeof(liste) + sizeof(etudiant)) / 1024.0;
    m->memoire[1] = (double)k * sizeof(etudiant) / 1024.0;
    m->memoire[2] = (double)k * sizeof(NoeudABR) / 1024.0;

    ann_libere(&an);
    return 1;
}

/* one row: n, 12 timings, 3 memory values; missing values written as nan */
static void ecrire_ligne(FILE *f, const Mesure *m) {
    int op, s;

    fprintf(f, "%d", m->n);
    for (op = 0; op < NB_OPS; op++)
        for (s = 0; s < 3; s++) {
            double v = m->temps[op][s];
            if (v != v) fprintf(f, " nan");
            else fprintf(f, " %.4f", v);
        }
    for (s = 0; s < 3; s++)
        fprintf(f, " %.1f", m->memoire[s]);
    fputc('\n', f);
}

/* gnuplot script, 5 panels, axes from 0 to n */
static void ecrire_script(int n) {
    static const char *titres[5] = {
        "Insertion (µs/op)", "Recherche (µs/op)", "Suppression (µs/op)",
        "Top-10 (µs/op)", "Memoire (Ko)"
    };
    static const int colonnes[5] = {2, 5, 8, 11, 14};
    FILE *f = fopen(FICHIER_SCRIPT, "w");
    int i;

    if (f == NULL) return;
    fprintf(f, "set encoding utf8\n"
               "set terminal pngcairo size 1200,1350\n"
               "set output 'comparaison.png'\n"
               "set grid\n"
               "set datafile missing \"nan\"\n"
               "set key top left\n"
               "set xlabel 'n (etudiants)'\n"
               "set xrange [0:%d]\n"
               "set yrange [0:*]\n"
               "set multiplot layout 3,2\n", n);
    for (i = 0; i < 5; i++) {
    if (i == 3) fprintf(f, "set logscale y\nset yrange [0.01:*]\n");
    fprintf(f, "set title '%s'\n"
               "plot '%s' using 1:%d with linespoints title 'Liste', "
               "'' using 1:%d with linespoints title 'Tableau', "
               "'' using 1:%d with linespoints title 'Arbre'\n",
            titres[i], FICHIER_DONNEES, colonnes[i], colonnes[i] + 1,
            colonnes[i] + 2);
    if (i == 3) fprintf(f, "unset logscale y\nset yrange [0:*]\n");
}
    fprintf(f, "unset multiplot\n");
    fclose(f);
}

/* run the whole benchmark for max size n */
void afficher_graphes(int n) {
    etudiant *jeu;
    Mesure mesures[NB_POINTS];
    Mesure origine = {0};         /* point (0, 0): empty structures */
    FILE *f;
    int i, p, nb = 0;

    if (n < 1) return;
    if (n > MAX_ETUDIANTS) n = MAX_ETUDIANTS;

    jeu = malloc((size_t)n * sizeof *jeu);
    if (jeu == NULL) return;
    for (i = 0; i < n; i++)
        if (!remplir(&jeu[i])) { free(jeu); return; }
    for (i = 0; i < REPS_MAX; i++) {
        if (!remplir(&neufs[i])) { free(jeu); return; }
        moy_neufs[i] = moyenne_etudiant(&neufs[i]);
    }

    for (p = 0; p < NB_POINTS; p++) {
        int k = (int)((long long)(p + 1) * n / NB_POINTS);
        if (k < 1) k = 1;
        if (mesurer_point(jeu, k, &mesures[nb])) nb++;
    }
    free(jeu);

    f = fopen(FICHIER_DONNEES, "w");
    if (f != NULL) {
        fprintf(f, "# n puis temps en us/op (insertion, recherche, suppression, top-10) "
                   "pour liste, tableau, arbre, puis memoires en Ko\n");
        ecrire_ligne(f, &origine);
        for (p = 0; p < nb; p++) ecrire_ligne(f, &mesures[p]);
        fclose(f);
        ecrire_script(n);
    }
}