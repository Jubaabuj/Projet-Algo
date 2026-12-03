#include<stdio.h>
#include<stdlib.h>
#include"arbre.h"


int moyenne_vers_cle(float moyenne)
{
    return (int)(moyenne * 5.0f + 0.5f);
}


 NoeudABR *nouveau_noeud(etudiant e)
{
    NoeudABR *n = malloc(sizeof(NoeudABR));
    if (n == NULL) {
       printf( "Erreur : allocation memoire impossible\n");
        
    }
    n->e = e;
    n->cle = moyenne_etudiant(e);
    n->gauche = NULL;
    n->droit = NULL;
    return n;
}

//sans recursive --viter undépassement de pile sur un arbre dégénéré. 
 NoeudABR *inserer_abr(NoeudABR *a, etudiant e)
{
    NoeudABR *nouveau = nouveau_noeud(e);
    NoeudABR *parent = NULL;
    NoeudABR *courant = a;

    
    while (courant != NULL) {
        parent = courant;
        if (nouveau->cle < courant->cle)
            courant = courant->gauche;        
        else
            courant = courant->droit;        
    }

    if (parent == NULL)
        return nouveau;                      

    
    if (nouveau->cle < parent->cle)
        parent->gauche = nouveau;
    else
        parent->droit = nouveau;
    return a;
}



int rechercher_abr(NoeudABR *a, float moyenne)
{
    float  cle = moyenne;

    while (a != NULL) {
        if (cle == a->cle)
            return 1;             
        if (cle < a->cle)
            a = a->gauche;
        else
            a = a->droit;
    }
    return 0;                     
}


int compter_abr(NoeudABR *a, float moyenne)
{
    float  cle = moyenne;
    int nb = 0;

    while (a != NULL) {
        if (cle < a->cle) {
            a = a->gauche;
        } else {
            if (cle == a->cle)
                nb++;                     //les doublons a droit 
            a = a->droit;
        }
    }
    return nb;
}
NoeudABR *minimum_abr(NoeudABR *racine)
{
    while (racine->gauche != NULL)
        racine = racine->gauche;
    return racine;
}

static NoeudABR *supprimer_cle(NoeudABR *a, float  cle, int *supprime)
{
    if (a == NULL)
        return NULL;

    if (cle < a->cle) {
        a->gauche = supprimer_cle(a->gauche, cle, supprime);
    } else if (cle > a->cle) {
        a->droit = supprimer_cle(a->droit, cle, supprime);
    } else {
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
        a->cle = succ->cle;
        a->droit = supprimer_cle(a->droit, succ->cle, &inutile);
    }
    return a;
}

NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime)
{
    *supprime = 0;
    return supprimer_cle(a, moyenne, supprime);
}


void afficher_croissant_abr(NoeudABR *a)
{
    if (a == NULL)
        return;
    afficher_croissant_abr(a->gauche);
    afficher_etudiant(&a->e);
    afficher_croissant_abr(a->droit);
}

int parcours_croissant_abr(NoeudABR *a, etudiant *tab)
{
    int n;

    if (a == NULL)
        return 0;
    n = parcours_croissant_abr(a->gauche, tab);
    tab[n] = a->e;
    n++;
    n += parcours_croissant_abr(a->droit, tab + n);
    return n;
}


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

void topk_abr(NoeudABR *a, int k)
{
    int compte = 0;

    topk_rec(a, k, &compte);
}


int hauteur_abr(NoeudABR *a)
{
    int hg, hd;

    if (a == NULL)
        return 0;
    hg = hauteur_abr(a->gauche);
    hd = hauteur_abr(a->droit);
    return 1 + (hg > hd ? hg : hd);
}

int taille_abr(NoeudABR *a)
{
    if (a == NULL)
        return 0;
    return 1 + taille_abr(a->gauche) + taille_abr(a->droit);
}


void detruit_arbre(NoeudABR *a)
{
    if (a == NULL)
        return;
    detruit_arbre(a->gauche);
    detruit_arbre(a->droit);
    free(a);
}


 NoeudABR *equilibre_rec(NoeudABR *racine, etudiant *tab, int debut, int fin)
{
    int milieu;

    if (debut > fin)
        return racine;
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