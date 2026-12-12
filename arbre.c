/*
 * arbre.c — Binary search tree (ABR) of students, keyed by rounded average.
 *
 * Ordering invariant: for every node, all averages in the left subtree are
 * strictly smaller, and all averages in the right subtree are greater or
 * EQUAL. In other words, duplicates are always inserted to the right, which
 * is what makes compter_abr and topk_abr work.
 * Students are stored by value inside the nodes; only nodes are malloc'd.
 * `h` in the complexity notes denotes the tree height (O(log n) balanced,
 * O(n) in the worst case of a degenerate tree).
 */

#include "arbre.h"




/*
 * nouveau_noeud — allocate and initialize a single BST node.
 *
 * Parameters: e — student to store (copied by value into the node).
 * Returns: node with both children set to NULL, or NULL on failure
 *          (an error message is printed).
 */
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

/*
 * inserer_abr — insert a student while preserving the BST invariant.
 *
 * Parameters: a — tree root (may be NULL); e — student to insert.
 * Returns: the root (which is the new node for an empty tree).
 * Implementation: ITERATIVE descent to avoid stack overflow on a degenerate
 * tree; duplicates go right. If node allocation fails, returns a unchanged.
 * Complexity: O(h).
 */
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



/*
 * rechercher_abr — test whether a student with the given average exists.
 *
 * Parameters: a — tree root; moyenne — target average.
 * Returns: 1 if found, 0 otherwise.
 * Implementation: iterative descent (left if the target is smaller, right
 * otherwise). Complexity: O(h).
 */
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


/*
 * compter_abr — count students having exactly the given average.
 *
 * Parameters: a — tree root; moyenne — target average.
 * Returns: number of matches.
 * Implementation: after the first match, keeps descending RIGHT, because all
 * duplicates live in right subtrees by the insertion invariant.
 * Complexity: O(h + matches).
 */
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
              }  //les doublons a droit
            a = a->droit;
        }
    }
    return nb;
}

/*
 * minimum_abr — node with the smallest average in a subtree.
 *
 * Parameters: racine — non-NULL subtree root.
 * Returns: the leftmost node. Used to find the in-order successor during
 * deletion of a node with two children.
 */
NoeudABR *minimum_abr(NoeudABR *racine)
{
    while (racine->gauche != NULL){
        racine = racine->gauche;
    }
    return racine;
}

/*
 * supprimer_moyenne — recursive helper deleting one matching node.
 *
 * Parameters: a — subtree root; moyenne — target average;
 *             supprime — output flag set to 1 when a node was removed.
 * Returns: the (possibly new) subtree root.
 * Handles the three classic cases: leaf (free and return NULL), one child
 * (free and splice the child in), two children (copy the in-order
 * successor's student, then delete that successor).
 * Complexity: O(h).
 */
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

/*
 * supprimer_abr — public wrapper deleting the first student with an average.
 *
 * Parameters: a — tree root; moyenne — target average;
 *             supprime — output flag, reset to 0 then set to 1 on success.
 * Returns: the (possibly new) tree root.
 */
NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime)
{
    *supprime = 0;
    return supprimer_moyenne(a, moyenne, supprime);
}


/*
 * afficher_croissant_abr — print students in ascending average order.
 * In-order traversal (left, node, right), O(n) time.
 */
void afficher_croissant_abr(NoeudABR *a)
{
    if (a == NULL){
        return;}
    afficher_croissant_abr(a->gauche);
    afficher_etudiant(&a->e);
    afficher_croissant_abr(a->droit);
}

/*
 * parcours_croissant_abr — copy students into an array in ascending order.
 *
 * Parameters: a — tree root; tab — output array, which MUST be large enough
 *             to hold every student (call taille_abr first to size it).
 * Returns: number of students written.
 * Complexity: O(n).
 */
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


/*
 * topk_rec — recursive helper printing at most k students, best averages first.
 *
 * Parameters: a — current node; k — limit; compte — running count of printed
 *             students (shared through the recursion).
 * Implementation: reverse in-order (right, node, left), stopping as soon as
 * k students have been printed. Complexity: O(h + k).
 */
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

/*
 * topk_abr — print the k highest-average students.
 * Parameters: a — tree root; k — how many to print.
 * Simply initializes the shared counter and calls topk_rec.
 */
void topk_abr(NoeudABR *a, int k)
{
    int compte = 0;

    topk_rec(a, k, &compte);
}


/*
 * hauteur_abr — height of the tree, in number of levels.
 * Returns 0 for an empty tree, 1 for a single node, and
 * 1 + max(height(left), height(right)) otherwise. Complexity: O(n).
 */
int hauteur_abr(NoeudABR *a)
{
    int hg, hd;

    if (a == NULL)
        return 0;
    hg = hauteur_abr(a->gauche);
    hd = hauteur_abr(a->droit);
    return 1 + (hg > hd ? hg : hd);
}

/*
 * taille_abr — total number of nodes in the tree.
 * Returns 0 for an empty tree; 1 + size(left) + size(right) otherwise.
 * Complexity: O(n).
 */
int taille_abr(NoeudABR *a)
{
    if (a == NULL){
        return 0;}
    return 1 + taille_abr(a->gauche) + taille_abr(a->droit);
}


/*
 * detruit_arbre — free every node of the tree (post-order traversal).
 * Students need no separate free because they are stored by value.
 * Complexity: O(n).
 */
void detruit_arbre(NoeudABR *a)
{
    if (a == NULL)
        return;
    detruit_arbre(a->gauche);
    detruit_arbre(a->droit);
    free(a);
}


/*
 * equilibre_rec — build a balanced BST from a sorted student array.
 *
 * Parameters: racine — tree built so far; tab — array sorted by average;
 *             debut / fin — inclusive index range to insert.
 * Returns: the updated root.
 * Implementation: inserts the middle element, then recurses on both halves,
 * which keeps the height logarithmic. Complexity: O(n log n).
 */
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

/*
 * construire_abr_equilibre — build a balanced tree from n sorted students.
 * Parameters: tab — array sorted by average; n — element count.
 * Returns: the root of the balanced tree.
 */
NoeudABR *construire_abr_equilibre(etudiant *tab, int n)
{
    return equilibre_rec(NULL, tab, 0, n - 1);
}


