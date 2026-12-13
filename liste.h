/* liste.h — unsorted singly linked list; nodes own their student pointer.
 * Requires etudiant.h and stdbool.h to be included first. */

#ifndef LISTE_H
#define LISTE_H

typedef struct liste{
    etudiant *e;            /* owned student */
    struct liste * suivant;
} liste;

liste * creeNoeud(etudiant *e);                  /* O(1) */
liste * ajouter_listemanu(liste * l,char *nom, char *prenom, int age, Sexe sexe, float notes[5]);   /* tail append, O(n) */
bool etudiant_existe_l(liste * l, float val);    /* O(n) */
int nombre_moyenne(liste * l, float val);        /* O(n) */
liste * supprimer_etudiant(liste *l, float val); /* first match, O(n) */
void trier_liste(liste *l);                      /* ascending, O(n^2) */
void afficher_liste_trie(liste *l);
void trier_liste_decroissant(liste *l);          /* descending, O(n^2) */
void afficher_k_meilleur_etudiant(liste *l, int k);
void detruire_liste(liste **l);  
liste * ajouter_listealea(liste * l, etudiant *e);                /* frees nodes + students */
liste *generer_liste_etudiant(liste *l, int n);

#endif
