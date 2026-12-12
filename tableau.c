/*
 * tableau.c — Dynamic array of students kept sorted by ascending average.
 *
 * Invariant: the elements E[0..taille-1] are always ordered by
 * moyenne_etudiant, which is what makes binary search (Dichotomie) valid.
 * Storage is by value inside a single heap buffer; the buffer grows with
 * realloc when it fills up.
 */

#include <stdio.h>
#include <stdlib.h>

#include "tableau.h"

/*
 * vider — discard the rest of the current stdin line.
 * Used after scanf to avoid leftover characters polluting the next read.
 * Exits the program on EOF (legacy interactive behavior).
 */
void vider() {
    int c;
    while ((c = getchar()) != '\n')
        if (c == EOF) exit(EXIT_FAILURE);
}

/*
 * InitTab — allocate the array's storage.
 *
 * Parameters: T — array to initialize; capacite — initial capacity
 *             (values below 1 are coerced to 1).
 * Returns: 1 on success, 0 on allocation failure (a message is printed).
 * Side effects: sets taille to 0 and capacite to the requested value.
 */
int InitTab(TabEtu *T, int capacite) {
    if (capacite < 1) capacite = 1;
    T->E = malloc(capacite*sizeof*T->E);
    if(T->E == NULL) {
        printf("Erreur : Allocation de memoire impossible");
        return 0;
    }
    T->taille = 0;
    T->capacite = capacite;
    return 1;
}

/*
 * InserTab — insert a student while preserving ascending average order.
 *
 * Parameters: T — target array; e — student to insert (by value).
 * Returns: 1 on success, 0 if a reallocation failed.
 * Implementation: doubles capacity when full, then shifts larger elements
 * one slot to the right and writes the student in its sorted position.
 * Complexity: O(n) worst case (shifting), O(1) amortized when appending
 * already-sorted input.
 */
int InserTab(TabEtu *T, etudiant e) {
    if (T->taille == T->capacite) {
        int n = T->capacite > 0 ? T->capacite * 2 : 1;
        etudiant *tmp = realloc(T->E, n * sizeof *tmp);
        if (tmp == NULL) return 0;
        T->E = tmp;
        T->capacite = n;
    }
    int j = T->taille - 1;
    while (j >= 0 && moyenne_etudiant(&e) < moyenne_etudiant(&T->E[j])) {
        T->E[j + 1] = T->E[j];
        j--;
    }
    T->E[j + 1] = e;
    T->taille++;
    return 1;
}

/*
 * AjoutTab — interactively read a full student record and insert it.
 * Prompts for name, first name, age, sex, and the 5 grades, validating each
 * field and re-prompting on invalid input.
 */
void AjoutTab(TabEtu *T) {

    etudiant e;
    printf("Fournir les informations suivantes : \n");
    printf("-Nom : ");
    scanf(" %49[^\n]",e.nom);
    vider();
    printf("-Prenom : ");
    scanf(" %49[^\n]",e.prenom);
    vider();
    int ok;
    do {
        printf("-Age : ");
        ok = scanf("%d", &e.age) == 1 && e.age > 0;
        if (!ok)
            printf("Age invalide !\n");
        vider();
    } while (!ok);
    char s;
    do {
        printf("-Sexe (M/F) : ");
        ok = scanf(" %c", &s) == 1 && (s == M || s == F);
        if (!ok) printf("Sexe invalide !\n");
            vider();
    } while (!ok);
    e.sexe = (Sexe)s;
    for (int i = 0; i < 5; i++) {
        float x;
        do {
            printf("--Note %d : ", i + 1);
            ok = scanf("%f", &x) == 1 && x >= 0 && x <= 20;
            if (!ok) printf("Note invalide !\n");
            vider();
        } while (!ok);
        e.notes[i] = x;
    }

    if (!InserTab(T, e)) printf("Ajout impossible.\n");
}

/*
 * Dichotomie — binary search for an exact average.
 *
 * Parameters: T — sorted array; moy — target average;
 *             DebutMoy / FinMoy — outputs receiving the first and last
 *             indices of the duplicate range containing that average.
 * Returns: the index of one matching element, or -1 if absent.
 * Complexity: O(log n) for the search, plus O(d) to span d duplicates.
 */
int Dichotomie(TabEtu *T, float moy, int *DebutMoy, int *FinMoy) {
    etudiant *Tab = T->E;
    int debut = 0;
    int fin = T->taille - 1;
    while(debut <= fin) {
        int milieu = (debut + fin) / 2;
        if(moy == moyenne_etudiant(&Tab[milieu])) {
            int i = milieu;
            while(i + 1 < T->taille && moyenne_etudiant(&Tab[i + 1]) == moy)
                i++;
            *FinMoy = i;
            i = milieu;
            while(i - 1 >= 0 && moyenne_etudiant(&Tab[i - 1]) == moy)
                i--;
            *DebutMoy = i;
            return milieu;
        }
        if(moy < moyenne_etudiant(&Tab[milieu]))
            fin = milieu - 1;
        else
            debut = milieu + 1;
    }
    return -1;
}

