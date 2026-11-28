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


