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

etudiant * ajoutetudiant(char *nom, char *prenom, int age, Sexe sexe, float notes[5]) {
    etudiant *e = malloc(sizeof(etudiant));
    if (e == NULL) {
        return NULL;
    }
    strcpy(e->nom, nom);
    strcpy(e->prenom, prenom);
    e->age = age;
    e->sexe = sexe;

    for (int i = 0; i < 5; i++) {
        e->notes[i] = notes[i];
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
        fscanf(f,"%49s", resultat);  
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