/*
 * RechTab — interactively search an average and print all matches.
 * Prompts for a value in [0, 20], runs Dichotomie, prints every student in
 * the duplicate range and the total count, or "not found".
 */
void RechTab(TabEtu *T) {
    float cible;
    printf("Moyenne a rechercher (10^2 apres virgule) : ");
    int ok;
    do{
        ok = scanf("%f", &cible) == 1 && cible >= 0 && 20 >= cible;
        if(!ok) printf("Moyenne invalide ! : ");
        vider();
    }while(!ok);
    int DebutMoy = 0, FinMoy = T->taille;
    int resultat = Dichotomie(T,cible,&DebutMoy,&FinMoy);
    if(resultat != -1) {
        for(int i = DebutMoy ; i <= FinMoy; i++) {
            afficher_etudiant(&T->E[i]);
            printf("\n");
        }
        printf("Nombre d'etudiant trouver : %d ", FinMoy - DebutMoy + 1);
    } else printf("Aucun etudiant trouver. \n");
}

/*
 * SuppTab — interactively delete one student by average.
 * Lists all students sharing the requested average, asks which numbered one
 * to delete, then shifts the tail left by one slot and decrements taille.
 */
void SuppTab(TabEtu *T) {

    float moyenne;
    int debut,fin, compteur = 0;
    printf("\nDonner la moyenne de l'etudiant a supprimer : ");
    int ok;
    do{
        ok = scanf("%f", &moyenne) == 1 && moyenne >= 0 && 20 >= moyenne ;
        if(!ok) printf("Moyenne invalide ! : ");
        vider();
    }while(!ok);
    if(Dichotomie(T,moyenne,&debut,&fin) != -1) {
        int cible,j = 0;
        printf("Etudiant trouver : \n");
        for(int i = debut ; i <= fin ; i++) {
            printf("--Etudiant %d--\n", j + 1);
            afficher_etudiant(&T->E[i]);
            compteur++;
            j++;
        }
        int ok;
        do {
            printf("Donnez le numero de l'etudiant concerner : ");
            ok = scanf("%d", &cible) == 1 && 1 <= cible && cible <= compteur;
            if(!ok) printf("Numero invalide !\n");
            vider();
        }while(!ok);
        for(int i = debut + cible - 1 ; i < T->taille - 1; i++) {
            T->E[i] = T->E[i + 1];
        }
        T->taille--;
    } else {
        printf("Aucun etudiant trouver.\n");
    }
}

/*
 * AfchTabUp — print all students in ascending average order.
 * The array is already sorted, so this is a simple O(n) traversal.
 */
void AfchTabUp(TabEtu *T) {
    printf("\nAffichage des etudiant avec moyenne croissante : \n");
    for(int i = 0; i < T->taille; i++) {
        afficher_etudiant(&T->E[i]);
        printf("\n");
    }
}

/*
 * TopkTab — print the k highest-average students.
 * Reads k interactively, clamps it to the array size, then walks the array
 * backwards (largest averages first). Complexity: O(k).
 */
void TopkTab(TabEtu *T) {
    int k,ok;
     do {
        printf("Combien de meilleurs etudiants afficher ? : ");
        ok = scanf("%d", &k) == 1 && k > 0;
        if (!ok) printf("Nombre invalide !\n");
        vider();
    } while (!ok);
    if (k > T->taille) k = T->taille;
    for(int i = T->taille - 1; i >= T->taille - k; i--) {
        printf("--Rang %d--\n", T->taille - i);
        afficher_etudiant(&T->E[i]);
        printf("\n");
    }
}

/*
 * AleaTaB — fill the array with n randomly generated students.
 * Prompts for n, pre-sets capacity/size, and inserts each generated student
 * through InserTab (which keeps the array sorted). Stops early on failure.
 */
void AleaTaB(TabEtu *T) {
    int n;
    printf("Donner le nombre d'etudiant a generer : ");
    int ok;
        do {
            ok = scanf("%d", &n) == 1 && n > 0;
            if(!ok) printf("Numero invalide !\n");
            vider();
        }while(!ok);
    T->capacite = n;
    T->taille = n;
    for(int i = 0 ; i < n ; i++) {
        etudiant *tmp = generer_etudiant();
        if(tmp == NULL || !InserTab(T, *tmp)) {
            free(tmp);
            break;
        }
        free(tmp);
    }
}

/*
 * LibTab — release the array's buffer and reset it to the empty state.
 * Safe to call on an already-empty array (free(NULL) is a no-op).
 */
void LibTab(TabEtu *T) {
    free(T->E);
    T->E = NULL;
    T->taille = T->capacite = 0;
}
