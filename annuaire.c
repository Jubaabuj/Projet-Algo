/* annuaire.c — dispatcher over the three structures (no algorithms here). */

#include <stdbool.h>
#include <stdlib.h>

#include "annuaire.h"

void ann_init(Annuaire *an) {
    an->l = NULL;
    an->t.E = NULL;
    an->t.taille = 0;
    an->t.capacite = 0;
    an->a = NULL;
}

void ann_libere(Annuaire *an) {
    detruire_liste(&an->l);
    if (an->t.E != NULL) LibTab(&an->t);
    detruit_arbre(an->a);
    ann_init(an);
}

const char *ann_nom(Structure s) {
    if (s == STR_LISTE) return "Liste chaînée";
    if (s == STR_TABLEAU) return "Tableau trié";
    return "Arbre binaire de recherche";
}

/* bulk setup; head insertion keeps the list load O(n) */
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

/* bounded in-order traversal (never exceeds cap) */
static int collecter(NoeudABR *a, etudiant *buf, int cap) {
    int n;

    if (a == NULL) return 0;
    n = collecter(a->gauche, buf, cap);
    if (n < cap) buf[n++] = a->e;
    n += collecter(a->droit, buf + n, cap - n);
    return n;
}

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
    trier_etudiants(buf, n);
    return n;
}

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

bool ann_trouve(Annuaire *an, Structure s, float moy) {
    return ann_chercher(an, s, moy) != NULL;
}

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

/* reverse in-order, stops after k: O(h + k) */
/* interactive top-k (menu option 5) */
void ann_topk(Annuaire *an, Structure s) {

    if (s == STR_LISTE) {
        afficher_k_meilleur_etudiant(an->l);
    } else if (s == STR_TABLEAU) {
        TopkTab(&(an->t));
    } else {
        topk_abr(an->a);
    }
}

/* reverse in-order, stops after k: O(h + k) */
static void topk_noeuds(NoeudABR *a, int k, int *n, etudiant *out) {
    if (a == NULL || *n >= k) return;
    topk_noeuds(a->droit, k, n, out);
    if (*n < k) out[(*n)++] = a->e;
    topk_noeuds(a->gauche, k, n, out);
}

/* same algorithm as ann_topk, without I/O; out must hold k students */
int ann_topk_n(Annuaire *an, Structure s, int k, etudiant *out) {
    int n = 0, i;
    liste *p;

    if (k <= 0) return 0;
    if (s == STR_LISTE) {
        trier_liste_decroissant(an->l);
        for (p = an->l; p != NULL && n < k; p = p->suivant) out[n++] = *p->e;
    } else if (s == STR_TABLEAU) {
        for (i = an->t.taille - 1; i >= 0 && n < k; i--) out[n++] = an->t.E[i];
    } else {
        topk_noeuds(an->a, k, &n, out);
    }
    return n;
}
void ann_alea(Annuaire *an, Structure s) {

    if (s == STR_LISTE) {
        an->l=generer_liste_etudiant(an->l);
    } else if (s == STR_TABLEAU) {
        AleaTaB(&(an->t));

    } else {
        an->a=generer_abr_etudiant(an->a);
    }
}

