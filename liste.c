/*
 * liste.c — Unsorted singly linked list of students.
 *
 * Ownership model: each node owns its `etudiant *e` pointer. The student is
 * heap-allocated (usually a copy made by the caller) and is freed together
 * with its node, both in supprimer_etudiant and in detruire_liste.
 * Nodes are appended at the tail (O(n)); no ordering is maintained unless a
 * sort function is called explicitly.
 */

#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<stdbool.h>
#include"etudiant.h"
#include"liste.h"



/*
 * creeNoeud — allocate a list node wrapping a student pointer.
 *
 * Parameters: e — student to store (ownership is transferred to the node).
 * Returns: new node with suivant = NULL, or NULL on allocation failure.
 * Complexity: O(1).
 */
liste * creeNoeud(etudiant *e){
    liste * l= malloc(sizeof(liste));
    if(l==NULL){
        return NULL;
    }
    l->suivant =NULL;
    l->e=e;
    return l;
}
// O(1)

/*
 * ajouter_liste — append a student at the END of the list.
 *
 * Parameters: l — current head (may be NULL); e — student to append
 *             (ownership moves into the new node).
 * Returns: the head of the list (possibly the new node if it was empty).
 * If node allocation fails, the list is returned unchanged.
 * Complexity: O(1) on an empty list, O(n) otherwise (tail traversal).
 */
liste * ajouter_liste(liste * l, etudiant *e){
    liste * new = creeNoeud(e);
    if(new==NULL){
        return l;
    }
    if (l==NULL){
        return new;
    }
    liste *tmp= l;
    while(tmp->suivant!=NULL){
          tmp=tmp->suivant;
    }
    tmp->suivant=new;
    return l;
}
/* meilleur cas : O(1) : la liste est vide
   moyens cas : O(n)
   pire cas : O(n)
*/

/*
 * etudiant_existe_l — test whether a student with the given average exists.
 *
 * Parameters: l — list head; val — target average.
 * Returns: true on the first match, false otherwise.
 * Complexity: O(1) best case (first node), O(n) average and worst case.
 */
bool etudiant_existe_l(liste * l, float val){
    if(l== NULL){
        return false;
    }
    while(l!=NULL){
        if(moyenne_etudiant(l->e)==val){
            return true;
        }
        l=l->suivant;
    }
    return false;
}
/*
meilleur cas : si l'etudiant est au debut de la liste O(1)
moyens cas : O(n)
pire cas : si il parcours toute la liste O(n)
*/

/*
 * nombre_moyenne — count students having exactly the given average.
 *
 * Parameters: l — list head; val — target average.
 * Returns: number of matches (0 if the list is empty).
 * Complexity: always O(n) because the whole list must be scanned.
 */
int nombre_moyenne(liste * l, float val){
    if(l== NULL){
        return 0;
    }
    int c=0;
    while(l!=NULL){
        if(moyenne_etudiant(l->e)==val){
            c++;
        }
        l=l->suivant;
    }
    return c;
}
/*
meilleur cas : O(n)
moyens cas : O(n)
pire cas : O(n)
*/

/*
 * supprimer_etudiant — remove the FIRST student with the given average.
 *
 * Parameters: l — list head; val — target average.
 * Returns: the (possibly new) head of the list.
 * Effects: frees both the node and its student. If no node matches, the list
 *          is returned untouched.
 * Handles the special case where the head itself matches.
 * Complexity: O(1) best case, O(n) average and worst case.
 */
liste * supprimer_etudiant(liste *l, float val){
    if(l==NULL){
        return NULL;
    }
    if(moyenne_etudiant(l->e)==val){
        liste * nv = l->suivant;
        free(l->e);
        free (l);
        return nv;

    }
    liste * tmp = l;
    while (tmp->suivant!=NULL && moyenne_etudiant(tmp->suivant->e)!=val){
         tmp=tmp->suivant;
   }
   if (tmp->suivant==NULL){
    return l;
   }
   liste * tmp2 = tmp->suivant;
   tmp->suivant=tmp2->suivant;
   free(tmp2->e);
   free(tmp2);
   return l;
}
/*
meilleur cas : si l'etudiant est au debut de la liste O(1)
moyens cas : O(n)
pire cas : O(n)
*/

