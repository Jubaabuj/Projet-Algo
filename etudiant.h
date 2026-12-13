/* etudiant.h — student model; the rounded average is the key everywhere. */

#ifndef ETUDIANT_H
#define ETUDIANT_H
#include <math.h>

typedef enum{
    M='M',
    F='F'
}Sexe;

/* nom, prenom (49 max), age, sexe, 5 notes in [0,20] */
typedef struct etudiant{
    char nom[50];
    char prenom[50];
    int age;
    Sexe sexe;
    float notes[5];
} etudiant;

float moyenne_etudiant(etudiant *e);   /* average rounded to 2 decimals */
void afficher_etudiant(etudiant *e);
Sexe saisir_sexe(); 
<<<<<<< HEAD
etudiant * ajouteetudiant();                   /* re-prompts until M or F */
void generernom(char *nomfichier, char *resultat);   /* lit un nom au hasard dans un fichier */
=======
etudiant * ajoutetudiant(char *nom, char *prenom, int age, Sexe sexe, float notes[5]);                   /* re-prompts until M or F */
void generernom(char *nomfichier, char *resultat);          /* random name, length 10-49 */
>>>>>>> e6a8b87b7e47bca7faaf5d4fa8da8e0f5e3ddba9
etudiant* generer_etudiant();          /* random student; caller frees */

#endif
