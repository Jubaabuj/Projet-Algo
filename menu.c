/* menu.c — console menu: display, input, and dispatch to the structures. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
  #include <windows.h>
  #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
  #endif
#else
  #include <unistd.h>
#endif

#include "etudiant.h"
#include "annuaire.h"
#include "graph.h"
#include "menu.h"

#define LIGNE 64
#define LARGEUR_BLOC 62
#define PAUSE_SECONDES 2   /* auto-clear delay */

static Annuaire ann;   /* one list, one array, one BST */

/* true only for an interactive terminal */
static int interactif;

/* style strings, empty when unsupported */
static const char *C_RESET = "";
static const char *C_GRAS = "";
static const char *C_FAIBLE = "";
static const char *C_CYAN = "";
static const char *C_JAUNE = "";
static const char *C_VERT = "";
static const char *C_ROUGE = "";

/* enable ANSI styles unless NO_COLOR is set */
static void activer_couleurs(void) {
    if (getenv("NO_COLOR") != NULL) return;
    C_RESET = "\033[0m";
    C_GRAS = "\033[1m";
    C_FAIBLE = "\033[2m";
    C_CYAN = "\033[36m";
    C_JAUNE = "\033[33m";
    C_VERT = "\033[32m";
    C_ROUGE = "\033[31m";
}

