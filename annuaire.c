/*
 * annuaire.c — Unified operations over the three data structures.
 *
 * This module is a thin dispatcher. It does NOT implement any data-structure
 * algorithms itself: it holds one instance of each container (list, sorted
 * array, BST) and routes every call to the right module based on the
 * `Structure` selector. The console menu and the benchmark both use it, so
 * the dispatch logic exists in exactly one place.
 *
 * Memory note: the linked list owns heap-allocated copies of students
 * (because liste.c frees them on deletion), while the array and the BST
 * store students by value. ann_ajoute/ann_charge hide that difference.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "annuaire.h"

/*
 * comparer_moyennes — qsort comparator ordering students by ascending average.
 *
 * Parameters: a, b — pointers to `etudiant` elements (qsort convention).
 * Returns: negative if a < b, positive if a > b, 0 if equal.
 * Used to produce a sorted view for display and to pre-sort the array input.
 */
static int comparer_moyennes(const void *a, const void *b) {
    float x = moyenne_etudiant((etudiant *)a);
    float y = moyenne_etudiant((etudiant *)b);
    return (x > y) - (x < y);
}

/*
 * ann_init — reset an Annuaire to the empty state.
 *
 * Parameters: an — container to initialize.
 * Effects: sets the list and tree to NULL and the array to a zeroed,
 *          unallocated state. Safe to call on a fresh or a freed container.
 */
void ann_init(Annuaire *an) {
    an->l = NULL;
    an->t.E = NULL;
    an->t.taille = 0;
    an->t.capacite = 0;
    an->a = NULL;
}

/*
 * ann_libere — release every allocation owned by the container.
 *
 * Parameters: an — container to free.
 * Effects: destroys the list (nodes AND their heap students), the array
 *          buffer, and all BST nodes, then resets the container so it can
 *          be reused or safely freed again.
 */
void ann_libere(Annuaire *an) {
    detruire_liste(&an->l);
    if (an->t.E != NULL) LibTab(&an->t);
    detruit_arbre(an->a);
    ann_init(an);
}

/*
 * ann_nom — human-readable name of a structure.
 *
 * Parameters: s — structure selector.
 * Returns: a static string used in menu titles and headers.
 */
const char *ann_nom(Structure s) {
    if (s == STR_LISTE) return "Liste chaînée";
    if (s == STR_TABLEAU) return "Tableau trié";
    return "Arbre binaire de recherche";
}

/*
 * ann_charge — bulk-load n students into one structure (setup only, untimed).
 *
 * Parameters: an — container; s — target structure; tab — source array;
 *             n — number of students to copy from tab.
 *
 * Why it exists: ann_ajoute appends to the list in O(n), so loading 100k
 * students through it would be O(n²). For SETUP ONLY, the list is built by
 * head insertion (O(1) per student), which keeps large benchmarks fast.
 * The array and the BST still use their normal insertion (ann_ajoute);
 * callers pass pre-sorted input for the array to keep that O(k).
 *
 * Effects: allocates copies for list nodes; stops early on allocation failure.
 */
void ann_charge(Annuaire *an, Structure s, etudiant *tab, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if (s == STR_LISTE) {
            etudiant *copie = malloc(sizeof *copie);
            liste *noeud;
            if (copie == NULL) return;
            *copie = tab[i];
            noeud = creeNoeud(copie);
            if (noeud == NULL) { free(copie); return; }
            noeud->suivant = an->l;   /* head insertion: O(1) */
            an->l = noeud;
        } else {
            ann_ajoute(an, s, tab[i]);
        }
    }
}

/*
 * ann_ajoute — insert a single student into the selected structure.
 *
 * Parameters: an — container; s — target structure; e — student (by value).
 * Effects: list gets a heap-allocated copy (tail append, O(n)); array uses
 *          sorted insertion with shifting (O(n)); BST uses iterative
 *          insertion (O(h)). Allocation failure is silently ignored.
 */
void ann_ajoute(Annuaire *an, Structure s, etudiant e) {
    if (s == STR_LISTE) {
        etudiant *copie = malloc(sizeof *copie);
        if (copie == NULL) return;
        *copie = e;
        an->l = ajouter_liste(an->l, copie);
    } else if (s == STR_TABLEAU) {
        InserTab(&an->t, e);
    } else {
        an->a = inserer_abr(an->a, e);
    }
}

