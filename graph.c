#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"
#include "graph.h"

#define NB_STRUCTURES 3

/* Nombre de points de mesure quand n est grand. */
#define NB_POINTS 50

/* En dessous de ce seuil, on mesure chaque valeur de n (0, 1, 2, ...). */
#define SEUIL_TOUS_LES_N 200

#define FICHIER_DONNEES "mesures.dat"
#define FICHIER_SCRIPT  "mesures.gp"
#define FICHIER_IMAGE   "comparaison.png"

static const char *NOMS_STRUCTURES[NB_STRUCTURES] = {"Liste", "Tableau", "Arbre"};

/* Resultats mesures pour une structure, au point n. */
typedef struct {
    double insertion;   /* millisecondes par operation */
    double recherche;   /* millisecondes par operation */
    double suppression; /* millisecondes par operation */
    double memoire;     /* Ko */
} Mesures;

typedef struct {
    int n;
    Mesures m[NB_STRUCTURES];
} PointMesure;

/* Etudiant + sa moyenne, pour trier un tableau d'etudiants. */
typedef struct {
    etudiant *e;
    float moy;
} RefEtu;

static int comparer_ref(const void *a, const void *b);
static etudiant *generer_jeu(int n);
static int *melanger_indices(int n);
static int *construire_tailles(int n_max, int *nb);
static int repetitions(int n);
static double ecoule_ms(clock_t debut);
static liste *construire_liste_rapide(etudiant *jeu, int n);
static TabEtu construire_tableau_trie(etudiant *jeu, int n);
static TabEtu copier_tableau(const TabEtu *src, int extra);
static NoeudABR *construire_arbre(etudiant *jeu, int n);
static void supprimer_tableau(TabEtu *t, float moy);
static void mesurer_point(etudiant *jeu, const int *ordre, int n, int n_max,
                          Mesures res[NB_STRUCTURES]);
static void afficher_barres(const char *titre, const char *unite,
                            const double valeurs[NB_STRUCTURES]);
static void afficher_resume(int n_max, int nb, const PointMesure *pts);
static int ecrire_donnees(int n_max, const PointMesure *pts, int nb);
static int ecrire_script(int n_max);
static int ecrire_fichiers_gnuplot(int n_max, const PointMesure *pts, int nb);

static int comparer_ref(const void *a, const void *b) {
    const RefEtu *ra = a;
    const RefEtu *rb = b;

    if (ra->moy < rb->moy) {
        return -1;
    }
    if (ra->moy > rb->moy) {
        return 1;
    }
    return 0;
}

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

/*
 * Construit la liste des tailles a mesurer :
 *   - tous les entiers de 0 a n_max si n_max <= SEUIL_TOUS_LES_N ;
 *   - sinon NB_POINTS valeurs reparties regulierement de 0 a n_max.
 */
static int *construire_tailles(int n_max, int *nb) {
    int *tailles;
    int i;

    if (n_max <= SEUIL_TOUS_LES_N) {
        *nb = n_max + 1;
        tailles = malloc((size_t)*nb * sizeof *tailles);
        if (tailles == NULL) {
            return NULL;
        }
        for (i = 0; i <= n_max; i++) {
            tailles[i] = i;
        }
        return tailles;
    }

    *nb = NB_POINTS;
    tailles = malloc((size_t)*nb * sizeof *tailles);
    if (tailles == NULL) {
        return NULL;
    }
    for (i = 0; i < NB_POINTS; i++) {
        tailles[i] = (int)((long long)i * n_max / (NB_POINTS - 1));
    }
    return tailles;
}

/* Nombre de repetitions pour obtenir un temps mesurable. */
static int repetitions(int n) {
    if (n < 100) {
        return 1000;
    }
    if (n < 1000) {
        return 200;
    }
    if (n < 10000) {
        return 50;
    }
    if (n < 100000) {
        return 10;
    }
    return 3;
}

/* Temps CPU ecoule depuis debut, en millisecondes. */
static double ecoule_ms(clock_t debut) {
    return (double)(clock() - debut) * 1000.0 / (double)CLOCKS_PER_SEC;
}

/*
 * Construit une liste de n etudiants en inserant en tete.
 * Contrairement a ajouter_liste (O(n) par ajout), cette construction
 * n'est pas chronometree : elle sert seulement a preparer la mesure.
 */
static liste *construire_liste_rapide(etudiant *jeu, int n) {
    liste *l = NULL;
    int i;

    for (i = 0; i < n; i++) {
        etudiant *copie = malloc(sizeof *copie);
        liste *noeud;

        if (copie == NULL) {
            break;
        }
        *copie = jeu[i];
        noeud = creeNoeud(copie);
        if (noeud == NULL) {
            free(copie);
            break;
        }
        noeud->suivant = l;
        l = noeud;
    }
    return l;
}

