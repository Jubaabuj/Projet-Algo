#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"
#include "graph.h"

#define NB_STRUCTURES 3

/* Resultats mesures pour une structure. */
typedef struct {
    double insertion;   /* ms */
    double recherche;   /* ms */
    double suppression; /* ms */
    double memoire;     /* Ko */
} Mesures;

static etudiant *generer_jeu(int n);
static etudiant **preparer_copies(etudiant *jeu, int n);
static liste *construire_liste(etudiant *jeu, int n);
static TabEtu construire_tableau(etudiant *jeu, int n);
static NoeudABR *construire_arbre(etudiant *jeu, int n);
static void supprimer_tableau(TabEtu *t, float moy);
static double ecoule_ms(clock_t debut);
static int *melanger_indices(int n);
static Mesures mesurer_liste(etudiant *jeu, const int *ordre, int n);
static Mesures mesurer_tableau(etudiant *jeu, const int *ordre, int n);
static Mesures mesurer_arbre(etudiant *jeu, const int *ordre, int n);
static void afficher_barres(const char *titre, const char *unite,
                            const double valeurs[NB_STRUCTURES]);

/* Genere n etudiants aleatoires dans un tableau (meme jeu pour les 3 structures). */
static etudiant *generer_jeu(int n) {
    etudiant *jeu;
    int i;

    if (n <= 0) {
        return NULL;
    }
    jeu = malloc((size_t)n * sizeof *jeu);
    if (jeu == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        etudiant *tmp = generer_etudiant();
        if (tmp == NULL) {
            free(jeu);
            return NULL;
        }
        jeu[i] = *tmp;
        free(tmp);
    }
    return jeu;
}

/* Alloue une copie independante de chaque etudiant (la liste les libere). */
static etudiant **preparer_copies(etudiant *jeu, int n) {
    etudiant **copies = malloc((size_t)n * sizeof *copies);
    int i;

    if (copies == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        copies[i] = malloc(sizeof *copies[i]);
        if (copies[i] == NULL) {
            while (i > 0) {
                free(copies[--i]);
            }
            free(copies);
            return NULL;
        }
        *copies[i] = jeu[i];
    }
    return copies;
}

/* Construit une liste chainee a partir du jeu de donnees. */
static liste *construire_liste(etudiant *jeu, int n) {
    liste *l = NULL;
    int i;

    for (i = 0; i < n; i++) {
        etudiant *copie = malloc(sizeof *copie);
        if (copie == NULL) {
            break;
        }
        *copie = jeu[i];
        l = ajouter_liste(l, copie);
    }
    return l;
}

/* Construit un tableau trie a partir du jeu de donnees. */
static TabEtu construire_tableau(etudiant *jeu, int n) {
    TabEtu t = {NULL, 0, 0};
    int i;

    if (!InitTab(&t, n)) {
        return t;
    }
    for (i = 0; i < n; i++) {
        InserTab(&t, jeu[i]);
    }
    return t;
}

/* Construit un ABR a partir du jeu de donnees. */
static NoeudABR *construire_arbre(etudiant *jeu, int n) {
    NoeudABR *a = NULL;
    int i;

    for (i = 0; i < n; i++) {
        a = inserer_abr(a, jeu[i]);
    }
    return a;
}

/* Suppression non interactive dans le tableau trie (meme logique que SuppTab). */
static void supprimer_tableau(TabEtu *t, float moy) {
    int debut = 0;
    int fin = 0;
    int idx = Dichotomie(t, moy, &debut, &fin);
    int i;

    if (idx < 0) {
        return;
    }
    for (i = idx; i < t->taille - 1; i++) {
        t->E[i] = t->E[i + 1];
    }
    t->taille--;
}

/* Temps CPU ecoule depuis debut, en millisecondes. */
static double ecoule_ms(clock_t debut) {
    return (double)(clock() - debut) * 1000.0 / (double)CLOCKS_PER_SEC;
}

/* Ordre de requete aleatoire (melange de Fisher-Yates). */
static int *melanger_indices(int n) {
    int *ordre = malloc((size_t)n * sizeof *ordre);
    int i;

    if (ordre == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        ordre[i] = i;
    }
    for (i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = ordre[i];
        ordre[i] = ordre[j];
        ordre[j] = tmp;
    }
    return ordre;
}

static Mesures mesurer_liste(etudiant *jeu, const int *ordre, int n) {
    Mesures m = {0.0, 0.0, 0.0, 0.0};
    etudiant **copies;
    liste *l;
    clock_t t0;
    int i;

    /* Insertion : les copies sont allouees avant la mesure. */
    copies = preparer_copies(jeu, n);
    if (copies != NULL) {
        l = NULL;
        t0 = clock();
        for (i = 0; i < n; i++) {
            l = ajouter_liste(l, copies[i]);
        }
        m.insertion = ecoule_ms(t0);
        detruire_liste(&l);
        free(copies);
    }

    /* Recherche */
    l = construire_liste(jeu, n);
    t0 = clock();
    for (i = 0; i < n; i++) {
        (void)etudiant_existe_l(l, moyenne_etudiant(&jeu[ordre[i]]));
    }
    m.recherche = ecoule_ms(t0);
    detruire_liste(&l);

    /* Suppression */
    l = construire_liste(jeu, n);
    t0 = clock();
    for (i = 0; i < n; i++) {
        l = supprimer_etudiant(l, moyenne_etudiant(&jeu[ordre[i]]));
    }
    m.suppression = ecoule_ms(t0);
    detruire_liste(&l);

    m.memoire = (double)n * (sizeof(liste) + sizeof(etudiant)) / 1024.0;
    return m;
}

