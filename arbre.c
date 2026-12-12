#include "arbre.h"




 NoeudABR *nouveau_noeud(etudiant e)
{//O(1)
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
//moyen O(log n), pire cas O(n
//sans recursive --viter undépassement de pile sur un arbre dégénéré. 
 NoeudABR *inserer_abr(NoeudABR *a, etudiant e)
{
    NoeudABR *nouveau = nouveau_noeud(e);
    if(nouveau==NULL){
        return a ;
    }
    float moy_nouveau =moyenne_etudiant(&nouveau->e);// 3. Calcule et sauvegarde la moyenne du nouvel étudiant 
    //pour éviter de la recalculer à chaque tour de boucle
    NoeudABR *parent = NULL;// 4. 'parent' va mémoriser le nœud précédent (le futur père du nouveau nœud)
    NoeudABR *courant = a;

    
    while (courant != NULL) {
        parent = courant;
        // 7. Avant d'avancer, on sauvegarde le nœud actuel comme futur parent potentiel
        

        if (moy_nouveau < moyenne_etudiant(&courant->e))
            courant = courant->gauche;        
        else
            courant = courant->droit;        
    }

    if (parent == NULL){// 11. Si 'parent' est toujours NULL, la boucle n'a jamais tourné : l'arbre était donc vide au départ
        return nouveau;   // 12. Le nouveau nœud devient alors la nouvelle racine de l'arbre                   
    }
    
    if (moy_nouveau < moyenne_etudiant(&parent->e)) //On rattache finalement le nouveau nœud à gauche ou à droite du 'parent' trouvé
        parent->gauche = nouveau;
    else
        parent->droit = nouveau;
    return a;//return arbre puisque elle n est pas vide 
}


//moyen O(log n), pire cas O(n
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


int compter_abr(NoeudABR *a, float moyenne)//: Renvoie le nombre exact d'étudiants dans l'arbre ayant une moyenne égale à moyenne
{//moyen O(log n), pire cas O(n
    
    int nb = 0;

    while (a != NULL) {
        float moy_courant=moyenne_etudiant(&a->e);
        if (moyenne < moy_courant) {
            a = a->gauche;
        } else {
            if (moyenne == moy_courant){
                nb++;                   
              }  //les doublons a droit 
            a = a->droit;
        }
    }
    return nb;
}
NoeudABR *minimum_abr(NoeudABR *racine)//Retourne un pointeur vers le nœud contenant la plus petite moyenne à partir de racine.
{//moyen O(log n), pire cas O(n
    while (racine->gauche != NULL){
        racine = racine->gauche;
    }
    return racine;
}

static NoeudABR *supprimer_moyenne(NoeudABR *a, float  moyenne, int *supprime)//function prive puisque statique 
{
    if (a == NULL){
        return NULL;// Cas de base : moyenne introuvable

    }
    float moy_courant=moyenne_etudiant(&a->e);
    if (moyenne < moy_courant) {
        a->gauche = supprimer_moyenne(a->gauche, moyenne, supprime);//cherche a gauche 
    } else if (moyenne>moy_courant ) {a->droit=supprimer_moyenne(a->droit,moyenne,supprime);}//cherche a droit 
    else {
        *supprime = 1;//valeur trouvee signal de supprision 

        if (a->gauche == NULL && a->droit == NULL) {// cass 1 le noud n a pas de filles ,est ce que est une feille 
            free(a);
            return NULL;
        }
        if (a->gauche == NULL) {//un seul fils 
            NoeudABR *fils = a->droit;
            free(a);
            return fils;
        }
        if (a->droit == NULL) {
            NoeudABR *fils = a->gauche;
            free(a);
            return fils;
        }
        NoeudABR *succ = minimum_abr(a->droit);//cas 3 le node a deux fils 
        int inutile = 0;//paramètre fictif
        a->e = succ->e;
        
        a->droit = supprimer_moyenne(a->droit, moyenne_etudiant(&succ->e), &inutile);
    }
    return a;
}

NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime)//la suppression d'un étudiant ayant la moyenne demandée dans l'arbre.
{
    *supprime = 0;//Initialisation du témoin
    return supprimer_moyenne(a, moyenne, supprime);
}


void afficher_croissant_abr(NoeudABR *a)//O(n)
{
    if (a == NULL){
        return;}
    afficher_croissant_abr(a->gauche);
    afficher_etudiant(&a->e);
    afficher_croissant_abr(a->droit);
}

int parcours_croissant_abr(NoeudABR *a, etudiant *tab)//copier les etudiant dans le taboeu deja trie par order croissante de moyenne 
{
    int n;

    if (a == NULL){
        return 0;}
    n = parcours_croissant_abr(a->gauche, tab);//les moyenne plus petit ,et n récupère le nombre exact d'étudiants déjà placés
    tab[n] = a->e;
    n++;
    n += parcours_croissant_abr(a->droit, tab + n);
    return n;
}


static void topk_rec(NoeudABR *a, int k, int *compte)//Temps moyen O(log n + k), pire cas O(n
{
    if (a == NULL || *compte >= k)//si arbre est vide ou si on deja afficher k etudiant 
        return;
    topk_rec(a->droit, k, compte);//logicement les moyenne les plus grand a droite 
    if (*compte < k) {
        afficher_etudiant(&a->e);
        (*compte)++;
    }
    topk_rec(a->gauche, k, compte);
}

void topk_abr(NoeudABR *a, int k)
{
    int compte = 0;//compte le nombre d etudiant deja afficher 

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
    if (a == NULL){
        return 0;}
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


