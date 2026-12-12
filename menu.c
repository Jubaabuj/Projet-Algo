/* menu.c — menu console minimal, avec choix de la structure. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "etudiant.h"
#include "annuaire.h"
#include "graph.h"
#include "menu.h"

#define LIGNE 64

static Annuaire ann;

void clear_screen(void) { printf("\033[2J\033[H"); }

static void lire(const char *invite, char *buf, int n) {
    printf("%s", invite);
    if (fgets(buf, n, stdin) == NULL) buf[0] = '\0';
    else buf[strcspn(buf, "\r\n")] = '\0';
}

static int lire_entier(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return atoi(buf);
}

static float lire_moyenne(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return (float)atof(buf);
}

static void ajouter(Structure s) {
    etudiant *e = generer_etudiant();
    if (e == NULL) { printf("Allocation impossible.\n"); return; }
    ann_ajoute(&ann, s, *e);
    printf("Ajouté : moyenne %.2f.\n", moyenne_etudiant(e));
    free(e);
}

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

static void mesurer(void) {
    int n;

    afficher_complexites();
    n = lire_entier("Taille maximale (1 à 1000000) : ");
    if (n < 1 || n > MAX_ETUDIANTS) { printf("Taille invalide.\n"); return; }
    afficher_graphes(n);
    printf("Fichiers écrits : mesures.dat, mesures.gp.\n");
    printf("Courbes : gnuplot mesures.gp\n");
}

int menu(void) {
    clear_screen();
    printf("\n  1. Utiliser la liste chaînée\n"
           "  2. Utiliser le tableau trié\n"
           "  3. Utiliser l'arbre binaire de recherche\n"
           "  4. Comparer les approches\n"
           "  5. Quitter\n");
    return lire_entier("Votre choix : ");
}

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
