/* liste.c — singly linked list; each node owns its heap-allocated student. */

#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<stdbool.h>
#include"etudiant.h"
#include"liste.h"
#include"tableau.h"

liste * creeNoeud(etudiant *e){
    liste * l= malloc(sizeof(liste));
    if(l==NULL){
        return NULL;
    }
    l->suivant =NULL;
    l->e=e;
    return l;
}

/* tail append: O(n) */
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

/* O(n) */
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

/* O(n) */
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

/* deletes the first match (node + student): O(n) */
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

/* bubble sort ascending: O(n) if already sorted, O(n^2) worst case */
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

/* sorts then prints: O(n^2) */
void afficher_liste_trie(liste *l){
    trier_liste(l);
    while (l!=NULL){
        printf("-----------------------\n");
        afficher_etudiant(l->e);
        l=l->suivant;
    }
}

/* bubble sort descending: O(n^2) worst case */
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

/* k best students: O(n^2) */
void afficher_k_meilleur_etudiant(liste *l){
     int k,ok;
     do {
        printf("Combien de meilleurs etudiants afficher ? : ");
        ok = scanf("%d", &k) == 1 && k > 0;
        if (!ok) printf("Nombre invalide !\n");
        vider();
    } while (!ok);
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

/* frees all nodes and students: O(n) */
void detruire_liste(liste **l){
    liste * tmp;
    while(*l!=NULL){
        tmp =(*l) ->suivant;
        free((*l)->e);
        free(*l);
        *l=tmp;
    }
}

/* n tail appends: O(n^2) worst case */
liste *generer_liste_etudiant(liste *l){
    int n;
    printf("Donner le nombre d'etudiant a generer : ");
    int ok;
        do {
            ok = scanf("%d", &n) == 1 && n > 0;
            if(!ok) printf("Numero invalide !\n");
            vider();
        }while(!ok);
    while(n>0){
        l=ajouter_liste(l ,generer_etudiant());
        n--;
    }
    return l;
}
