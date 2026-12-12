/*
 * etudiant.h — Student data model and basic helpers.
 *
 * A student is identified everywhere by their GENERAL AVERAGE rounded to two
 * decimals (see moyenne_etudiant), which serves as the sort, search, delete,
 * and BST key throughout the project.
 */

#ifndef ETUDIANT_H
#define ETUDIANT_H
#include <math.h>

/* Sex of a student; stored directly as the characters 'M' and 'F'. */
typedef enum{
    M='M',
    F='F'
}Sexe;

/*
 * One student record.
 *   nom / prenom — last and first names (up to 49 chars + terminator).
 *   age          — age in years.
 *   sexe         — M or F.
 *   notes        — the five grades, each in [0, 20].
 */
typedef struct etudiant{
    char nom[50];
    char prenom[50];
    int age;
    Sexe sexe;
    float notes[5];
} etudiant;


/* General average of the five grades, rounded to two decimals. */
float moyenne_etudiant(etudiant *e);

/* Print the full student record to stdout. */
void afficher_etudiant(etudiant *e);

/* Interactively read 'M' or 'F' from stdin (re-prompts until valid). */
Sexe saisir_sexe();

/* Fill a buffer with a random uppercase name (length 10-49 + terminator). */
void generernom(char mot[]);

/* Allocate and return a fully random student (caller must free it). */
etudiant* generer_etudiant();
 #endif
