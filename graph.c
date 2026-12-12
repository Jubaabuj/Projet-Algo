/*
 * graph.c — Simple performance benchmark for the three structures.
 *
 * Strategy (deliberately kept as simple as possible):
 *   1. Generate one shared array of n random students.
 *   2. For five evenly spaced sizes k (n/5, 2n/5, ..., n), build all three
 *      structures from the same first-k students.
 *   3. Time exactly REPS insertions, searches, and deletions per structure
 *      with clock(), plus a theoretical memory estimate.
 *   4. Write mesures.dat (raw numbers) and mesures.gp (gnuplot script).
 *
 * All structure access goes through the annuaire API, so this file contains
 * no structure-specific algorithms.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "annuaire.h"
#include "graph.h"

#define REPS 100             /* operations timed per measurement */
#define NB_POINTS 5          /* number of sampled sizes */
#define FICHIER_DONNEES "mesures.dat"
#define FICHIER_SCRIPT  "mesures.gp"

/*
 * Mesure — results for one sampled size.
 *   n        : number of students in the structures at this point.
 *   temps    : [operation][structure] average milliseconds per operation.
 *              Operations are indexed 0 = insertion, 1 = search, 2 = deletion;
 *              structures are indexed by the Structure enum (list, array, BST).
 *   memoire  : theoretical memory footprint per structure, in KiB.
 */
typedef struct {
    int n;
    double temps[3][3];
    double memoire[3];
} Mesure;

/*
 * comparer_moyennes — qsort comparator ordering students by ascending average.
 * Used to pre-sort the array's input so that filling it stays O(k).
 */
static int comparer_moyennes(const void *a, const void *b) {
    float x = moyenne_etudiant((etudiant *)a);
    float y = moyenne_etudiant((etudiant *)b);
    return (x > y) - (x < y);
}

/*
 * ms — elapsed CPU time since `debut`, in milliseconds.
 * Parameters: debut — a clock() value captured before the timed section.
 * Returns: milliseconds as a double; divided by REPS by callers to get ms/op.
 */
static double ms(clock_t debut) {
    return (double)(clock() - debut) * 1000.0 / (double)CLOCKS_PER_SEC;
}

/*
 * mesurer_point — time the three operations on all three structures at size k.
 *
 * Parameters:
 *   jeu — shared array of n random students (read-only).
 *   n   — total size of jeu (used to pick extra students for insertions).
 *   k   — number of students to load into each structure for this point.
 *   m   — output: timings and memory estimates are stored here.
 *
 * Details:
 *   - A sorted copy ("sous") of the first k students is used for the array,
 *     so its setup is O(k) instead of O(k²). List and BST use the raw order.
 *   - Searches/deletions query students that are guaranteed to exist
 *     (jeu[i % k]) so the timings reflect real work, not early failures.
 *   - Setup and the qsort are NOT timed; only the three operation loops are.
 */
static void mesurer_point(etudiant *jeu, int n, int k, Mesure *m) {
    Annuaire an;
    etudiant *sous;
    clock_t t0;
    int i, s;

    /* Sorted copy for the array: appending sorted input is O(1) per student. */
    sous = malloc((size_t)k * sizeof *sous);
    if (sous == NULL) return;
    for (i = 0; i < k; i++) sous[i] = jeu[i];
    qsort(sous, (size_t)k, sizeof *sous, comparer_moyennes);

    /* Setup (untimed): same students in all three structures. */
    ann_init(&an);
    ann_charge(&an, STR_LISTE, jeu, k);
    ann_charge(&an, STR_TABLEAU, sous, k);
    ann_charge(&an, STR_ABR, jeu, k);
    free(sous);

    m->n = k;
    for (s = 0; s < 3; s++) {
        /* Insertions: add REPS extra students (drawn from the whole dataset). */
        t0 = clock();
        for (i = 0; i < REPS; i++) ann_ajoute(&an, (Structure)s, jeu[i % n]);
        m->temps[0][s] = ms(t0) / REPS;

        /* Searches: look up averages known to be present. */
        t0 = clock();
        for (i = 0; i < REPS; i++)
            (void)ann_trouve(&an, (Structure)s, moyenne_etudiant(&jeu[i % k]));
        m->temps[1][s] = ms(t0) / REPS;

        /* Deletions: remove by average (no-ops once values run out). */
        t0 = clock();
        for (i = 0; i < REPS; i++)
            ann_supprime(&an, (Structure)s, moyenne_etudiant(&jeu[i % k]));
        m->temps[2][s] = ms(t0) / REPS;
    }

    /* Theoretical memory per structure, in KiB (not a live allocation measure). */
    m->memoire[0] = (double)k * (sizeof(liste) + sizeof(etudiant)) / 1024.0;
    m->memoire[1] = (double)k * sizeof(etudiant) / 1024.0;
    m->memoire[2] = (double)k * sizeof(NoeudABR) / 1024.0;

    ann_libere(&an);
}

/*
 * ecrire_ligne — append one measurement row to the data file.
 *
 * Parameters: f — open output file; m — measurement to serialize.
 * Format: n, then 9 timings (3 operations x 3 structures, ms/op), then
 *         3 memory values (KiB). Columns are whitespace-separated, which is
 *         what gnuplot and the reader in menu.c expect (13 numbers total).
 */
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

/*
 * ecrire_script — write a small gnuplot script producing four curves panels.
 *
 * Effects: creates mesures.gp. Column indices match ecrire_ligne's layout
 *          (insertion at 2-4, search at 5-7, deletion at 8-10, memory at
 *          11-13). Running `gnuplot mesures.gp` produces comparaison.png.
 */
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

/*
 * afficher_graphes — public entry point: run the whole benchmark.
 *
 * Parameters: n — maximum dataset size requested by the user.
 * Effects: clamps n to [1, MAX_ETUDIANTS], generates the random dataset,
 *          measures NB_POINTS sizes, and writes mesures.dat and mesures.gp.
 *          Prints nothing (the console menu reports the file names itself).
 *          Returns early without writing files on allocation failure.
 */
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