/*
 * trier_liste — bubble sort the list in ASCENDING average order.
 *
 * Parameters: l — list head (modified in place).
 * Implementation: swaps the `e` pointers of adjacent nodes (not the nodes
 * themselves) until a full pass makes no swap.
 * Complexity: O(n) if already sorted, O(n^2) otherwise.
 */
void trier_liste(liste *l){
    if(l==NULL || l->suivant==NULL){
        return;
    }
    liste * ltmp;
    etudiant * tmp;
    int i=1;
    while(i!=0){
        ltmp=l;
        i=0;
        while(ltmp->suivant!=NULL){
            if(moyenne_etudiant(ltmp->e)>moyenne_etudiant(ltmp->suivant->e)){
                tmp = ltmp->e;
                ltmp->e=ltmp->suivant->e;
                ltmp->suivant->e=tmp;
                i++;
            }
        ltmp = ltmp->suivant;
        }
    }
}
/*
meilleur cas : liste deja trie O(n)
moyens cas : O(n²)
pire cas : liste trie a l'envers O(n²)
*/


/*
 * afficher_liste_trie — sort the list ascending and print every student.
 *
 * Parameters: l — list head. The list is left sorted afterwards.
 * Complexity: dominated by the bubble sort (O(n^2) worst case).
 */
void afficher_liste_trie(liste *l){
    trier_liste(l);
    while (l!=NULL){
        printf("-----------------------\n");
        afficher_etudiant(l->e);
        l=l->suivant;
    }
}
/*
meilleur cas : liste deja trie O(n)
moyens cas : O(n²)
pire cas : liste trie a l'envers O(n²)
*/

/*
 * trier_liste_decroissant — bubble sort the list in DESCENDING average order.
 * Same algorithm as trier_liste with the comparison reversed.
 */
void trier_liste_decroissant(liste *l){
    if(l==NULL || l->suivant==NULL){
        return;
    }
    liste * ltmp;
    etudiant *tmp;
    int i=1;
    while(i!=0){
        ltmp=l;
        i=0;
        while(ltmp->suivant!=NULL){
            if(moyenne_etudiant(ltmp->e)<moyenne_etudiant(ltmp->suivant->e)){
                tmp = ltmp->e;
                ltmp->e=ltmp->suivant->e;
                ltmp->suivant->e=tmp;
                i++;
            }
        ltmp = ltmp->suivant;
        }
    }
}
/*
meilleur cas : liste deja trie O(n)
moyens cas : O(n²)
pire cas : liste trie a l'envers O(n²)
*/

/*
 * afficher_k_meilleur_etudiant — print the k highest-average students.
 *
 * Parameters: l — list head; k — how many to print (nothing if k <= 0).
 * Implementation: sorts descending, then walks at most k nodes.
 * Complexity: dominated by the sort (O(n^2) worst case).
 */
void afficher_k_meilleur_etudiant(liste *l, int k){
    if(l==NULL || k<=0){
        return;
    }
    trier_liste_decroissant(l);
    printf("classement des etudiant");
    for(int i=0; i<k && l!=NULL; i++){
       printf("%d : ", i+1);
       afficher_etudiant(l->e);
       l=l->suivant;
    }
}
/*
meilleur cas : liste deja trie O(n)
moyens cas : O(n²)
pire cas : liste trie a l'envers O(n²)
*/

/*
 * detruire_liste — free the entire list.
 *
 * Parameters: l — address of the head pointer; set to NULL by the end.
 * Effects: frees every node AND every student it owns.
 * Complexity: O(n).
 */
void detruire_liste(liste **l){
    liste * tmp;
    while(*l!=NULL){
        tmp =(*l) ->suivant;
        free((*l)->e);
        free(*l);
        *l=tmp;
    }
}
/*
meilleur cas : O(n)
moyens cas : O(n)
pire cas : O(n)
*/

/*
 * generer_liste_etudiant — append n randomly generated students to a list.
 *
 * Parameters: l — existing head; n — number of students to add.
 * Returns: the head of the extended list.
 * Note: repeated tail insertion makes this O(n^2) in the worst case; for bulk
 * loading, annuaire.c uses head insertion instead.
 */
liste *generer_liste_etudiant(liste *l, int n){
    while(n>0){
        l=ajouter_liste(l ,generer_etudiant());
        n--;
    }
    return l;
}
/*
meilleur cas : O(n)
moyens cas : O(n²)
pire cas : O(n²)
*/


