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
 *
 * Presentation is deliberately portable: colors are used only when the
 * terminal supports ANSI escapes, borders are plain ASCII, and Windows
 * consoles are configured for UTF-8 and virtual-terminal processing when
 * available. Output redirected to a file or pipe contains no escape codes.
 */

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
#define PAUSE_SECONDES 2   /* How long results stay visible before auto-clear. */

static Annuaire ann;   /* Shared container: one list, one array, one BST. */

/* True only for an interactive terminal, never for a redirected output. */
static int interactif;

/* Color/style strings. They stay empty on unsupported terminals. */
static const char *C_RESET = "";
static const char *C_GRAS = "";
static const char *C_FAIBLE = "";
static const char *C_CYAN = "";
static const char *C_JAUNE = "";
static const char *C_VERT = "";
static const char *C_ROUGE = "";

/*
 * activer_couleurs — enable ANSI styles for this run.
 * Called only after terminal support has been established. The NO_COLOR
 * environment variable always disables styling.
 */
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

/*
 * configurer_terminal — detect terminal capabilities once at startup.
 *
 * On Windows, GetConsoleMode identifies a real console and
 * ENABLE_VIRTUAL_TERMINAL_PROCESSING enables ANSI support on recent
 * versions (including Windows Terminal). Older consoles simply get no color.
 * SetConsoleOutputCP(CP_UTF8) makes accented text display correctly.
 * On POSIX, ANSI is enabled for a TTY unless TERM=dumb.
 */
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

/*
 * clear_screen — clear the terminal and move the cursor to the top-left.
 * Uses cls on Windows and ANSI elsewhere. Does nothing when output is
 * redirected, so scripted runs stay readable.
 */
void clear_screen(void) {
    if (!interactif) return;
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

/*
 * largeur_affichee — number of terminal columns used by a UTF-8 string.
 * Counts code points by skipping UTF-8 continuation bytes, which keeps box
 * borders aligned even with accented French text.
 */
static int largeur_affichee(const char *s) {
    int n = 0;
    for (; *s != '\0'; s++)
        if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

/* ligne_bloc — print one horizontal border in the accent color. */
static void ligne_bloc(void) {
    int i;
    printf("%s+", C_CYAN);
    for (i = 0; i < LARGEUR_BLOC - 2; i++) putchar('-');
    printf("+%s\n", C_RESET);
}

/*
 * titre_bloc — print a short title inside an ASCII frame.
 * ASCII borders (+, -, |) are used for compatibility with every terminal;
 * only the color is optional. The title itself is bold.
 */
static void titre_bloc(const char *texte) {
    int i;
    int n = largeur_affichee(texte);

    ligne_bloc();
    printf("%s|%s %s%s%s", C_CYAN, C_RESET, C_GRAS, texte, C_RESET);
    for (i = n + 3; i < LARGEUR_BLOC; i++) putchar(' ');
    printf("%s|%s\n", C_CYAN, C_RESET);
    ligne_bloc();
}

/* erreur / succes — consistently colored one-line status messages. */
static void erreur(const char *msg) { printf("%s%s%s\n", C_ROUGE, msg, C_RESET); }
static void succes(const char *msg) { printf("%s%s%s\n", C_VERT, msg, C_RESET); }

/*
 * lire — read one line of user input into buf.
 *
 * Parameters: invite — prompt printed first (no newline); buf — destination;
 *             n — buffer size in bytes.
 * Effects: strips the trailing newline/carriage return and flushes stdout so
 *          the prompt appears immediately on every terminal. On EOF the
 *          buffer is set to an empty string instead of looping forever.
 */
static void lire(const char *invite, char *buf, int n) {
    printf("%s%s%s", C_JAUNE, invite, C_RESET);
    fflush(stdout);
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
 * pause_console — brief timed pause so results stay on screen.
 *
 * Needed because each menu redraw starts with clear_screen(): without this
 * pause, the output of an action (e.g. the student list) would disappear
 * immediately. The pause is automatic: it waits PAUSE_SECONDES seconds and
 * returns, so the screen clears by itself without pressing Enter. Skipped
 * when output is redirected so scripts never block.
 */
static void pause_console(void) {
    if (!interactif) return;
    fflush(stdout);
#ifdef _WIN32
    Sleep(PAUSE_SECONDES * 1000);
#else
    sleep(PAUSE_SECONDES);
#endif
}

/*
 * pause_entree — wait for Enter so displayed info stays on screen.
 *
 * Used after actions that print substantial information (student list,
 * search result, complexity tables): the user needs time to read them, so
 * the next clear_screen() only happens once Enter is pressed. Skipped when
 * output is redirected so scripts never block.
 */
static void pause_entree(void) {
    char buf[LIGNE];
    if (!interactif) return;
    lire("\nAppuyez sur Entrée pour continuer...", buf, sizeof buf);
}

/*
 * ajouter — generate one random student and insert it into structure s.
 * Prints the inserted student's average. The temporary heap student is
 * copied by ann_ajoute and then freed here.
 */
static void ajouter(Structure s) {
    etudiant *e = generer_etudiant();
    if (e == NULL) { erreur("Allocation impossible."); return; }
    ann_ajoute(&ann, s, *e);
    printf("%sAjouté :%s moyenne %.2f.\n", C_VERT, C_RESET,
           moyenne_etudiant(e));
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
    printf("%s  #  Nom             Prénom          Moyenne%s\n",
           C_FAIBLE, C_RESET);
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
        /* Displayed info waits for Enter; quick confirmations auto-clear. */
        if (choix == 2 || choix == 3) pause_entree();
        else if (choix != 5) pause_console();
    } while (choix != 5 && !feof(stdin));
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
    clear_screen();
    afficher_complexites();
    n = lire_entier("Taille maximale (1 à 1000000) : ");
    if (n < 1 || n > MAX_ETUDIANTS) { erreur("Taille invalide."); return; }
    afficher_graphes(n);
    succes("Fichiers écrits : mesures.dat, mesures.gp.");
    printf("%sCourbes : gnuplot mesures.gp%s\n", C_FAIBLE, C_RESET);
}

/*
 * menu — print the main menu and return the chosen number.
 * Options: 1-3 select a structure, 4 compare approaches, 5 quit.
 */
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

/*
 * lancer_menu — application main loop.
 *
 * Effects: configures terminal capabilities, seeds the random generator,
 *          initializes the shared Annuaire, and repeats: show menu ->
 *          dispatch to a structure submenu or the benchmark -> until the
 *          user picks 5. Frees all data on exit.
 */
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
