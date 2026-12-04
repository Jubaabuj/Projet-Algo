#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"
#include "menu.h"
#include "graph.h"

#define CAPACITE_INITIALE 10

/* Efface l'ecran du terminal et replace le curseur en haut a gauche. */
void clear_screen(void) {
    printf("\033[2J\033[H");
}

/* Prototypes des fonctions internes au menu */
static int lire_entier(const char *invite);
static float lire_moyenne(const char *invite);
static void attendre_entree(void);
static void saisir_etudiant(etudiant *e);
static void menu_liste(void);
static void menu_tableau(void);
static void menu_arbre(void);
static void comparer_approches(void);

/* Lit un entier au clavier en vidant le buffer apres la saisie. */
static int lire_entier(const char *invite) {
    int valeur;

    printf("%s", invite);
    while (scanf("%d", &valeur) != 1) {
        vider();
        printf("Saisie invalide, recommencez : ");
    }
    vider();
    return valeur;
}

/* Lit une moyenne au clavier, verifiee dans l'intervalle [0, 20]. */
static float lire_moyenne(const char *invite) {
    float valeur;
    int ok;

    do {
        printf("%s", invite);
        ok = scanf("%f", &valeur) == 1 && valeur >= 0 && valeur <= 20;
        if (!ok) {
            printf("Moyenne invalide (0 a 20) !\n");
        }
        vider();
    } while (!ok);
    return valeur;
}

/* Attend que l'utilisateur appuie sur Entree (laisse le temps de lire). */
static void attendre_entree(void) {
    int c;

    printf("\nAppuyez sur Entree pour continuer...");
    fflush(stdout);
    while ((c = getchar()) != '\n' && c != EOF) {
        /* vide la ligne saisie */
    }
}

/* Saisie complete d'un etudiant (nom, prenom, age, sexe, notes). */
static void saisir_etudiant(etudiant *e) {
    char s;
    int ok;
    int i;

    printf("Fournir les informations suivantes :\n");
    printf("- Nom : ");
    scanf(" %49[^\n]", e->nom);
    vider();

    printf("- Prenom : ");
    scanf(" %49[^\n]", e->prenom);
    vider();

    do {
        printf("- Age : ");
        ok = scanf("%d", &e->age) == 1 && e->age > 0;
        if (!ok) {
            printf("Age invalide !\n");
        }
        vider();
    } while (!ok);

    do {
        printf("- Sexe (M/F) : ");
        ok = scanf(" %c", &s) == 1 && (s == M || s == F);
        if (!ok) {
            printf("Sexe invalide !\n");
        }
        vider();
    } while (!ok);
    e->sexe = (Sexe)s;

    for (i = 0; i < 5; i++) {
        do {
            printf("-- Note %d : ", i + 1);
            ok = scanf("%f", &e->notes[i]) == 1 &&
                 e->notes[i] >= 0 && e->notes[i] <= 20;
            if (!ok) {
                printf("Note invalide (0 a 20) !\n");
            }
            vider();
        } while (!ok);
    }
}

/* Menu principal : affiche les 5 options et renvoie le choix de l'utilisateur. */
int menu(void) {
    clear_screen();
    printf("\n==================================================\n");
    printf("       Gestionnaire d'annuaire des etudiants\n");
    printf("==================================================\n");
    printf(" 1. Utiliser la liste chainee\n");
    printf(" 2. Utiliser le tableau trie\n");
    printf(" 3. Utiliser l'arbre binaire de recherche (ABR)\n");
    printf(" 4. Comparer les approches\n");
    printf(" 5. Quitter le programme\n");
    printf("--------------------------------------------------\n");
    return lire_entier("Votre choix : ");
}

