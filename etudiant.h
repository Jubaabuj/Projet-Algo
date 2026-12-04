
#ifndef ETUDIANT_H
#define ETUDIANT_H
#include <math.h>

typedef enum{
    M='M',
    F='F'    
}Sexe;

typedef struct etudiant{
    char nom[50];
    char prenom[50];
    int age;
    Sexe sexe;
    float notes[5];
} etudiant;


float moyenne_etudiant(etudiant *e);
void afficher_etudiant(etudiant *e);
Sexe saisir_sexe();
void generernom(char mot[]);
etudiant* generer_etudiant();
 #endif