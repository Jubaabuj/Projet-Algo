#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>
#include<math.h>

#include"etudiant.h"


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

Sexe saisir_sexe(){
    char c;
    printf("\n sexe de l'etudiant (H/F) :");
    scanf(" %c", &c);
    if(c=='H'){
        return M;
    }
    else if (c=='F'){
        return F;
    }
    return saisir_sexe();
}

void generernom(char mot[]) {
    int taille =rand()%40 + 10;
    for (int i=0; i<taille; i++) {
        mot[i] ='A'+ rand()%26;
    }  
    mot[taille] = '\0'; 
}

etudiant * generer_etudiant(){
    etudiant *e= malloc(sizeof(etudiant));
    if(e==NULL){
        return NULL;
    }
    Sexe sexe;
    generernom(e->nom);
    generernom(e->prenom);
    e->age =rand()%20 +18;
    int c=rand()%2;
    if(c==0){
       e->sexe=M;
    }
    else{
        e->sexe=F;
    }
    for(int i=0; i<5; i++){
        int tmp=rand()%81;
        e->notes[i]=tmp/4.0;
    }
    return e;
}  