/* Sous-menu de la structure liste chainee. */
static void menu_liste(void) {
    liste *l = NULL;
    int choix;

    clear_screen();
    do {
        printf("\n--- Liste chainee ---\n");
        printf(" 1. Ajouter un etudiant\n");
        printf(" 2. Generer des etudiants aleatoires\n");
        printf(" 3. Afficher les etudiants (moyenne croissante)\n");
        printf(" 4. Rechercher par moyenne\n");
        printf(" 5. Afficher les k meilleurs etudiants\n");
        printf(" 6. Supprimer par moyenne\n");
        printf(" 7. Revenir au menu principal\n");

        choix = lire_entier("Votre choix : ");
        switch (choix) {
        case 1: {
            etudiant *e = malloc(sizeof *e);
            if (e == NULL) {
                printf("Memoire insuffisante.\n");
                break;
            }
            saisir_etudiant(e);
            l = ajouter_liste(l, e);
            printf("Etudiant ajoute a la liste.\n");
            break;
        }
        case 2: {
            int n = lire_entier("Nombre d'etudiants a generer : ");
            if (n > 0) {
                l = generer_liste_etudiant(l, n);
                printf("%d etudiant(s) genere(s).\n", n);
            } else {
                printf("Nombre invalide.\n");
            }
            break;
        }
        case 3:
            if (l == NULL) {
                printf("La liste est vide.\n");
            } else {
                afficher_liste_trie(l);
            }
            break;
        case 4: {
            float m = lire_moyenne("Moyenne a rechercher : ");
            int nb = nombre_moyenne(l, m);
            if (nb == 0) {
                printf("Aucun etudiant avec cette moyenne.\n");
            } else {
                printf("%d etudiant(s) ont cette moyenne.\n", nb);
            }
            break;
        }
        case 5: {
            int k = lire_entier("Combien de meilleurs etudiants afficher ? : ");
            if (k > 0) {
                afficher_k_meilleur_etudiant(l, k);
            } else {
                printf("Nombre invalide.\n");
            }
            break;
        }
        case 6: {
            float m = lire_moyenne("Moyenne de l'etudiant a supprimer : ");
            if (nombre_moyenne(l, m) == 0) {
                printf("Aucun etudiant avec cette moyenne.\n");
            } else {
                l = supprimer_etudiant(l, m);
                printf("Etudiant supprime.\n");
            }
            break;
        }
        case 7:
            break;
        default:
            printf("Choix invalide.\n");
            break;
        }

        if (choix != 7) {
            attendre_entree();
            clear_screen();
        }
    } while (choix != 7);

    detruire_liste(&l);
}

/* Sous-menu de la structure tableau trie. */
static void menu_tableau(void) {
    TabEtu t;
    int choix;

    if (!InitTab(&t, CAPACITE_INITIALE)) {
        return;
    }

    clear_screen();
    do {
        printf("\n--- Tableau trie ---\n");
        printf(" 1. Ajouter un etudiant\n");
        printf(" 2. Generer des etudiants aleatoires\n");
        printf(" 3. Afficher les etudiants (moyenne croissante)\n");
        printf(" 4. Rechercher par moyenne (dichotomie)\n");
        printf(" 5. Afficher les k meilleurs etudiants\n");
        printf(" 6. Supprimer par moyenne\n");
        printf(" 7. Revenir au menu principal\n");

        choix = lire_entier("Votre choix : ");
        switch (choix) {
        case 1:
            AjoutTab(&t);
            break;
        case 2:
            AleaTaB(&t);
            break;
        case 3:
            AfchTabUp(&t);
            break;
        case 4:
            RechTab(&t);
            break;
        case 5:
            TopkTab(&t);
            break;
        case 6:
            SuppTab(&t);
            break;
        case 7:
            break;
        default:
            printf("Choix invalide.\n");
            break;
        }

        if (choix != 7) {
            attendre_entree();
            clear_screen();
        }
    } while (choix != 7);

    LibTab(&t);
}

