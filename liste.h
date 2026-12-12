/*
 * liste.h — Unsorted singly linked list of students.
 *
 * Ownership: every node owns its `e` pointer. Students are heap-allocated
 * and are freed together with their node (supprimer_etudiant, detruire_liste).
 * Note for includers: this header relies on `etudiant` (etudiant.h) and
 * `bool` (stdbool.h) being defined before inclusion.
 */

#ifndef LISTE_H
#define LISTE_H

/*
 * One list node.
 *   e       — owned student pointer.
 *   suivant — next node, or NULL at the tail.
 */
typedef struct liste{
    etudiant *e;
    struct liste * suivant;
} liste;

/* Allocate a node wrapping e (ownership transferred). O(1). */
liste * creeNoeud(etudiant *e);

/* Append e at the tail of the list. O(n). */
liste * ajouter_liste(liste * l, etudiant *e);

/* True if a student with average val exists. O(n). */
bool etudiant_existe_l(liste * l, float val);

/* Count students with exactly average val. O(n). */
int nombre_moyenne(liste * l, float val);

/* Delete the first student with average val (frees node and student). O(n). */
liste * supprimer_etudiant(liste *l, float val);

/* Bubble sort ascending by average. O(n^2). */
void trier_liste(liste *l);

/* Sort ascending and print every student. */
void afficher_liste_trie(liste *l);

/* Bubble sort descending by average. O(n^2). */
void trier_liste_decroissant(liste *l);

/* Print the k highest-average students. */
void afficher_k_meilleur_etudiant(liste *l, int k);

/* Free all nodes and their students, setting the head to NULL. */
void detruire_liste(liste **l);

/* Append n randomly generated students. */
liste *generer_liste_etudiant(liste *l, int n);


#endif
