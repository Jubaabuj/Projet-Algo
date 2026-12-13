/* annuaire.h — unified API over the three data structures. */

#ifndef ANNUAIRE_H
#define ANNUAIRE_H

#include <stdbool.h>

#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"

typedef enum { STR_LISTE, STR_TABLEAU, STR_ABR } Structure;

/* three independent containers; each holds its own students */
typedef struct {
    liste *l;
    TabEtu t;
    NoeudABR *a;
} Annuaire;

void ann_init(Annuaire *an);
void ann_libere(Annuaire *an);
const char *ann_nom(Structure s);
void ann_charge(Annuaire *an, Structure s, etudiant *tab, int n);  /* bulk setup, head insertion for the list */
void ann_ajoute(Annuaire *an, Structure s, etudiant e);
int ann_nombre(Annuaire *an, Structure s);
int ann_liste(Annuaire *an, Structure s, etudiant *buf, int cap);  /* copy up to cap, sorted; returns count */
etudiant *ann_chercher(Annuaire *an, Structure s, float moy);      /* borrowed pointer, NULL if absent */
bool ann_trouve(Annuaire *an, Structure s, float moy);
void ann_supprime(Annuaire *an, Structure s, float moy);  /* first match, no-op if absent */
void ann_topk(Annuaire *an, Structure s);  
void ann_alea(Annuaire *an, Structure s);       
void ann_topk(Annuaire *an, Structure s);                          /* interactif (menu) */
int ann_topk_n(Annuaire *an, Structure s, int k, etudiant *out);   /* silencieux (benchmark) */
#endif
