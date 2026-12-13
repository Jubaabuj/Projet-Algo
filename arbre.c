/* arbre.c — BST keyed by average; duplicates always go right. */

#include "arbre.h"
#include "etudiant.h"
#include"tableau.h"


 NoeudABR *nouveau_noeud(etudiant e)
{
    NoeudABR *n = malloc(sizeof(NoeudABR));
    if (n == NULL) {
       printf( "Erreur : allocation memoire impossible\n");
        return NULL;
    }
    n->e = e;

    n->gauche = NULL;
    n->droit = NULL;
    return n;
}

/* iterative insert, duplicates to the right: O(h) */
 NoeudABR *inserer_abr(NoeudABR *a, etudiant e)
{
    NoeudABR *nouveau = nouveau_noeud(e);
    if(nouveau==NULL){
        return a ;
    }
    float moy_nouveau =moyenne_etudiant(&nouveau->e);
    NoeudABR *parent = NULL;
    NoeudABR *courant = a;


    while (courant != NULL) {
        parent = courant;
        if (moy_nouveau < moyenne_etudiant(&courant->e))
            courant = courant->gauche;
        else
            courant = courant->droit;
    }

    if (parent == NULL){
        return nouveau;
    }

    if (moy_nouveau < moyenne_etudiant(&parent->e))
        parent->gauche = nouveau;
    else
        parent->droit = nouveau;
    return a;
}

/* O(h) */
int rechercher_abr(NoeudABR *a, float moyenne)
{


    while (a != NULL) {
        float moy_current=moyenne_etudiant(&a->e);
        if (moyenne == moy_current){
            return 1;}

        if (moyenne < moy_current)
            a = a->gauche;
        else
            a = a->droit;
    }
    return 0;
}

/* duplicates live in right subtrees: O(h + matches) */
int compter_abr(NoeudABR *a, float moyenne)
{

    int nb = 0;

    while (a != NULL) {
        float moy_courant=moyenne_etudiant(&a->e);
        if (moyenne < moy_courant) {
            a = a->gauche;
        } else {
            if (moyenne == moy_courant){
                nb++;
              }
            a = a->droit;
        }
    }
    return nb;
}

/* leftmost node (in-order successor) */
NoeudABR *minimum_abr(NoeudABR *racine)
{
    while (racine->gauche != NULL){
        racine = racine->gauche;
    }
    return racine;
}

/* classic three-case delete: O(h) */
static NoeudABR *supprimer_moyenne(NoeudABR *a, float  moyenne, int *supprime)
{
    if (a == NULL){
        return NULL;
    }
    float moy_courant=moyenne_etudiant(&a->e);
    if (moyenne < moy_courant) {
        a->gauche = supprimer_moyenne(a->gauche, moyenne, supprime);
    } else if (moyenne>moy_courant ) {a->droit=supprimer_moyenne(a->droit,moyenne,supprime);}
    else {
        *supprime = 1;

        if (a->gauche == NULL && a->droit == NULL) {
            free(a);
            return NULL;
        }
        if (a->gauche == NULL) {
            NoeudABR *fils = a->droit;
            free(a);
            return fils;
        }
        if (a->droit == NULL) {
            NoeudABR *fils = a->gauche;
            free(a);
            return fils;
        }
        NoeudABR *succ = minimum_abr(a->droit);
        int inutile = 0;
        a->e = succ->e;

        a->droit = supprimer_moyenne(a->droit, moyenne_etudiant(&succ->e), &inutile);
    }
    return a;
}

NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime)
{
    *supprime = 0;
    return supprimer_moyenne(a, moyenne, supprime);
}

void afficher_croissant_abr(NoeudABR *a)
{
    if (a == NULL){
        return;}
    afficher_croissant_abr(a->gauche);
    afficher_etudiant(&a->e);
    afficher_croissant_abr(a->droit);
}

/* in-order copy; tab must be large enough */
int parcours_croissant_abr(NoeudABR *a, etudiant *tab)
{
    int n;

    if (a == NULL){
        return 0;}
    n = parcours_croissant_abr(a->gauche, tab);
    tab[n] = a->e;
    n++;
    n += parcours_croissant_abr(a->droit, tab + n);
    return n;
}

/* reverse in-order, stops after k: O(h + k) */
static void topk_rec(NoeudABR *a, int k, int *compte)
{
    if (a == NULL || *compte >= k)
        return;
    topk_rec(a->droit, k, compte);
    if (*compte < k) {
        afficher_etudiant(&a->e);
        (*compte)++;
    }
    topk_rec(a->gauche, k, compte);
}

void topk_abr(NoeudABR *a){
    int compte = 0;
    int k,ok;
     do {
        printf("Combien de meilleurs etudiants afficher ? : ");
        ok = scanf("%d", &k) == 1 && k > 0;
        if (!ok) printf("Nombre invalide !\n");
        vider();
    } while (!ok);

    topk_rec(a, k, &compte);
}

/* O(n) */
int hauteur_abr(NoeudABR *a)
{
    int hg, hd;

    if (a == NULL)
        return 0;
    hg = hauteur_abr(a->gauche);
    hd = hauteur_abr(a->droit);
    return 1 + (hg > hd ? hg : hd);
}

/* O(n) */
int taille_abr(NoeudABR *a)
{
    if (a == NULL){
        return 0;}
    return 1 + taille_abr(a->gauche) + taille_abr(a->droit);
}

/* post-order free */
void detruit_arbre(NoeudABR *a)
{
    if (a == NULL)
        return;
    detruit_arbre(a->gauche);
    detruit_arbre(a->droit);
    free(a);
}

/* middle-first insertion keeps the height logarithmic */
 NoeudABR *equilibre_rec(NoeudABR *racine, etudiant *tab, int debut, int fin)
{
    int milieu;

    if (debut > fin){
        return racine;}
    milieu = (debut + fin) / 2;
    racine = inserer_abr(racine, tab[milieu]);
    racine = equilibre_rec(racine, tab, debut, milieu - 1);
    racine = equilibre_rec(racine, tab, milieu + 1, fin);
    return racine;
}

NoeudABR *construire_abr_equilibre(etudiant *tab, int n)
{
    return equilibre_rec(NULL, tab, 0, n - 1);
}

NoeudABR *generer_abr_etudiant(NoeudABR *a) {
    int n, ok;
    printf("Donner le nombre d'etudiants a generer : ");
    
    do {
        ok = (scanf("%d", &n) == 1 && n > 0);
        if (!ok) {
            printf("Numero invalide !\n");
        }
        vider();
    } while (!ok);

    for (int i = 0; i < n; i++) {
        etudiant *w=generer_etudiant();
        a = inserer_abr(a, *w);
        free(w);
    }
    
    return a;
}

