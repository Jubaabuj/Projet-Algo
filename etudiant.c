/*
 * etudiant.c — Student model helpers: average computation, display,
 * interactive sex input, and random student generation.
 *
 * This module knows nothing about the containers (list, array, BST). It only
 * operates on a single `etudiant` value.
 */

#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include<time.h>
#include<math.h>

#include"etudiant.h"


/*
 * moyenne_etudiant — general average of a student, rounded to two decimals.
 *
 * Parameters: e — student to evaluate.
 * Returns: sum of the 5 grades divided by 5, rounded with lroundf to two
 *          decimal places (e.g. 12.345 -> 12.35).
 * Note: this rounded value is THE comparison key used everywhere (sorting,
 *       searching, deletion, BST ordering).
 */
float moyenne_etudiant(etudiant * e){
    float S=0;
    for(int i=0;i<5; i++){
        S=S+e->notes[i];
    }
    float m = S/5.0;
    return lroundf(m * 100) / 100.0;
}

/*
 * afficher_etudiant — print the full student record to stdout.
 *
 * Parameters: e — student to display (must not be NULL).
 * Prints name, first name, age, sex (as Homme/Femme), and the rounded
 * average on separate lines. Used by the menu's search-by-average option.
 */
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

/*
 * saisir_sexe — interactively read a sex from stdin.
 *
 * Returns: M for 'M', F for 'F'. Recursively re-prompts until a valid
 *          character is entered. (Legacy helper used by interactive input
 *          routines in tableau.c.)
 */
Sexe saisir_sexe(){
    char c;
    printf("\n sexe de l'etudiant (M/F) :");
    scanf(" %c", &c);
    if(c=='M'){
        return M;
    }
    else if (c=='F'){
        return F;
    }
    return saisir_sexe();
}

/*
 * generernom — fill a buffer with a random uppercase string.
 *
 * Parameters: mot — destination buffer, which must be large enough
 *             (50 bytes in this project: length is random in [10, 49]
 *             plus the terminating '\0').
 * Used to build random last/first names for generated students.
 */
void generernom(char mot[]) {
    int taille =rand()%40 + 10;
    for (int i=0; i<taille; i++) {
        mot[i] ='A'+ rand()%26;
    }
    mot[taille] = '\0';
}

/*
 * generer_etudiant — create one random student on the heap.
 *
 * Returns: malloc'd etudiant with random names, age in [18, 37], random sex,
 *          and 5 grades in [0, 20] (quarter-point steps). NULL on allocation
 *          failure.
 * Ownership: the CALLER owns the result and must free() it (or hand it to a
 *          container that takes ownership, such as the linked list).
 */
etudiant * generer_etudiant(){
    etudiant *e= malloc(sizeof(etudiant));
    if(e==NULL){
        return NULL;
    }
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