/* Construit un tableau trie a partir des n premiers etudiants du jeu. */
static TabEtu construire_tableau_trie(etudiant *jeu, int n) {
    TabEtu t = {NULL, 0, 0};
    RefEtu *refs;
    int i;

    if (n <= 0) {
        return t;
    }
    refs = malloc((size_t)n * sizeof *refs);
    if (refs == NULL) {
        return t;
    }
    for (i = 0; i < n; i++) {
        refs[i].e = &jeu[i];
        refs[i].moy = moyenne_etudiant(&jeu[i]);
    }
    qsort(refs, (size_t)n, sizeof *refs, comparer_ref);

    if (InitTab(&t, n)) {
        for (i = 0; i < n; i++) {
            if (!InserTab(&t, *refs[i].e)) {
                break;
            }
        }
    }
    free(refs);
    return t;
}

/* Copie un tableau trie, avec de la place supplementaire. */
static TabEtu copier_tableau(const TabEtu *src, int extra) {
    TabEtu t = {NULL, 0, 0};
    int capacite = src->taille + extra;

    if (capacite < 1) {
        capacite = 1;
    }
    if (!InitTab(&t, capacite)) {
        return t;
    }
    if (src->taille > 0) {
        memcpy(t.E, src->E, (size_t)src->taille * sizeof *t.E);
    }
    t.taille = src->taille;
    return t;
}

/* Construit un ABR a partir des n premiers etudiants du jeu. */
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

/*
 * Mesure les trois structures a la taille n.
 * Les temps sont des temps moyens par operation (millisecondes).
 */
static void mesurer_point(etudiant *jeu, const int *ordre, int n, int n_max,
                          Mesures res[NB_STRUCTURES]) {
    int reps;
    int del_reps;
    int cand;
    int i;
    int r;

    for (i = 0; i < NB_STRUCTURES; i++) {
        res[i].insertion = 0.0;
        res[i].recherche = 0.0;
        res[i].suppression = 0.0;
        res[i].memoire = 0.0;
    }
    if (n <= 0) {
        return;
    }

    reps = repetitions(n);
    del_reps = (reps < n) ? reps : n;
    cand = (n < n_max) ? n : n - 1;

    /* ---------------- Liste ---------------- */

    /* Insertion : on part d'une liste de n elements, on chronometre les ajouts. */
    {
        liste *l = construire_liste_rapide(jeu, n);

        if (l != NULL) {
            clock_t t0 = clock();

            for (r = 0; r < reps; r++) {
                etudiant *copie = malloc(sizeof *copie);

                if (copie == NULL) {
                    break;
                }
                *copie = jeu[(cand + r) % n_max];
                l = ajouter_liste(l, copie);
            }
            res[0].insertion = ecoule_ms(t0) / (double)reps;
            detruire_liste(&l);
        }
    }

    /* Recherche puis suppression, sur une meme liste. */
    {
        liste *l = construire_liste_rapide(jeu, n);

        if (l != NULL) {
            clock_t t0 = clock();

            for (r = 0; r < reps; r++) {
                int idx = ordre[r % n];
                (void)etudiant_existe_l(l, moyenne_etudiant(&jeu[idx]));
            }
            res[0].recherche = ecoule_ms(t0) / (double)reps;

            t0 = clock();
            for (r = 0; r < del_reps; r++) {
                int idx = ordre[r % n];
                l = supprimer_etudiant(l, moyenne_etudiant(&jeu[idx]));
            }
            res[0].suppression = ecoule_ms(t0) / (double)del_reps;
            detruire_liste(&l);
        }
    }

    /* ---------------- Tableau ---------------- */

    {
        TabEtu base = construire_tableau_trie(jeu, n);

        if (base.E != NULL) {
            TabEtu t;

            /* Insertion */
            t = copier_tableau(&base, reps);
            if (t.E != NULL) {
                clock_t t0 = clock();

                for (r = 0; r < reps; r++) {
                    (void)InserTab(&t, jeu[(cand + r) % n_max]);
                }
                res[1].insertion = ecoule_ms(t0) / (double)reps;
                LibTab(&t);
            }

            /* Recherche */
            {
                clock_t t0 = clock();
                int debut = 0;
                int fin = 0;

                for (r = 0; r < reps; r++) {
                    int idx = ordre[r % n];
                    (void)Dichotomie(&base, moyenne_etudiant(&jeu[idx]),
                                     &debut, &fin);
                }
                res[1].recherche = ecoule_ms(t0) / (double)reps;
            }

            /* Suppression */
            t = copier_tableau(&base, 0);
            if (t.E != NULL) {
                clock_t t0 = clock();

                for (r = 0; r < del_reps; r++) {
                    int idx = ordre[r % n];
                    supprimer_tableau(&t, moyenne_etudiant(&jeu[idx]));
                }
                res[1].suppression = ecoule_ms(t0) / (double)del_reps;
                LibTab(&t);
            }

            LibTab(&base);
        }
    }

    /* ---------------- Arbre ---------------- */

    /* Insertion */
    {
        NoeudABR *a = construire_arbre(jeu, n);

        if (a != NULL) {
            clock_t t0 = clock();

            for (r = 0; r < reps; r++) {
                a = inserer_abr(a, jeu[(cand + r) % n_max]);
            }
            res[2].insertion = ecoule_ms(t0) / (double)reps;
            detruit_arbre(a);
        }
    }

    /* Recherche puis suppression, sur un meme arbre. */
    {
        NoeudABR *a = construire_arbre(jeu, n);

        if (a != NULL) {
            clock_t t0 = clock();
            int supprime = 0;

            for (r = 0; r < reps; r++) {
                int idx = ordre[r % n];
                (void)rechercher_abr(a, moyenne_etudiant(&jeu[idx]));
            }
            res[2].recherche = ecoule_ms(t0) / (double)reps;

            t0 = clock();
            for (r = 0; r < del_reps; r++) {
                int idx = ordre[r % n];
                a = supprimer_abr(a, moyenne_etudiant(&jeu[idx]), &supprime);
            }
            res[2].suppression = ecoule_ms(t0) / (double)del_reps;
            detruit_arbre(a);
        }
    }

    res[0].memoire = (double)n * (sizeof(liste) + sizeof(etudiant)) / 1024.0;
    res[1].memoire = (double)n * sizeof(etudiant) / 1024.0;
    res[2].memoire = (double)n * sizeof(NoeudABR) / 1024.0;
}