static Mesures mesurer_tableau(etudiant *jeu, const int *ordre, int n) {
    Mesures m = {0.0, 0.0, 0.0, 0.0};
    TabEtu t;
    clock_t t0;
    int i;
    int debut;
    int fin;

    /* Insertion */
    t = (TabEtu){NULL, 0, 0};
    if (InitTab(&t, n)) {
        t0 = clock();
        for (i = 0; i < n; i++) {
            InserTab(&t, jeu[i]);
        }
        m.insertion = ecoule_ms(t0);
        LibTab(&t);
    }

    /* Recherche */
    t = construire_tableau(jeu, n);
    if (t.E == NULL) {
        return m;
    }
    t0 = clock();
    for (i = 0; i < n; i++) {
        (void)Dichotomie(&t, moyenne_etudiant(&jeu[ordre[i]]), &debut, &fin);
    }
    m.recherche = ecoule_ms(t0);
    LibTab(&t);

    /* Suppression */
    t = construire_tableau(jeu, n);
    if (t.E == NULL) {
        return m;
    }
    t0 = clock();
    for (i = 0; i < n; i++) {
        supprimer_tableau(&t, moyenne_etudiant(&jeu[ordre[i]]));
    }
    m.suppression = ecoule_ms(t0);
    LibTab(&t);

    m.memoire = (double)n * sizeof(etudiant) / 1024.0;
    return m;
}

static Mesures mesurer_arbre(etudiant *jeu, const int *ordre, int n) {
    Mesures m = {0.0, 0.0, 0.0, 0.0};
    NoeudABR *a;
    clock_t t0;
    int i;
    int supprime;

    /* Insertion */
    a = NULL;
    t0 = clock();
    for (i = 0; i < n; i++) {
        a = inserer_abr(a, jeu[i]);
    }
    m.insertion = ecoule_ms(t0);
    detruit_arbre(a);

    /* Recherche */
    a = construire_arbre(jeu, n);
    t0 = clock();
    for (i = 0; i < n; i++) {
        (void)rechercher_abr(a, moyenne_etudiant(&jeu[ordre[i]]));
    }
    m.recherche = ecoule_ms(t0);
    detruit_arbre(a);

    /* Suppression */
    a = construire_arbre(jeu, n);
    t0 = clock();
    for (i = 0; i < n; i++) {
        a = supprimer_abr(a, moyenne_etudiant(&jeu[ordre[i]]), &supprime);
    }
    m.suppression = ecoule_ms(t0);
    detruit_arbre(a);

    m.memoire = (double)n * sizeof(NoeudABR) / 1024.0;
    return m;
}

/* Affiche un graphe en barres horizontales pour les trois structures. */
static void afficher_barres(const char *titre, const char *unite,
                            const double valeurs[NB_STRUCTURES]) {
    static const char *noms[NB_STRUCTURES] = {"Liste", "Tableau", "Arbre"};
    double max = 0.0;
    int i;
    int j;

    for (i = 0; i < NB_STRUCTURES; i++) {
        if (valeurs[i] > max) {
            max = valeurs[i];
        }
    }

    printf("\n%s\n", titre);
    printf("------------------------------------------------------------\n");
    for (i = 0; i < NB_STRUCTURES; i++) {
        int largeur = 0;

        if (max > 0.0) {
            largeur = (int)(valeurs[i] / max * 40.0 + 0.5);
        }
        if (largeur < 0) {
            largeur = 0;
        }
        if (largeur > 40) {
            largeur = 40;
        }

        printf(" %-8s | ", noms[i]);
        for (j = 0; j < largeur; j++) {
            putchar('#');
        }
        for (; j < 40; j++) {
            putchar(' ');
        }
        printf(" %10.3f %s\n", valeurs[i], unite);
    }
    printf("------------------------------------------------------------\n");
}

void afficher_graphes(int n) {
    etudiant *jeu;
    int *ordre;
    Mesures ml;
    Mesures mt;
    Mesures ma;
    double valeurs[NB_STRUCTURES];

    if (n <= 0) {
        printf("Taille invalide.\n");
        return;
    }

    jeu = generer_jeu(n);
    if (jeu == NULL) {
        printf("Memoire insuffisante.\n");
        return;
    }

    ordre = melanger_indices(n);
    if (ordre == NULL) {
        free(jeu);
        printf("Memoire insuffisante.\n");
        return;
    }

    printf("\nMesures en cours sur %d etudiants...\n", n);
    fflush(stdout);

    ml = mesurer_liste(jeu, ordre, n);
    mt = mesurer_tableau(jeu, ordre, n);
    ma = mesurer_arbre(jeu, ordre, n);

    printf("\nComparaison des approches sur %d etudiants\n", n);
    printf("(temps CPU en ms, plus la barre est courte, mieux c'est)\n");

    valeurs[0] = ml.insertion;
    valeurs[1] = mt.insertion;
    valeurs[2] = ma.insertion;
    afficher_barres("Insertion", "ms", valeurs);

    valeurs[0] = ml.recherche;
    valeurs[1] = mt.recherche;
    valeurs[2] = ma.recherche;
    afficher_barres("Recherche", "ms", valeurs);

    valeurs[0] = ml.suppression;
    valeurs[1] = mt.suppression;
    valeurs[2] = ma.suppression;
    afficher_barres("Suppression", "ms", valeurs);

    valeurs[0] = ml.memoire;
    valeurs[1] = mt.memoire;
    valeurs[2] = ma.memoire;
    afficher_barres("Memoire utilisee (theorique)", "Ko", valeurs);

    free(ordre);
    free(jeu);
}
