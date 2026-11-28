#include <stdio.h>
#include <stdlib.h>

#include "tableau.h"

void vider() {
    int c;
    while ((c = getchar()) != '\n')
        if (c == EOF) exit(EXIT_FAILURE);
}
int InitTab(TabEtu *T, int capacite) {
    T->E = malloc(capacite*sizeof*T->E);
    if(T->E == NULL) {
        printf("Erreur : Allocation de memoire impossible");
        return 0;
    }
    T->taille = 0;
    T->capacite = capacite;
    return 1;
}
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

    int j = T->taille - 1;
    while (j >= 0 && moyenne_etudiant(&e) < moyenne_etudiant(&T->E[j])) {
        T->E[j + 1] = T->E[j];
        j--;
    }
    T->E[j + 1] = e;
    T->taille++;
}
int Dichotomie(TabEtu *T, float moy, int *DebutMoy, int *FinMoy) {
    etudiant *Tab = T->E;
    int debut = 0,i = 0;
    int fin = T->taille - 1;
    while(debut <= fin) {
        int milieu = (debut + fin) / 2;
        if(moy == moyenne_etudiant(&Tab[milieu])) {
            while(moyenne_etudiant(&Tab[milieu + i]) == moy) 
                i++;
            *FinMoy = milieu + i - 1;
            i = 0; 
            while(moyenne_etudiant(&Tab[milieu - i]) == moy) 
                i++;
            *DebutMoy = milieu - i + 1;
            return milieu;
        }
        if(moy < moyenne_etudiant(&Tab[milieu])) 
            debut = milieu + 1;
        else 
            fin = milieu - 1;
    }
    return -1;
}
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