/* Affiche un graphe en barres horizontales pour les trois structures. */
static void afficher_barres(const char *titre, const char *unite,
                            const double valeurs[NB_STRUCTURES]) {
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

        printf(" %-8s | ", NOMS_STRUCTURES[i]);
        for (j = 0; j < largeur; j++) {
            putchar('#');
        }
        for (; j < 40; j++) {
            putchar(' ');
        }
        printf(" %10.6f %s\n", valeurs[i], unite);
    }
    printf("------------------------------------------------------------\n");
}

/* Resume terminal : comparaison au dernier point mesure. */
static void afficher_resume(int n_max, int nb, const PointMesure *pts) {
    const PointMesure *dernier = &pts[nb - 1];
    double valeurs[NB_STRUCTURES];
    int i;

    printf("\n%d points mesures de 0 a %d etudiants.\n", nb, n_max);
    printf("Temps moyen par operation au dernier point (n = %d) :\n",
           dernier->n);

    for (i = 0; i < NB_STRUCTURES; i++) {
        valeurs[i] = dernier->m[i].insertion;
    }
    afficher_barres("Insertion", "ms", valeurs);

    for (i = 0; i < NB_STRUCTURES; i++) {
        valeurs[i] = dernier->m[i].recherche;
    }
    afficher_barres("Recherche", "ms", valeurs);

    for (i = 0; i < NB_STRUCTURES; i++) {
        valeurs[i] = dernier->m[i].suppression;
    }
    afficher_barres("Suppression", "ms", valeurs);

    for (i = 0; i < NB_STRUCTURES; i++) {
        valeurs[i] = dernier->m[i].memoire;
    }
    afficher_barres("Memoire utilisee (theorique)", "Ko", valeurs);
}

/* Ecrit les mesures dans un fichier de donnees lisible par gnuplot. */
static int ecrire_donnees(int n_max, const PointMesure *pts, int nb) {
    FILE *f = fopen(FICHIER_DONNEES, "w");
    int i;

    if (f == NULL) {
        return 0;
    }
    fprintf(f, "# Croissance des operations pour n = 0 a %d\n", n_max);
    fprintf(f, "# n liste_ins tableau_ins arbre_ins"
               " liste_rech tableau_rech arbre_rech"
               " liste_sup tableau_sup arbre_sup"
               " liste_mem tableau_mem arbre_mem\n");
    fprintf(f, "# temps moyens par operation en millisecondes (ms),"
               " memoire en Ko\n");
    for (i = 0; i < nb; i++) {
        fprintf(f, "%d %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f"
                   " %.3f %.3f %.3f\n",
                pts[i].n,
                pts[i].m[0].insertion,
                pts[i].m[1].insertion,
                pts[i].m[2].insertion,
                pts[i].m[0].recherche,
                pts[i].m[1].recherche,
                pts[i].m[2].recherche,
                pts[i].m[0].suppression,
                pts[i].m[1].suppression,
                pts[i].m[2].suppression,
                pts[i].m[0].memoire,
                pts[i].m[1].memoire,
                pts[i].m[2].memoire);
    }
    return fclose(f) == 0;
}

