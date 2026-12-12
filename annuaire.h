#ifndef ANNUAIRE_H
#define ANNUAIRE_H

#include <stdbool.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"

typedef enum { STR_LISTE, STR_TABLEAU, STR_ABR } Structure;

/* Les trois structures sont independantes : chacune a son propre jeu. */
typedef struct {
    liste *l;
    TabEtu t;
    NoeudABR *a;
} Annuaire;

void ann_init(Annuaire *an);
void ann_libere(Annuaire *an);
const char *ann_nom(Structure s);

/* Remplit une structure avec n etudiants (insertion en tete pour la liste). */
void ann_charge(Annuaire *an, Structure s, etudiant *tab, int n);

void ann_ajoute(Annuaire *an, Structure s, etudiant e);
int ann_nombre(Annuaire *an, Structure s);
/* Copie au plus cap etudiants dans buf, tries par moyenne. */
int ann_liste(Annuaire *an, Structure s, etudiant *buf, int cap);
/* Renvoie un pointeur vers l'etudiant trouve, ou NULL. */
etudiant *ann_chercher(Annuaire *an, Structure s, float moy);
bool ann_trouve(Annuaire *an, Structure s, float moy);
void ann_supprime(Annuaire *an, Structure s, float moy);

#endif
