/* tableau.c — dynamic array kept sorted by ascending average. */

#include <stdio.h>
#include <stdlib.h>

#include "tableau.h"

/* discard the rest of the stdin line */
void vider() {
    int c;
    while ((c = getchar()) != '\n')
        if (c == EOF) exit(EXIT_FAILURE);
}

/* allocate with initial capacity; returns 1 on success */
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

/* sorted insert (shift right): O(n) */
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

/* interactive insert with validation */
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

/* binary search; Debut/Fin receive the duplicate range */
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

/* interactive search, prints all matches */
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

/* interactive delete by average */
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

void AfchTabUp(TabEtu *T) {
    printf("\nAffichage des etudiant avec moyenne croissante : \n");
    for(int i = 0; i < T->taille; i++) {
        afficher_etudiant(&T->E[i]);
        printf("\n");
    }
}

/* k best students (array already sorted) */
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

/* fill with n random students */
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

/* free the buffer and reset to empty */
void LibTab(TabEtu *T) {
    free(T->E);
    T->E = NULL;
    T->taille = T->capacite = 0;
}
