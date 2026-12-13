/* etudiant.c — student helpers: average, display, random generation. */

#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>
#include<math.h>

#include"etudiant.h"

/* average of the 5 grades, rounded to 2 decimals — the key used everywhere */
float moyenne_etudiant(etudiant * e){
    float S=0;
    for(int i=0;i<5; i++){
        S=S+e->notes[i];
    }
    float m = S/5.0;
    return lroundf(m * 100) / 100.0;
}

/* bubble sort ascending by average */
void trier_etudiants(etudiant *tab, int n){
    int i, j;
    for (i = 0; i < n - 1; i++) {
        int echange = 0;
        for (j = 0; j < n - 1 - i; j++) {
            if (moyenne_etudiant(&tab[j]) > moyenne_etudiant(&tab[j + 1])) {
                etudiant tmp = tab[j];
                tab[j] = tab[j + 1];
                tab[j + 1] = tmp;
                echange = 1;
            }
        }
        if (!echange) break;
    }
}

void afficher_etudiant(etudiant *e){
    printf("nom de l'etudiant : %s \n", e->nom);
    printf("prenom de l'etudiant : %s \n", e->prenom);
    printf("age de l'etudiant : %d \n", e->age);
    if (e->sexe==M){
        printf("sexe de l'etudiant : Homme \n");
    }
    else {
        printf("sexe de l'etudiant : Femme \n");
    }
    printf("moyenne de l'etudiant : %.2f \n", moyenne_etudiant(e));
}

/* re-prompts until M or F */
Sexe saisir_sexe(){
    char c;
    printf("\n sexe  (M/F) :");
    scanf(" %c", &c);
    if(c=='M'){
        return M;
    }
    else if (c=='F'){
        return F;
    }
    return saisir_sexe();
}

etudiant * ajouteetudiant(){
    etudiant *e= malloc(sizeof(etudiant));
    if(e==NULL){
        return NULL;
    }
    printf("saisir les informations des etudiant \n");
    printf("nom :");
    scanf("%s", e->nom);
    printf("\nprenom :");
    scanf("%s", e->prenom);
    printf("\nage :");
    scanf("%d",&e->age);
    e->sexe=saisir_sexe();
    for(int i=0; i<5; i++){
        printf("\nNote %d :", i+1);
        scanf("%f", &e->notes[i]);
    }
    return e;
}

/* random uppercase name, length 10-49 */
void generernom(char *nomfichier, char * resultat){
    FILE * f = fopen(nomfichier, "r");
    if(f==NULL){
        printf("erreur dans l'ouverture du fichier.");
        return;
    }
    int a = rand()%200;
    for(int i=0; i<=a; i++){
        fscanf(f,"%s", resultat);  
    }
    fclose(f);     
}

/* random student on the heap; caller frees */
etudiant * generer_etudiant(){
    etudiant *e= malloc(sizeof(etudiant));
    if(e==NULL){
        return NULL;
    }
    generernom("nom.txt", e->nom);
    e->age =rand()%20 +18;
    int c=rand()%2;
    if(c==0){
       e->sexe=M;
       generernom("prenomhomme.txt", e->prenom);
    }
    else{
       e->sexe=F;
       generernom("prenomfemme.txt", e->prenom);
    }
    for(int i=0; i<5; i++){
        int tmp=rand()%81;
        e->notes[i]=tmp/4.0;
    }
    return e;
}