/*
 * ann_nombre — number of students currently stored in a structure.
 *
 * Parameters: an — container; s — structure to count.
 * Returns: element count. List is counted by traversal (O(n)); array uses
 *          its cached size (O(1)); BST uses a recursive count (O(n)).
 */
int ann_nombre(Annuaire *an, Structure s) {
    liste *p;
    int n;

    if (s == STR_LISTE) {
        for (n = 0, p = an->l; p != NULL; p = p->suivant) n++;
        return n;
    }
    if (s == STR_TABLEAU) return an->t.taille;
    return taille_abr(an->a);
}

/*
 * collecter — bounded in-order traversal helper for the BST.
 *
 * Parameters: a — current node; buf — output array; cap — capacity left.
 * Returns: number of students written (never exceeds cap).
 * Note: the recursive calls receive the remaining capacity (cap - n) so the
 *       buffer can never overflow, even for a huge tree.
 */
static int collecter(NoeudABR *a, etudiant *buf, int cap) {
    int n;

    if (a == NULL) return 0;
    n = collecter(a->gauche, buf, cap);
    if (n < cap) buf[n++] = a->e;
    n += collecter(a->droit, buf + n, cap - n);
    return n;
}

/*
 * ann_liste — copy a structure's students into a flat, sorted array.
 *
 * Parameters: an — container; s — structure to read; buf — caller-allocated
 *             output array; cap — maximum number of students to write.
 * Returns: number of students written, sorted by ascending average.
 * Effects: performs a qsort on buf. Used by the display code of the menu.
 */
int ann_liste(Annuaire *an, Structure s, etudiant *buf, int cap) {
    liste *p;
    int n = 0;

    if (s == STR_LISTE) {
        for (p = an->l; p != NULL && n < cap; p = p->suivant) buf[n++] = *p->e;
    } else if (s == STR_TABLEAU) {
        for (n = 0; n < an->t.taille && n < cap; n++) buf[n] = an->t.E[n];
    } else {
        n = collecter(an->a, buf, cap);
    }
    qsort(buf, (size_t)n, sizeof *buf, comparer_moyennes);
    return n;
}

/*
 * ann_chercher — find a student by exact average.
 *
 * Parameters: an — container; s — structure to search; moy — target average.
 * Returns: pointer to the matching student INSIDE the container, or NULL.
 *          The pointer is borrowed: do not free it, and it may become
 *          invalid after an insertion/deletion in that same structure.
 * Complexity: list O(n) linear scan; array O(log n) binary search; BST O(h).
 */
etudiant *ann_chercher(Annuaire *an, Structure s, float moy) {
    liste *p;
    NoeudABR *a;
    int d = 0, f = 0, i;

    if (s == STR_LISTE) {
        for (p = an->l; p != NULL; p = p->suivant)
            if (moyenne_etudiant(p->e) == moy) return p->e;
        return NULL;
    }
    if (s == STR_TABLEAU) {
        i = Dichotomie(&an->t, moy, &d, &f);
        return i < 0 ? NULL : &an->t.E[i];
    }
    a = an->a;
    while (a != NULL) {
        float courante = moyenne_etudiant(&a->e);
        if (moy == courante) return &a->e;
        a = (moy < courante) ? a->gauche : a->droit;
    }
    return NULL;
}

/*
 * ann_trouve — boolean existence test by average.
 *
 * Parameters: an — container; s — structure; moy — target average.
 * Returns: true if at least one student has that average.
 * Simply a wrapper around ann_chercher for call sites that only need a flag.
 */
bool ann_trouve(Annuaire *an, Structure s, float moy) {
    return ann_chercher(an, s, moy) != NULL;
}

/*
 * ann_supprime — delete the first student with the given average.
 *
 * Parameters: an — container; s — structure to modify; moy — target average.
 * Effects: list frees the node and its student; array shifts the tail left
 *          by one slot; BST performs the standard three-case deletion.
 *          Nothing happens if the average is absent.
 */
void ann_supprime(Annuaire *an, Structure s, float moy) {
    int d = 0, f = 0, i, supprime;

    if (s == STR_LISTE) {
        an->l = supprimer_etudiant(an->l, moy);
    } else if (s == STR_TABLEAU) {
        i = Dichotomie(&an->t, moy, &d, &f);
        if (i < 0) return;
        for (; i < an->t.taille - 1; i++) an->t.E[i] = an->t.E[i + 1];
        an->t.taille--;
    } else {
        an->a = supprimer_abr(an->a, moy, &supprime);
    }
}