/* detect terminal capabilities, enable ANSI + UTF-8 when possible */
static void configurer_terminal(void) {
#ifdef _WIN32
    HANDLE sortie = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    interactif = (sortie != INVALID_HANDLE_VALUE &&
                  GetConsoleMode(sortie, &mode));
    if (interactif) {
        SetConsoleOutputCP(CP_UTF8);
        if (SetConsoleMode(sortie, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
            activer_couleurs();
    }
#else
    const char *term = getenv("TERM");

    interactif = isatty(STDOUT_FILENO);
    if (interactif && (term == NULL || strcmp(term, "dumb") != 0))
        activer_couleurs();
#endif
}

/* clear the terminal; no-op when output is redirected */
void clear_screen(void) {
    if (!interactif) return;
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

/* display width of a UTF-8 string (code point count) */
static int largeur_affichee(const char *s) {
    int n = 0;
    for (; *s != '\0'; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

static void ligne_bloc(void) {
    int i;
    printf("%s+", C_CYAN);
    for (i = 0; i < LARGEUR_BLOC - 2; i++) putchar('-');
    printf("+%s\n", C_RESET);
}

/* title inside an ASCII frame */
static void titre_bloc(const char *texte) {
    int i;
    int n = largeur_affichee(texte);

    ligne_bloc();
    printf("%s|%s %s%s%s", C_CYAN, C_RESET, C_GRAS, texte, C_RESET);
    for (i = n + 3; i < LARGEUR_BLOC; i++) putchar(' ');
    printf("%s|%s\n", C_CYAN, C_RESET);
    ligne_bloc();
}

static void erreur(const char *msg) { printf("%s%s%s\n", C_ROUGE, msg, C_RESET); }
static void succes(const char *msg) { printf("%s%s%s\n", C_VERT, msg, C_RESET); }

/* read one line; strips the newline, empty on EOF */
static void lire(const char *invite, char *buf, int n) {
    printf("%s%s%s", C_JAUNE, invite, C_RESET);
    fflush(stdout);
    if (fgets(buf, n, stdin) == NULL) buf[0] = '\0';
    else buf[strcspn(buf, "\r\n")] = '\0';
}

/* prompt for an integer (0 if invalid) */
static int lire_entier(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return atoi(buf);
}

/* prompt for a float (0 if invalid) */
static float lire_moyenne(const char *invite) {
    char buf[LIGNE];
    lire(invite, buf, sizeof buf);
    return (float)atof(buf);
}

/* automatic 2 s pause so results stay visible (skipped if redirected) */
static void pause_console(void) {
    if (!interactif) return;
    fflush(stdout);
#ifdef _WIN32
    Sleep(PAUSE_SECONDES * 1000);
#else
    sleep(PAUSE_SECONDES);
#endif
}

/* wait for Enter; used after screens with info to read */
static void pause_entree(void) {
    char buf[LIGNE];
    if (!interactif) return;
    lire("\nAppuyez sur Entrée pour continuer...", buf, sizeof buf);
}

static void ajouter(Structure s) {
    etudiant *e = generer_etudiant();
    if (e == NULL) { erreur("Allocation impossible."); return; }
    ann_ajoute(&ann, s, *e);
    printf("%sAjouté :%s moyenne %.2f.\n", C_VERT, C_RESET,
           moyenne_etudiant(e));
    free(e);
}

/* print every student sorted by average */
static void afficher(Structure s) {
    int n = ann_nombre(&ann, s), i;
    etudiant *buf;

    if (n == 0) { printf("Aucun étudiant.\n"); return; }
    buf = malloc((size_t)n * sizeof *buf);
    if (buf == NULL) return;
    n = ann_liste(&ann, s, buf, n);
    printf("%s  #  Nom             Prénom          Moyenne%s\n",
           C_FAIBLE, C_RESET);
    for (i = 0; i < n; i++)
        printf("%2d. %-14s %-14s moyenne %.2f\n", i + 1, buf[i].nom,
               buf[i].prenom, moyenne_etudiant(&buf[i]));
    free(buf);
}

/* submenu loop for one structure */
static void espace(Structure s) {
    int choix;

    do {
        clear_screen();
        printf("\n");
        titre_bloc(ann_nom(s));
        printf("%s 1.%s Ajouter un étudiant (aléatoire)\n"
               "%s 2.%s Afficher les étudiants\n"
               "%s 3.%s Rechercher une moyenne\n"
               "%s 4.%s Supprimer une moyenne\n"
               "%s 5.%s Retour au menu principal\n",
               C_JAUNE, C_RESET, C_JAUNE, C_RESET, C_JAUNE, C_RESET,
               C_JAUNE, C_RESET, C_JAUNE, C_RESET);
        choix = lire_entier("Votre choix : ");
        if (choix == 1) ajouter(s);
        else if (choix == 2) afficher(s);
        else if (choix == 3) {
            float m = lire_moyenne("Moyenne à chercher : ");
            etudiant *e = ann_chercher(&ann, s, m);
            if (e == NULL) erreur("Introuvable.");
            else afficher_etudiant(e);
        } else if (choix == 4) {
            float m = lire_moyenne("Moyenne à supprimer : ");
            if (ann_trouve(&ann, s, m)) {
                ann_supprime(&ann, s, m);
                succes("Supprimé.");
            } else erreur("Introuvable.");
        } else if (choix != 5) erreur("Choix invalide.");
        /* info screens wait for Enter, quick ones auto-clear */
        if (choix == 2 || choix == 3) pause_entree();
        else if (choix != 5) pause_console();
    } while (choix != 5 && !feof(stdin));
}

/* theoretical O() table */
static void afficher_complexites(void) {
    static const char *lignes[5][4] = {
        {"Insertion",     "O(n)",   "O(n)",     "O(h)"},
        {"Recherche",     "O(n)",   "O(log n)", "O(h)"},
        {"Suppression",   "O(n)",   "O(n)",     "O(h)"},
        {"Parcours trié", "O(n^2)", "O(n)",     "O(n)"},
        {"Top-k",         "O(n^2)", "O(k)",     "O(h + k)"}
    };
    int i;

    printf("\n");
    titre_bloc("Complexités théoriques");
    printf("%s %-14s %-9s %-9s %s%s\n", C_JAUNE, "Opération", "Liste",
           "Tableau", "ABR", C_RESET);
    for (i = 0; i < 5; i++)
        printf(" %-14s %-9s %-9s %s\n", lignes[i][0], lignes[i][1],
               lignes[i][2], lignes[i][3]);
    printf("%s h : O(log n) si l'arbre est équilibré, O(n) au pire.%s\n",
           C_FAIBLE, C_RESET);
}

/* option 4: complexity table + benchmark, writes mesures.dat/.gp */
static void mesurer(void) {
    int n;
    clear_screen();
    afficher_complexites();
    n = lire_entier("Taille maximale (1 à 1000000) : ");
    if (n < 1 || n > MAX_ETUDIANTS) { erreur("Taille invalide."); return; }
    afficher_graphes(n);
    succes("Fichiers écrits : mesures.dat, mesures.gp.");
    printf("%sCourbes : gnuplot mesures.gp%s\n", C_FAIBLE, C_RESET);
}

/* print the main menu, return the choice */
int menu(void) {
    clear_screen();
    titre_bloc("PROJET-ALGO - Gestionnaire d'annuaire");
    printf("%sChoisissez une structure ou une action :%s\n\n",
           C_FAIBLE, C_RESET);
    printf("%s 1.%s Utiliser la liste chaînée\n"
           "%s 2.%s Utiliser le tableau trié\n"
           "%s 3.%s Utiliser l'arbre binaire de recherche\n"
           "%s 4.%s Comparer les approches\n"
           "%s 5.%s Quitter\n\n",
           C_JAUNE, C_RESET, C_JAUNE, C_RESET, C_JAUNE, C_RESET,
           C_JAUNE, C_RESET, C_JAUNE, C_RESET);
    return lire_entier("Votre choix : ");
}

/* main loop: menu -> action, until quit or EOF */
void lancer_menu(void) {
    int choix;

    configurer_terminal();
    srand((unsigned)time(NULL));
    ann_init(&ann);
    do {
        choix = menu();
        if (choix >= 1 && choix <= 3) espace((Structure)(choix - 1));
        else if (choix == 4) { mesurer(); pause_entree(); }
        else if (choix != 5) { erreur("Choix invalide."); pause_console(); }
    } while (choix != 5 && !feof(stdin));

    ann_libere(&ann);
}
