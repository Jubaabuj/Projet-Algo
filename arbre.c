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
    n->cle = moyenne_vers_cle(moyenne_etudiant(e));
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
    int cle = moyenne_vers_cle(moyenne);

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
    int cle = moyenne_vers_cle(moyenne);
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
