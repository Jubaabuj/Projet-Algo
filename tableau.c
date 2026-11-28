#include <stdio.h>
#include <stdlib.h>

#include "tableau.h"

int InitTab(TabEtu *T, int capacite) {
    T->E = malloc(capacite*sizeof(T->E));
    if(T->E == NULL) {
        printf("Erreur : Allocation de memoire impossible");
        return 0;
    }
    T->taille = 0;
    T->capacite = capacite;
    return 1;
}
void AjoutTab(TabEtu *T, int taille) {
    
    etudiant e;
    printf("Fournir les informations suivantes : \n");
    printf("-Nom : ");
    scanf(" %49[^\n]",e.nom);
    printf("-Prenom : ");
    scanf(" %49[^\n]",e.prenom);
    printf("-Age : ");
    scanf("%d",&e.age);
    int i = 0;
    do{
        i++;
        if(i > 1) printf("Saisie invalide!");
        printf("-Sexe (M/F): ");
        scanf(" %c",&e.sexe);
    }while(e.sexe != M && e.sexe != F);
    for( i = 0; i < 5; i++){
        printf("--Note %d : ", i + 1);
        scanf("%f",&e.notes[i]);
    }
    
    taille++;
    for(i = 1; i < taille; i++) {
        etudiant tmp = T->E[i];
        int j = i - 1;
        while(j >= 0 && moyenne_etudiant(&tmp) < moyenne_etudiant(&T->E[j]) ) {
            T[j+1] = T[j];
            j--;
        }
         T->E[j+1] = tmp ;

    }
}