/* Sous-menu de la structure arbre binaire de recherche. */
static void menu_arbre(void) {
    NoeudABR *a = NULL;
    int choix;

    clear_screen();
    do {
        printf("\n--- Arbre binaire de recherche (ABR) ---\n");
        printf(" 1. Ajouter un etudiant\n");
        printf(" 2. Generer des etudiants aleatoires\n");
        printf(" 3. Afficher les etudiants (moyenne croissante)\n");
        printf(" 4. Rechercher par moyenne\n");
        printf(" 5. Compter les etudiants d'une moyenne\n");
        printf(" 6. Afficher les k meilleurs etudiants\n");
        printf(" 7. Supprimer par moyenne\n");
        printf(" 8. Afficher la hauteur et la taille de l'arbre\n");
        printf(" 9. Revenir au menu principal\n");

        choix = lire_entier("Votre choix : ");
        switch (choix) {
        case 1: {
            etudiant e;
            saisir_etudiant(&e);
            a = inserer_abr(a, e);
            printf("Etudiant ajoute a l'arbre.\n");
            break;
        }
        case 2: {
            int n = lire_entier("Nombre d'etudiants a generer : ");
            int i;
            if (n <= 0) {
                printf("Nombre invalide.\n");
                break;
            }
            for (i = 0; i < n; i++) {
                etudiant *tmp = generer_etudiant();
                if (tmp == NULL) {
                    printf("Memoire insuffisante.\n");
                    break;
                }
                a = inserer_abr(a, *tmp);
                free(tmp);
            }
            printf("%d etudiant(s) genere(s).\n", i);
            break;
        }
        case 3:
            if (a == NULL) {
                printf("L'arbre est vide.\n");
            } else {
                afficher_croissant_abr(a);
            }
            break;
        case 4: {
            float m = lire_moyenne("Moyenne a rechercher : ");
            if (rechercher_abr(a, m)) {
                printf("Au moins un etudiant a cette moyenne.\n");
            } else {
                printf("Aucun etudiant avec cette moyenne.\n");
            }
            break;
        }
        case 5: {
            float m = lire_moyenne("Moyenne a compter : ");
            printf("%d etudiant(s) ont cette moyenne.\n", compter_abr(a, m));
            break;
        }
        case 6: {
            int k = lire_entier("Combien de meilleurs etudiants afficher ? : ");
            if (k > 0) {
                topk_abr(a, k);
            } else {
                printf("Nombre invalide.\n");
            }
            break;
        }
        case 7: {
            float m = lire_moyenne("Moyenne de l'etudiant a supprimer : ");
            int supprime = 0;
            a = supprimer_abr(a, m, &supprime);
            if (supprime) {
                printf("Etudiant supprime.\n");
            } else {
                printf("Aucun etudiant avec cette moyenne.\n");
            }
            break;
        }
        case 8:
            printf("Hauteur : %d\n", hauteur_abr(a));
            printf("Taille  : %d\n", taille_abr(a));
            break;
        case 9:
            break;
        default:
            printf("Choix invalide.\n");
            break;
        }

        if (choix != 9) {
            attendre_entree();
            clear_screen();
        }
    } while (choix != 9);

    detruit_arbre(a);
}

/* Comparaison theorique et mesuree des trois structures (h = hauteur de l'ABR). */
static void comparer_approches(void) {
    int n;

    clear_screen();
    printf("\n=========================================================================\n");
    printf(" Comparaison des approches (h = hauteur de l'ABR)\n");
    printf("=========================================================================\n");
    printf(" Operation                  | Liste       | Tableau     | ABR\n");
    printf("----------------------------+-------------+-------------+---------------\n");
    printf(" Insertion                  | O(n)        | O(n)        | O(h)\n");
    printf(" Recherche par moyenne      | O(n)        | O(log n)    | O(h)\n");
    printf(" Suppression                | O(n)        | O(n)        | O(h)\n");
    printf(" Parcours trie              | O(n^2)      | O(n)        | O(n)\n");
    printf(" Top-k meilleurs            | O(n^2)      | O(k)        | O(h + k)\n");
    printf("=========================================================================\n");
    printf(" Notes :\n");
    printf(" - Liste : ajout en queue O(n) ; tri par tri a bulles O(n^2).\n");
    printf(" - Tableau : maintenu trie, insertion avec decalage O(n) ;\n");
    printf("   la recherche utilise la dichotomie O(log n).\n");
    printf(" - ABR : h vaut O(log n) si l'arbre est equilibre,\n");
    printf("   mais O(n) dans le pire cas (arbre degenere).\n");
    printf("=========================================================================\n");
    attendre_entree();

    clear_screen();
    {
        char invite[128];

        snprintf(invite, sizeof invite,
                 "Taille maximale du jeu de donnees (1 a %d) : ",
                 MAX_ETUDIANTS);
        n = lire_entier(invite);
    }
    if (n < 1 || n > MAX_ETUDIANTS) {
        printf("Taille invalide (1 a %d).\n", MAX_ETUDIANTS);
        attendre_entree();
        return;
    }
    if (n > 100000) {
        printf("Attention : n = %d peut prendre plusieurs minutes.\n", n);
    }

    afficher_graphes(n);
    attendre_entree();
}

/* Boucle du menu principal jusqu'a ce que l'utilisateur choisisse de quitter. */
void lancer_menu(void) {
    int choix;

    srand((unsigned)time(NULL));

    do {
        choix = menu();
        switch (choix) {
        case 1:
            menu_liste();
            break;
        case 2:
            menu_tableau();
            break;
        case 3:
            menu_arbre();
            break;
        case 4:
            comparer_approches();
            break;
        case 5:
            printf("\nAu revoir !\n");
            break;
        default:
            printf("Choix invalide, veuillez recommencer.\n");
            break;
        }
    } while (choix != 5);
}