/* Ecrit le script gnuplot : multiplot 2x2 de courbes. */
static int ecrire_script(int n_max) {
    static const char *titres[4] = {
        "Insertion (ms/op)", "Recherche (ms/op)",
        "Suppression (ms/op)", "Memoire (Ko)"
    };
    static const char *unites[4] = {"ms", "ms", "ms", "Ko"};
    static const int colonnes[4][3] = {
        {2, 3, 4},
        {5, 6, 7},
        {8, 9, 10},
        {11, 12, 13}
    };
    static const char *couleurs[3] = {"#4e79a7", "#f28e2b", "#59a14f"};
    FILE *f = fopen(FICHIER_SCRIPT, "w");
    int i;

    if (f == NULL) {
        return 0;
    }
    fprintf(f, "# Script genere par l'application - courbes de croissance\n");
    fprintf(f, "set terminal pngcairo size 1200,900 enhanced\n");
    fprintf(f, "set output '%s'\n", FICHIER_IMAGE);
    fprintf(f, "set datafile separator whitespace\n");
    fprintf(f, "set key top left\n");
    fprintf(f, "set grid\n");
    fprintf(f, "set xlabel 'n (nombre d etudiants)'\n");
    fprintf(f, "set multiplot layout 2,2"
               " title 'Croissance des operations (n = 0 a %d)' font ',14'\n",
            n_max);
    for (i = 0; i < 4; i++) {
        fprintf(f, "set title '%s'\n", titres[i]);
        fprintf(f, "set ylabel '%s'\n", unites[i]);
        fprintf(f, "plot '%s' using 1:%d with lines lw 2"
                   " lc rgb '%s' title 'Liste', \\\n",
                FICHIER_DONNEES, colonnes[i][0], couleurs[0]);
        fprintf(f, "     '' using 1:%d with lines lw 2"
                   " lc rgb '%s' title 'Tableau', \\\n",
                colonnes[i][1], couleurs[1]);
        fprintf(f, "     '' using 1:%d with lines lw 2"
                   " lc rgb '%s' title 'Arbre'\n",
                colonnes[i][2], couleurs[2]);
    }
    fprintf(f, "unset multiplot\n");
    return fclose(f) == 0;
}

/* Ecrit le fichier de donnees puis le script gnuplot. */
static int ecrire_fichiers_gnuplot(int n_max, const PointMesure *pts, int nb) {
    if (!ecrire_donnees(n_max, pts, nb)) {
        return 0;
    }
    return ecrire_script(n_max);
}

void afficher_graphes(int n) {
    etudiant *jeu;
    int *ordre;
    int *tailles;
    int nb;
    PointMesure *pts;
    int i;

    if (n <= 0) {
        printf("Taille invalide.\n");
        return;
    }
    if (n > MAX_ETUDIANTS) {
        n = MAX_ETUDIANTS;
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

    tailles = construire_tailles(n, &nb);
    if (tailles == NULL) {
        free(ordre);
        free(jeu);
        printf("Memoire insuffisante.\n");
        return;
    }

    pts = malloc((size_t)nb * sizeof *pts);
    if (pts == NULL) {
        free(tailles);
        free(ordre);
        free(jeu);
        printf("Memoire insuffisante.\n");
        return;
    }

    printf("\nMesures en cours : %d points de 0 a %d etudiants...\n", nb, n);
    fflush(stdout);

    for (i = 0; i < nb; i++) {
        pts[i].n = tailles[i];
        mesurer_point(jeu, ordre, tailles[i], n, pts[i].m);
        if ((i + 1) % 5 == 0 || i + 1 == nb) {
            printf(".");
            fflush(stdout);
        }
    }
    printf("\n");

    afficher_resume(n, nb, pts);

    if (ecrire_fichiers_gnuplot(n, pts, nb)) {
        printf("\nFichiers ecrits dans le dossier courant :\n");
        printf("  donnees : %s\n", FICHIER_DONNEES);
        printf("  script  : %s\n", FICHIER_SCRIPT);
        printf("Pour generer l'image : gnuplot %s (produit %s)\n",
               FICHIER_SCRIPT, FICHIER_IMAGE);
    } else {
        printf("\nImpossible d'ecrire %s et %s.\n",
               FICHIER_DONNEES, FICHIER_SCRIPT);
    }

    free(pts);
    free(tailles);
    free(ordre);
    free(jeu);
}
