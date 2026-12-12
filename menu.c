/*
 * menu.c — Minimal classic console menu.
 *
 * The user first picks a data structure (list, sorted array, or BST), then a
 * small per-structure submenu offers: add a random student, list students,
 * search by average (printing full details), delete by average, or go back.
 * The main menu also offers the benchmark ("Comparer les approches").
 *
 * All data access goes through the annuaire API; this file only handles
 * console input/output. There is exactly one shared Annuaire instance.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "etudiant.h"
#include "annuaire.h"
#include "graph.h"
#include "menu.h"

#define LIGNE 64

static Annuaire ann;   /* Shared container: one list, one array, one BST. */

/*
 * clear_screen — clear the terminal and move the cursor to the top-left.
 * Uses ANSI escape sequences, which are supported by virtually all terminals.
 */
void clear_screen(void) { printf("\033[2J\033[H"); }

/*
 * lire — read one line of user input into buf.
 *
 * Parameters: invite — prompt printed first (no newline); buf — destination;
 *             n — buffer size in bytes.
 * Effects: strips the trailing newline/carriage return. On EOF the buffer is
 *          set to an empty string instead of looping forever.
 */
static void lire(const char *invite, char *buf, int n) {
    printf("%s", invite);
    if (fgets(buf, n, stdin) == NULL) buf[0] = '\0';
    else buf[strcspn(buf, "\r\n")] = '\0';
}

/*
 * lire_entier — prompt for an integer and return it.
 * Invalid or empty input converts to 0 via atoi, which callers treat as an
 * invalid menu choice or an out-of-range value.
 */
static int lire_entier(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return atoi(buf);
}

/*
 * lire_moyenne — prompt for an average and return it as a float.
 * Used for both search and deletion by average.
 */
static float lire_moyenne(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return (float)atof(buf);
}

/*
 * ajouter — generate one random student and insert it into structure s.
 * Prints the inserted student's average. The temporary heap student is
 * copied by ann_ajoute and then freed here.
 */
static void ajouter(Structure s) {
    etudiant *e = generer_etudiant();
    if (e == NULL) { printf("Allocation impossible.\n"); return; }
    ann_ajoute(&ann, s, *e);
    printf("Ajouté : moyenne %.2f.\n", moyenne_etudiant(e));
    free(e);
}

/*
 * afficher — print every student of structure s, sorted by average.
 *
 * Parameters: s — structure to display.
 * Implementation: allocates a flat buffer sized to the structure, fills it
 * via ann_liste (which also sorts), prints one line per student, frees it.
 */
static void afficher(Structure s) {
    int n = ann_nombre(&ann, s), i;
    etudiant *buf;

    if (n == 0) { printf("Aucun étudiant.\n"); return; }
    buf = malloc((size_t)n * sizeof *buf);
    if (buf == NULL) return;
    n = ann_liste(&ann, s, buf, n);
    for (i = 0; i < n; i++)
        printf("%2d. %-14s %-14s moyenne %.2f\n", i + 1, buf[i].nom,
               buf[i].prenom, moyenne_etudiant(&buf[i]));
    free(buf);
}

/*
 * espace — submenu loop for one structure.
 *
 * Parameters: s — the structure the user selected.
 * Options: 1 add random student, 2 list students, 3 search by average,
 *          4 delete by average, 5 return to the main menu.
 * Search prints the full student record via afficher_etudiant on success.
 */
static void espace(Structure s) {
    int choix;

    do {
        printf("\n--- %s ---\n"
               " 1. Ajouter un étudiant (aléatoire)\n"
               " 2. Afficher les étudiants\n"
               " 3. Rechercher une moyenne\n"
               " 4. Supprimer une moyenne\n"
               " 5. Retour au menu principal\n", ann_nom(s));
        choix = lire_entier("Votre choix : ");
        if (choix == 1) ajouter(s);
        else if (choix == 2) afficher(s);
        else if (choix == 3) {
            float m = lire_moyenne("Moyenne à chercher : ");
            etudiant *e = ann_chercher(&ann, s, m);
            if (e == NULL) printf("Introuvable.\n");
            else afficher_etudiant(e);
        } else if (choix == 4) {
            float m = lire_moyenne("Moyenne à supprimer : ");
            if (ann_trouve(&ann, s, m)) { ann_supprime(&ann, s, m); printf("Supprimé.\n"); }
            else printf("Introuvable.\n");
        } else if (choix != 5) printf("Choix invalide.\n");
    } while (choix != 5);
}

/*
 * afficher_complexites — print the theoretical O() table for every operation.
 *
 * Rows cover insertion, search, deletion, sorted traversal, and top-k, for
 * the three structures. `h` is the BST height: O(log n) when balanced,
 * O(n) in the worst case.
 */
static void afficher_complexites(void) {
    static const char *lignes[5][4] = {
        {"Insertion",     "O(n)",   "O(n)",     "O(h)"},
        {"Recherche",     "O(n)",   "O(log n)", "O(h)"},
        {"Suppression",   "O(n)",   "O(n)",     "O(h)"},
        {"Parcours trié", "O(n^2)", "O(n)",     "O(n)"},
        {"Top-k",         "O(n^2)", "O(k)",     "O(h + k)"}
    };
    int i;

    printf("\nComplexités théoriques (h = hauteur de l'ABR)\n");
    printf(" %-14s %-9s %-9s %s\n", "Opération", "Liste", "Tableau", "ABR");
    for (i = 0; i < 5; i++)
        printf(" %-14s %-9s %-9s %s\n", lignes[i][0], lignes[i][1],
               lignes[i][2], lignes[i][3]);
    printf(" h : O(log n) si l'arbre est équilibré, O(n) au pire.\n");
}

/*
 * mesurer — main-menu option 4: complexity table + benchmark.
 *
 * Effects: prints the theoretical complexities, asks for the maximum dataset
 *          size, validates it against [1, MAX_ETUDIANTS], runs
 *          afficher_graphes, then tells the user which files were written
 *          and how to render the curves with gnuplot.
 */
static void mesurer(void) {
    int n;

    afficher_complexites();
    n = lire_entier("Taille maximale (1 à 1000000) : ");
    if (n < 1 || n > MAX_ETUDIANTS) { printf("Taille invalide.\n"); return; }
    afficher_graphes(n);
    printf("Fichiers écrits : mesures.dat, mesures.gp.\n");
    printf("Courbes : gnuplot mesures.gp\n");
}

/*
 * menu — print the main menu and return the chosen number.
 * Options: 1-3 select a structure, 4 compare approaches, 5 quit.
 */
int menu(void) {
    clear_screen();
    printf("\n  1. Utiliser la liste chaînée\n"
           "  2. Utiliser le tableau trié\n"
           "  3. Utiliser l'arbre binaire de recherche\n"
           "  4. Comparer les approches\n"
           "  5. Quitter\n");
    return lire_entier("Votre choix : ");
}

/*
 * lancer_menu — application main loop.
 *
 * Effects: seeds the random generator, initializes the shared Annuaire, and
 *          repeats: show menu -> dispatch to a structure submenu or the
 *          benchmark -> until the user picks 5. Frees all data on exit.
 */
void lancer_menu(void) {
    int choix;

    srand((unsigned)time(NULL));
    ann_init(&ann);
    do {
        choix = menu();
        if (choix >= 1 && choix <= 3) espace((Structure)(choix - 1));
        else if (choix == 4) mesurer();
        else if (choix != 5) printf("Choix invalide.\n");
    } while (choix != 5);

    ann_libere(&ann);
}
