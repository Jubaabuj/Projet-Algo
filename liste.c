/* liste.c — singly linked list; each node owns its heap-allocated student. */

#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<stdbool.h>
#include"etudiant.h"
#include"liste.h"
#include"tableau.h"
#include<math.h>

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
liste * ajouter_listemanu(liste * l,char *nom, char *prenom, int age, Sexe sexe, float notes[5]){
    etudiant * e = ajoutetudiant(nom, prenom, age, sexe, notes);
    if(e==NULL){
        return l;
    }
    liste * new = creeNoeud(e);
    if(new==NULL){
        free(e);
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
    while(l!=NULL){
        if(fabsf(moyenne_etudiant(l->e) - val) < 0.001f){
            printf("l'etudiant existe bel et bien!\n");
            return true;
        }
        l=l->suivant;
    }
    printf("letudiant n'existe pas\n");
    return false;
}

/* O(n) */
int nombre_moyenne(liste * l, float val){
    if(l== NULL){
        printf("\nla liste est vide donc ne contient aucune valeur");
        return 0;
    }
    int c=0;
    while(l!=NULL){
        if(fabsf(moyenne_etudiant(l->e) - val) < 0.001f){
            c++;
        }
        l=l->suivant;
    }
    printf("\nil y a %d dont la moyenne obtenu est %.2f\n", c, val);
    return c;
}

/* deletes the first match (node + student): O(n) */
liste * supprimer_etudiant(liste *l, float val){
    if(l==NULL){
        return NULL;
    }
    if(fabsf(moyenne_etudiant(l->e) - val) < 0.001f){
        liste * nv = l->suivant;
        free(l->e);
        free (l);
        return nv;

    }
    liste * tmp = l;
    while (tmp->suivant!=NULL && fabsf(moyenne_etudiant(tmp->suivant->e) - val) >= 0.001f){
         tmp=tmp->suivant;
   }
   if (tmp->suivant==NULL){
    printf("etudiant inexistant\n");
    return l;
   }
   liste * tmp2 = tmp->suivant;
   tmp->suivant=tmp2->suivant;
   free(tmp2->e);
   free(tmp2);
   printf("etudiant supprimer\n");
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
        printf("\n");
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
void afficher_k_meilleur_etudiant(liste *l, int k){
    if(l==NULL || k<=0){
        return;
    }
    trier_liste_decroissant(l);
    printf("classement des etudiant\n");
    for(int i=0; i<k && l!=NULL; i++){
       printf("%d : ", i+1);
       afficher_etudiant(l->e);
       printf("\n");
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

liste * ajouter_listealea(liste * l,etudiant *e){
    liste * new = creeNoeud(e);
    if(new==NULL){
        free(e);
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

/* n tail appends: O(n^2) worst case */
liste *generer_liste_etudiant(liste *l, int n){
    while (n > 0) {
        etudiant *e = generer_etudiant();
        if (e == NULL) break;
        l = ajouter_listealea(l, e);
        n--;
    }
    return l;
}
