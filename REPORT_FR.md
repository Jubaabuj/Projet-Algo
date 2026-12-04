# Projet-Algo — Gestionnaire d'annuaire d'étudiants

> Documentation complète du code : structures de données, algorithmes, interface,
> mesures de performance et génération de graphes.
>
> English version: [REPORT_EN.md](REPORT_EN.md)

Ce projet est un annuaire d'étudiants en C. Il stocke les mêmes étudiants dans
trois structures différentes — **liste chaînée**, **tableau trié** et **arbre
binaire de recherche (ABR)** — et permet de comparer leurs performances.

L'objectif pédagogique est double :

1. implémenter les opérations classiques (ajout, recherche, suppression,
   parcours trié, top-k) sur trois structures ;
2. mesurer et comparer le coût réel de ces opérations.

---

## Sommaire

1. [Vue d'ensemble](#1-vue-densemble)
2. [Compilation et exécution](#2-compilation-et-exécution)
3. [Arborescence du projet](#3-arborescence-du-projet)
4. [Modèle de données](#4-modèle-de-données)
5. [Architecture et flux d'exécution](#5-architecture-et-flux-dexécution)
6. [Structure 1 : liste chaînée](#6-structure-1--liste-chaînée)
7. [Structure 2 : tableau trié](#7-structure-2--tableau-trié)
8. [Structure 3 : arbre binaire de recherche](#8-structure-3--arbre-binaire-de-recherche)
9. [Comparaison des structures](#9-comparaison-des-structures)
10. [Interface utilisateur](#10-interface-utilisateur)
11. [Mesures et graphes gnuplot](#11-mesures-et-graphes-gnuplot)
12. [Portabilité et détails de compilation](#12-portabilité-et-détails-de-compilation)
13. [Exemple de session](#13-exemple-de-session)
14. [Bugs connus et limitations](#14-bugs-connus-et-limitations)
15. [Pistes d'amélioration](#15-pistes-damélioration)
16. [Tests et vérifications](#16-tests-et-vérifications)
17. [Répartition du travail](#17-répartition-du-travail)
18. [Glossaire](#18-glossaire)
19. [FAQ](#19-faq)

---

## 1. Vue d'ensemble

Le programme est un menu console en français. Depuis le menu principal,
l'utilisateur choisit une structure, puis manipule un annuaire en mémoire :

- ajouter un étudiant saisi au clavier ;
- générer des étudiants aléatoires ;
- afficher les étudiants par moyenne croissante ;
- rechercher les étudiants d'une moyenne donnée ;
- afficher les *k* meilleurs étudiants ;
- supprimer un étudiant par sa moyenne ;
- afficher la hauteur et la taille de l'ABR ;
- comparer les trois approches (tableau théorique, mesures, graphes).

Points importants :

- **La clé de comparaison est la moyenne générale**, arrondie à deux décimales.
- **Les données sont uniquement en mémoire** : rien n'est sauvegardé entre deux
  exécutions.
- Chaque structure est utilisée séparément ; le programme ne convertit pas une
  structure en une autre.
- Le module de mesure (`graph.c`) construit les trois structures à partir du
  **même jeu de données** pour que la comparaison soit équitable.

---

## 2. Compilation et exécution

### Prérequis

- Un compilateur C (GCC, Clang ou MinGW sous Windows).
- La bibliothèque mathématique standard (`libm`) pour `lroundf`.
- Gnuplot **uniquement** si l'on veut transformer les fichiers exportés en image.

### Compilation avec make (recommandé)

Depuis la racine du projet :

```sh
make
```

Le binaire produit s'appelle `main` (`main.exe` sous Windows avec MinGW). Autres
cibles disponibles :

```sh
make run        # compile puis lance le programme
make clean      # supprime les objets et le binaire
make distclean  # supprime aussi mesures.dat, mesures.gp et les images
```

Les variables peuvent être surchargées, par exemple :

```sh
make CFLAGS="-O2 -Wall -Wextra -std=c11"
```

### Compilation manuelle

Si `make` n'est pas disponible, depuis la racine du projet :

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Sous Windows avec MinGW, la même commande fonctionne ; `-lm` est accepté même
s'il n'est pas toujours nécessaire.

### Exécution

```sh
./main
```

Sous Windows :

```bat
main.exe
```

### Graphes (optionnel)

Après avoir utilisé l'option **4. Comparer les approches**, deux fichiers sont
créés dans le dossier courant :

```sh
gnuplot mesures.gp     # produit comparaison.png
```

Le programme ne lance pas gnuplot lui-même : il écrit seulement les fichiers.

---

## 3. Arborescence du projet

```text
Projet-Algo_mine/
├── main.c              Point d'entrée minimal (appelle lancer_menu)
├── menu.c / menu.h     Menu principal, sous-menus, saisies, écran
├── etudiant.c / .h     Type étudiant, moyenne, génération aléatoire
├── liste.c / liste.h   Liste chaînée non triée
├── tableau.c / .h      Tableau dynamique maintenu trié + dichotomie
├── arbre.c / arbre.h   Arbre binaire de recherche indexé sur la moyenne
├── graph.c / graph.h   Mesures comparatives + export gnuplot
├── Makefile            Compilation (make)
├── README.md           Résumé du projet
├── REPORT_FR.md        Ce document (français)
├── REPORT_EN.md        Version anglaise de ce document
├── REPARTITION.md      Répartition proposée du travail
└── .gitignore          Fichiers ignorés (*.exe, *.o, ...)
```

### Rôle des fichiers

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée : un seul appel à `lancer_menu()`. |
| `menu.c` | Toute l'interface : menus, validation des saisies, effacement d'écran. |
| `etudiant.c` | Modèle de données et génération aléatoire. |
| `liste.c` | Liste simplement chaînée, ajout en queue, tri à bulles, top-k. |
| `tableau.c` | Tableau dynamique trié par moyenne, recherche dichotomique. |
| `arbre.c` | ABR avec doublons à droite, parcours infixe, suppression 3 cas. |
| `graph.c` | Benchmarks des trois structures, résumé ASCII, export gnuplot (courbes). |

Le programme génère éventuellement `mesures.dat`, `mesures.gp` et
`comparaison.png` dans le dossier courant ; ces fichiers ne font pas partie du
code source. Les exécutables `main` / `main.exe` sont également des artefacts
de compilation.

---

## 4. Modèle de données

### 4.1 Le type `etudiant`

Déclaré dans `etudiant.h` :

```c
typedef enum {
    M = 'M',
    F = 'F'
} Sexe;

typedef struct etudiant {
    char nom[50];
    char prenom[50];
    int age;
    Sexe sexe;
    float notes[5];
} etudiant;
```

Champs :

| Champ | Type | Remarque |
|---|---|---|
| `nom` | `char[50]` | 49 caractères utiles + `'\0'`. |
| `prenom` | `char[50]` | Idem. |
| `age` | `int` | Aucune borne supérieure imposée à la saisie. |
| `sexe` | `Sexe` | `'M'` ou `'F'`. |
| `notes` | `float[5]` | Cinq notes entre 0 et 20. |

### 4.2 La moyenne

```c
float moyenne_etudiant(etudiant *e);
```

La fonction :

1. additionne les cinq notes ;
2. divise par 5 ;
3. arrondit à deux décimales avec `lroundf(m * 100) / 100.0`.

C'est cette valeur arrondie qui sert de **clé** partout : recherche,
suppression, tri, comparaison, indexation de l'ABR.

Conséquence importante : les comparaisons utilisent `==` sur des `float`.
Cela fonctionne ici parce que la clé est toujours recalculée par la même
fonction, à partir des mêmes notes. Il ne faut pas comparer directement une
somme brute de `float`.

### 4.3 Génération aléatoire

```c
void generernom(char mot[]);
etudiant *generer_etudiant(void);
```

`generernom()` produit un nom aléatoire de longueur 10 à 49, uniquement avec des
majuscules (`'A'` à `'Z'`). Les noms générés ressemblent donc à
`ZHTBBRNRAGYWYTYECFD...` : c'est volontaire, ce sont des données de test.

`generer_etudiant()` :

- alloue un `etudiant` avec `malloc` ;
- génère un nom et un prénom ;
- tire un âge entre 18 et 37 ;
- tire un sexe ;
- tire cinq notes de la forme `(rand() % 81) / 4.0`, donc dans
  `{0, 0.25, 0.5, ..., 20}`.

La moyenne d'un étudiant aléatoire est donc toujours un multiple de `0.05`
(401 valeurs possibles de 0 à 20). Avec beaucoup d'étudiants, les doublons de
moyenne sont fréquents : c'est important pour tester la recherche, la
suppression et le top-k.

### 4.4 Propriété de la mémoire

| Structure | Qui possède les étudiants ? | Libération |
|---|---|---|
| Liste | Chaque nœud possède un `etudiant*` alloué séparément. | `detruire_liste()` libère les étudiants et les nœuds. |
| Tableau | Le tableau possède des **valeurs** `etudiant` (copies). | `LibTab()` libère seulement le tableau. |
| ABR | Chaque nœud possède une **valeur** `etudiant`. | `detruit_arbre()` libère les nœuds. |

Cette différence explique pourquoi `graph.c` alloue des copies individuelles
avant d'insérer dans la liste : `detruire_liste()` appelle `free()` sur chaque
`e`, donc ces pointeurs doivent venir de `malloc`, pas d'un tableau.

---

## 5. Architecture et flux d'exécution

```text
main.c
  └── menu.c : lancer_menu()
        ├── menu()                         menu principal
        ├── menu_liste()      ──────────►  liste.c
        ├── menu_tableau()    ──────────►  tableau.c
        ├── menu_arbre()      ──────────►  arbre.c
        └── comparer_approches()
              └── graph.c : afficher_graphes()
                    ├── liste.c
                    ├── tableau.c
                    ├── arbre.c
                    └── écrit mesures.dat + mesures.gp
```

Responsabilités :

- `main.c` ne contient aucune logique : il appelle `lancer_menu()`.
- `menu.c` gère l'interaction et ne connaît que les API publiques des modules.
- Chaque module de structure est autonome et ne dépend que de `etudiant.h`.
- `graph.c` est un module de mesure : il utilise les trois structures sans
  modifier leur code.

---

## 6. Structure 1 : liste chaînée

### 6.1 Représentation

```c
typedef struct liste {
    etudiant *e;
    struct liste *suivant;
} liste;
```

C'est une liste **simplement chaînée**, non triée. L'ajout se fait en queue.

```text
[etudiant*] -> [etudiant*] -> [etudiant*] -> NULL
```

### 6.2 API

| Fonction | Rôle | Complexité |
|---|---|---|
| `creeNoeud(e)` | Alloue un nœud pointant vers `e`. | O(1) |
| `ajouter_liste(l, e)` | Ajoute `e` en queue. | O(n) (O(1) si vide) |
| `etudiant_existe_l(l, moy)` | Teste si un étudiant a cette moyenne. | O(n) |
| `nombre_moyenne(l, moy)` | Compte les étudiants de cette moyenne. | O(n) |
| `supprimer_etudiant(l, moy)` | Supprime la **première** occurrence. | O(n) |
| `trier_liste(l)` | Tri à bulles croissant sur les moyennes. | O(n²), O(n) au mieux |
| `afficher_liste_trie(l)` | Trie puis affiche. | O(n²) |
| `trier_liste_decroissant(l)` | Tri à bulles décroissant. | O(n²) |
| `afficher_k_meilleur_etudiant(l, k)` | Trie décroissant puis affiche k éléments. | O(n² + k) |
| `detruire_liste(&l)` | Libère étudiants + nœuds, met `l` à `NULL`. | O(n) |
| `generer_liste_etudiant(l, n)` | Ajoute n étudiants aléatoires. | O(n²) |

### 6.3 Algorithmes

**Ajout** : `ajouter_liste()` parcourt la liste jusqu'au dernier nœud, puis
chaîne le nouveau nœud. C'est pour cela que l'ajout est O(n) et non O(1) :
l'implémentation ne conserve pas de pointeur de queue.

**Recherche** : parcours linéaire. `etudiant_existe_l()` s'arrête au premier
étudiant dont la moyenne vaut la valeur cherchée. `nombre_moyenne()` parcourt
toute la liste pour compter.

**Suppression** : si la tête correspond, elle est libérée et la fonction renvoie
le deuxième nœud. Sinon, on cherche le nœud précédent celui à supprimer, on le
détache, puis on libère l'étudiant et le nœud.

**Tri** : tri à bulles sur les **pointeurs d'étudiants** (les nœuds ne bougent
pas, seuls les `e` sont échangés). Il est adaptatif : si aucun échange n'a lieu
pendant un passage, la liste est considérée triée.

**Top-k** : trie la liste en ordre décroissant, puis affiche les k premiers
éléments. Attention : cette opération **modifie l'ordre de la liste**.

### 6.4 Remarques

- La liste ne maintient pas d'ordre : tous les parcours sont linéaires.
- `supprimer_etudiant()` ne supprime qu'une seule occurrence de la moyenne.
- `detruire_liste()` libère les `etudiant*` : ne jamais lui donner des pointeurs
  vers un tableau ou des valeurs non allouées par `malloc`.
- `generer_liste_etudiant()` ne vérifie pas si `generer_etudiant()` renvoie
  `NULL` (cas de mémoire insuffisante).
- `liste.h` utilise `etudiant` et `bool` sans inclure les en-têtes
  correspondants. Les fichiers `.c` doivent inclure `<stdbool.h>` et
  `etudiant.h` **avant** `liste.h`.

---

## 7. Structure 2 : tableau trié

### 7.1 Représentation

```c
typedef struct TabEtu {
    etudiant *E;   /* tableau dynamique */
    int taille;    /* nombre d'étudiants stockés */
    int capacite;  /* nombre d'emplacements alloués */
} TabEtu;
```

Le tableau est **maintenu trié par moyenne croissante** après chaque insertion.

### 7.2 API

| Fonction | Rôle | Complexité |
|---|---|---|
| `vider()` | Vide le buffer d'entrée jusqu'au `'\n'`. | O(longueur ligne) |
| `InitTab(T, cap)` | Alloue le tableau. | O(1) |
| `InserTab(T, e)` | Insère `e` à sa place, avec décalage. | O(n), O(1) en fin |
| `AjoutTab(T)` | Saisie clavier puis `InserTab`. | O(n) |
| `Dichotomie(T, moy, &deb, &fin)` | Recherche dichotomique + bloc de doublons. | O(log n + d) |
| `RechTab(T)` | Saisie d'une moyenne et affichage des résultats. | O(log n + d) |
| `SuppTab(T)` | Saisie d'une moyenne, choix d'un étudiant, suppression. | O(n) |
| `AfchTabUp(T)` | Affiche dans l'ordre croissant. | O(n) |
| `TopkTab(T)` | Affiche les k meilleurs. | O(k) |
| `AleaTaB(T)` | Génère n étudiants aléatoires. | O(n²) |
| `LibTab(T)` | Libère le tableau. | O(1) |

### 7.3 Insertion

`InserTab()` :

1. si `taille == capacite`, double la capacité avec `realloc` ;
2. part de la fin et décale vers la droite tous les étudiants dont la moyenne
   est supérieure à celle du nouvel étudiant ;
3. insère le nouvel étudiant dans le trou.

Le pire cas est O(n) (insertion au début), le meilleur O(1) (insertion en fin,
quand la moyenne est la plus grande).

Remarque : la moyenne du nouvel étudiant est recalculée à chaque comparaison
(`moyenne_etudiant(&e)`), ce qui ajoute une constante non négligeable. Le module
de mesure le met en évidence.

### 7.4 Dichotomie

```c
int Dichotomie(TabEtu *T, float moy, int *DebutMoy, int *FinMoy);
```

La fonction fait une recherche dichotomique classique sur le tableau trié :

- compare `moy` avec la moyenne de l'élément du milieu ;
- si c'est plus petit, continue à gauche ; si c'est plus grand, à droite ;
- si c'est égal, elle étend le résultat à gauche et à droite pour trouver
  **toutes** les occurrences de la même moyenne.

Valeurs de retour et sorties :

- renvoie un index valide (un élément du bloc) si trouvé ;
- renvoie `-1` si absent ;
- en cas de succès, `*DebutMoy` reçoit le premier index du bloc et `*FinMoy` le
  dernier.

Exemple : moyennes `[8, 10, 10, 10, 15]`, recherche de `10` → renvoie `2`,
`*DebutMoy = 1`, `*FinMoy = 3`.

Complexité : O(log n + d), où `d` est le nombre de doublons.

Un bug historique existait dans l'extension à gauche :

```c
while (i - 1 < T->taille && ...)   /* faux : vrai pour i == 0 */
```

Quand le bloc commençait à l'index 0, la condition était vraie et le code lisait
`Tab[-1]` (débordement de tampon). La condition correcte est :

```c
while (i - 1 >= 0 && ...)
```

C'est cette version corrigée qui est présente dans le dépôt.

### 7.5 Suppression

`SuppTab()` :

1. demande la moyenne ;
2. appelle `Dichotomie()` pour trouver le bloc `[debut, fin]` ;
3. affiche tous les étudiants du bloc avec un numéro ;
4. demande lequel supprimer ;
5. décale les éléments suivants d'une case vers la gauche et décrémente
   `taille`.

La suppression d'un élément au début est O(n) à cause du décalage.

### 7.6 Top-k

Le tableau étant trié croissant, les k meilleurs sont les k derniers. `TopkTab()`
parcourt le tableau de la fin vers le début et s'arrête après k éléments. Si
`k > taille`, il est ramené à `taille`.

### 7.7 `vider()`

`vider()` lit des caractères jusqu'au prochain `'\n'`. Si elle rencontre `EOF`,
elle termine le programme avec `exit(EXIT_FAILURE)`. C'est pratique en
interactif, mais cela signifie qu'un programme alimenté par un pipe doit
toujours fournir les nouvelles lignes attendues.

---

## 8. Structure 3 : arbre binaire de recherche

### 8.1 Représentation

```c
typedef struct NoeudABR {
    etudiant e;
    float cle;                    /* moyenne de l'étudiant */
    struct NoeudABR *gauche;
    struct NoeudABR *droit;
} NoeudABR;
```

Chaque nœud stocke une **copie** de l'étudiant et sa clé (la moyenne arrondie).

### 8.2 Invariant et doublons

Invariant :

```text
toutes les clés du sous-arbre gauche  <  clé du nœud
toutes les clés du sous-arbre droit   >= clé du nœud
```

Autrement dit : `gauche < clé <= droit`. Les moyennes identiques vont donc dans
le **sous-arbre droit**. Cela simplifie l'insertion et la suppression, mais peut
déséquilibrer l'arbre si beaucoup de doublons arrivent dans le même ordre.

> Attention : le commentaire d'en-tête de `arbre.h` parle d'une clé égale à la
> **somme des notes**. Ce n'est plus ce que fait le code : `cle` vaut
> `moyenne_etudiant(&e)`. Le reste de la documentation décrit le comportement
> réel.

### 8.3 API

| Fonction | Rôle | Complexité |
|---|---|---|
| `inserer_abr(a, e)` | Insère une copie de `e`. | O(h) |
| `rechercher_abr(a, moy)` | Teste la présence d'une moyenne. | O(h) |
| `compter_abr(a, moy)` | Compte les nœuds de cette moyenne. | O(h + d) |
| `topk_abr(a, k)` | Affiche les k meilleurs. | O(h + k) |
| `supprimer_abr(a, moy, &ok)` | Supprime un nœud de cette moyenne. | O(h) |
| `afficher_croissant_abr(a)` | Parcours infixe (croissant). | O(n) |
| `parcours_croissant_abr(a, tab)` | Remplit `tab` en ordre croissant. | O(n) |
| `hauteur_abr(a)` | Hauteur en nombre de niveaux (0 si vide). | O(n) |
| `taille_abr(a)` | Nombre de nœuds. | O(n) |
| `detruit_arbre(a)` | Libère tous les nœuds. | O(n) |
| `construire_abr_equilibre(tab, n)` | Construit un ABR équilibré depuis un tableau trié. | O(n log n) |

`h` est la hauteur de l'arbre : O(log n) si l'arbre est équilibré, O(n) dans le
pire cas (arbre dégénéré, par exemple insertion dans l'ordre croissant).

### 8.4 Insertion

`inserer_abr()` est **itérative** (pas de récursion) :

1. crée un nouveau nœud ;
2. descend dans l'arbre en comparant les clés ;
3. attache le nouveau nœud à gauche si sa clé est strictement plus petite, à
   droite sinon.

L'insertion itérative évite les débordements de pile sur un arbre très
déséquilibré.

### 8.5 Recherche et comptage

- `rechercher_abr()` descend comme dans un ABR classique et renvoie `1` dès
  qu'elle trouve la clé, `0` sinon.
- `compter_abr()` ne s'arrête pas au premier match : quand elle trouve la clé,
  elle incrémente le compteur et continue **à droite**, puisque les doublons
  sont dans le sous-arbre droit.

### 8.6 Suppression

`supprimer_abr()` délègue à `supprimer_cle()`, récursive, qui gère les trois cas
classiques :

1. **Feuille** : libération et retour de `NULL`.
2. **Un seul enfant** : retour de l'enfant (le nœud est libéré).
3. **Deux enfants** : recherche du successeur (minimum du sous-arbre droit),
   copie de ses données dans le nœud courant, puis suppression du successeur
   dans le sous-arbre droit.

Le paramètre `int *supprime` est mis à `1` si un nœud a été supprimé, `0` sinon.
La fonction ne supprime qu'**un seul** nœud pour une moyenne donnée ; les
doublons restants ne sont pas touchés.

### 8.7 Parcours et top-k

- `afficher_croissant_abr()` fait un parcours infixe : gauche, nœud, droit. Il
  affiche donc les moyennes croissantes.
- `parcours_croissant_abr()` fait le même parcours mais stocke les étudiants
  dans un tableau fourni par l'appelant. Le tableau doit être assez grand.
- `topk_abr()` fait un parcours **inverse** (droite, nœud, gauche) et s'arrête
  après k éléments : il commence donc par les plus grandes moyennes.

### 8.8 Construction équilibrée

`construire_abr_equilibre(tab, n)` :

1. prend le milieu du tableau trié ;
2. l'insère ;
3. répète récursivement sur les moitiés gauche et droite.

Le résultat est un ABR aussi équilibré que possible. Cette fonction n'est pas
utilisée par le menu actuel, mais elle est disponible pour des expériences ou
des tests.

### 8.9 Remarques

- `nouveau_noeud()` imprime un message si `malloc` échoue mais ne renvoie pas
  `NULL` : le code déréférence ensuite un pointeur nul. C'est un cas de mémoire
  insuffisante non géré.
- Les parcours, la hauteur, la taille et la suppression sont récursifs : un
  arbre très dégénéré peut théoriquement provoquer un débordement de pile.
- L'ABR ne rééquilibre pas automatiquement : l'ordre d'insertion influence
  fortement sa hauteur.

---

## 9. Comparaison des structures

### 9.1 Complexités théoriques

| Opération | Liste | Tableau trié | ABR |
|---|---|---|---|
| Insertion | O(n) | O(n) | O(h) |
| Recherche par moyenne | O(n) | O(log n + d) | O(h) |
| Suppression | O(n) | O(n) | O(h) |
| Parcours trié | O(n²) (tri à bulles) | O(n) | O(n) |
| Top-k | O(n² + k) | O(k) | O(h + k) |
| Mémoire par étudiant | nœud + étudiant | étudiant | nœud |

Notes :

- `d` = nombre de doublons de la moyenne cherchée.
- `h` = hauteur de l'ABR : O(log n) si équilibré, O(n) au pire.
- Le tableau trié a une recherche rapide, mais insertion et suppression
  coûteuses à cause des décalages.
- La liste a des opérations simples mais linéaires ; son tri est quadratique.
- L'ABR est le plus rapide en moyenne, mais son pire cas est linéaire.

### 9.2 Mémoire (estimation)

Le module `graph.c` calcule une estimation théorique :

| Structure | Formule |
|---|---|
| Liste | `n * (sizeof(liste) + sizeof(etudiant))` |
| Tableau | `n * sizeof(etudiant)` |
| ABR | `n * sizeof(NoeudABR)` |

Ce sont des estimations : elles ignorent les allocations internes de l'allocateur
et les capacités réservées non utilisées.

### 9.3 Exemple de mesures

Exemple sur la machine de développement, avec `n = 1000` (temps moyens par
opération) :

| Structure | Insertion (µs/op) | Recherche (µs/op) | Suppression (µs/op) | Mémoire (Ko) |
|---|---:|---:|---:|---:|
| Liste | 4.240 | 3.140 | 3.320 | 140.625 |
| Tableau | 19.940 | 0.560 | 5.260 | 125.000 |
| Arbre | 0.180 | 0.120 | 0.200 | 148.438 |

Ces chiffres sont **indicatifs** : ils dépendent du processeur, du compilateur,
des options d'optimisation et de l'état du système. Ils illustrent surtout les
ordres de grandeur :

- l'ABR est très rapide sur des données aléatoires ;
- le tableau trié excelle en recherche mais paie l'insertion ;
- la liste est la plus lente en recherche et en suppression à grande échelle.

---

## 10. Interface utilisateur

### 10.1 `main.c`

```c
#include "menu.h"

int main(void) {
    lancer_menu();
    return 0;
}
```

Le point d'entrée ne fait qu'appeler la boucle du menu.

### 10.2 Menu principal

`menu()` efface l'écran, affiche les cinq options et renvoie le choix saisi :

```text
==================================================
       Gestionnaire d'annuaire des etudiants
==================================================
 1. Utiliser la liste chainee
 2. Utiliser le tableau trie
 3. Utiliser l'arbre binaire de recherche (ABR)
 4. Comparer les approches
 5. Quitter le programme
--------------------------------------------------
Votre choix :
```

### 10.3 Sous-menu liste

```text
--- Liste chainee ---
 1. Ajouter un etudiant
 2. Generer des etudiants aleatoires
 3. Afficher les etudiants (moyenne croissante)
 4. Rechercher par moyenne
 5. Afficher les k meilleurs etudiants
 6. Supprimer par moyenne
 7. Revenir au menu principal
```

L'option 4 utilise `nombre_moyenne()` : elle indique seulement **combien**
d'étudiants ont cette moyenne, sans les afficher.

### 10.4 Sous-menu tableau

```text
--- Tableau trie ---
 1. Ajouter un etudiant
 2. Generer des etudiants aleatoires
 3. Afficher les etudiants (moyenne croissante)
 4. Rechercher par moyenne (dichotomie)
 5. Afficher les k meilleurs etudiants
 6. Supprimer par moyenne
 7. Revenir au menu principal
```

Chaque option appelle directement la fonction correspondante de `tableau.c`.

### 10.5 Sous-menu arbre

```text
--- Arbre binaire de recherche (ABR) ---
 1. Ajouter un etudiant
 2. Generer des etudiants aleatoires
 3. Afficher les etudiants (moyenne croissante)
 4. Rechercher par moyenne
 5. Compter les etudiants d'une moyenne
 6. Afficher les k meilleurs etudiants
 7. Supprimer par moyenne
 8. Afficher la hauteur et la taille de l'arbre
 9. Revenir au menu principal
```

### 10.6 Saisies et validation

- `lire_entier()` : lit un entier, vide le buffer, redemande en cas d'échec.
- `lire_moyenne()` : vérifie que la valeur est dans `[0, 20]`.
- `saisir_etudiant()` : saisit nom, prénom, âge, sexe et cinq notes, avec
  validation de chaque champ.
- `attendre_entree()` : attend que l'utilisateur appuie sur Entrée pour laisser
  le temps de lire les résultats.
- `clear_screen()` : envoie la séquence ANSI `\033[2J\033[H` (efface l'écran et
  replace le curseur en haut à gauche).

Après chaque action de sous-menu (sauf retour), le programme attend Entrée puis
efface l'écran. En entrée pipée, il faut donc fournir une ligne vide après
chaque action.

### 10.7 Boucle principale

`lancer_menu()` :

1. initialise le générateur aléatoire avec `srand(time(NULL))` ;
2. appelle `menu()` ;
3. aiguille vers le sous-menu ou la comparaison ;
4. recommence jusqu'à l'option 5.

À la sortie d'un sous-menu, la structure locale est libérée
(`detruire_liste`, `LibTab`, `detruit_arbre`).

---

## 11. Mesures et graphes gnuplot

### 11.1 Rôle de `graph.c`

`afficher_graphes(int n)` :

1. génère **un seul jeu de n étudiants** avec `generer_etudiant()` ;
2. mélange l'ordre des requêtes (Fisher-Yates) ;
3. choisit les tailles à mesurer : tous les entiers de 0 à n si `n <= 200`,
   sinon 50 tailles réparties régulièrement de 0 à n ;
4. pour chaque taille, mesure le temps moyen d'une insertion, d'une recherche
   et d'une suppression dans les trois structures ;
5. affiche un résumé comparatif au dernier point mesuré ;
6. écrit `mesures.dat` et `mesures.gp` dans le dossier courant.

La taille maximale acceptée est `MAX_ETUDIANTS` (1 000 000). Au-delà de 200,
les mesures sont échantillonnées pour garder un temps d'exécution raisonnable.

Le programme **n'appelle pas gnuplot**. L'utilisateur lance lui-même :

```sh
gnuplot mesures.gp
```

ce qui produit `comparaison.png`.

### 11.2 Pourquoi un seul jeu de données ?

Si chaque structure recevait des étudiants générés séparément, les temps
mesurés porteraient sur des données différentes. Ici, les trois structures
reçoivent exactement les mêmes moyennes, donc la comparaison est équitable.

### 11.3 Pourquoi mélanger l'ordre des requêtes ?

Sans mélange, les recherches et suppressions se feraient dans l'ordre
d'insertion. Pour la liste, la suppression toucherait presque toujours la tête,
ce qui donnerait des temps artificiellement bas. Le mélange de Fisher-Yates
évite ce biais.

### 11.4 Ce qui est mesuré

Pour chaque taille `s` et chaque structure, on mesure le **temps moyen par
opération** (en microsecondes) :

- **Insertion** : on prépare une structure de `s` éléments (hors mesure), puis
  on chronomètre des insertions supplémentaires ;
- **Recherche** : plusieurs recherches de moyennes du jeu, dans l'ordre mélangé ;
- **Suppression** : plusieurs suppressions, dans l'ordre mélangé ;
- **Mémoire** : estimation théorique pour `s` éléments.

Détails d'équité :

- la préparation des structures n'est pas chronométrée ; seules les opérations
  mesurées le sont ;
- la liste est préparée par insertions en tête (O(s)) pour ne pas payer son
  ajout en queue O(s) dans la préparation ;
- le tableau est préparé à partir d'une copie triée du jeu ;
- l'ABR est construit à partir des mêmes `s` étudiants, dans l'ordre aléatoire
  du jeu.

Le nombre de répétitions s'adapte à la taille (de 1000 pour les petites tailles
à 3 pour les très grandes). Le temps est mesuré avec `clock()` (temps CPU) et
converti en microsecondes.

### 11.5 Fichier `mesures.dat`

Format : deux lignes d'en-tête commentées, puis une ligne par taille mesurée.
Les temps sont des moyennes par opération, en microsecondes.

```text
# Croissance des operations pour n = 0 a 1000
# n liste_ins tableau_ins arbre_ins liste_rech tableau_rech arbre_rech liste_sup tableau_sup arbre_sup liste_mem tableau_mem arbre_mem
# temps moyens par operation en microsecondes (us), memoire en Ko
0 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000 0.000 0.000
20 3.542000 0.764000 3.406000 0.767000 0.394000 0.081000 0.800000 0.450000 0.150000 2.812 2.500 2.969
...
1000 4.240000 19.940000 0.180000 3.140000 0.560000 0.120000 3.320000 5.260000 0.200000 140.625 125.000 148.438
```

Colonnes :

| Colonne | Contenu |
|---|---|
| 1 | `n`, nombre d'étudiants |
| 2 | Insertion liste (µs/op) |
| 3 | Insertion tableau (µs/op) |
| 4 | Insertion arbre (µs/op) |
| 5 | Recherche liste (µs/op) |
| 6 | Recherche tableau (µs/op) |
| 7 | Recherche arbre (µs/op) |
| 8 | Suppression liste (µs/op) |
| 9 | Suppression tableau (µs/op) |
| 10 | Suppression arbre (µs/op) |
| 11 | Mémoire liste (Ko) |
| 12 | Mémoire tableau (Ko) |
| 13 | Mémoire arbre (Ko) |

### 11.6 Script `mesures.gp`

Le script généré est autonome et trace quatre courbes :

```gnuplot
set terminal pngcairo size 1200,900 enhanced
set output 'comparaison.png'
set datafile separator whitespace
set key top left
set grid
set xlabel 'n (nombre d etudiants)'
set multiplot layout 2,2 title 'Croissance des operations (n = 0 a 1000)' font ',14'
set title 'Insertion (us/op)'
set ylabel 'us'
plot 'mesures.dat' using 1:2 with lines lw 2 lc rgb '#4e79a7' title 'Liste', \
     '' using 1:3 with lines lw 2 lc rgb '#f28e2b' title 'Tableau', \
     '' using 1:4 with lines lw 2 lc rgb '#59a14f' title 'Arbre'
set title 'Recherche (us/op)'
set ylabel 'us'
plot 'mesures.dat' using 1:5 with lines lw 2 lc rgb '#4e79a7' title 'Liste', \
     '' using 1:6 with lines lw 2 lc rgb '#f28e2b' title 'Tableau', \
     '' using 1:7 with lines lw 2 lc rgb '#59a14f' title 'Arbre'
set title 'Suppression (us/op)'
set ylabel 'us'
plot 'mesures.dat' using 1:8 with lines lw 2 lc rgb '#4e79a7' title 'Liste', \
     '' using 1:9 with lines lw 2 lc rgb '#f28e2b' title 'Tableau', \
     '' using 1:10 with lines lw 2 lc rgb '#59a14f' title 'Arbre'
set title 'Memoire (Ko)'
set ylabel 'Ko'
plot 'mesures.dat' using 1:11 with lines lw 2 lc rgb '#4e79a7' title 'Liste', \
     '' using 1:12 with lines lw 2 lc rgb '#f28e2b' title 'Tableau', \
     '' using 1:13 with lines lw 2 lc rgb '#59a14f' title 'Arbre'
unset multiplot
```

Il produit une image 1200×900 avec quatre sous-graphes en courbes. Les chemins
sont relatifs : lancez gnuplot depuis le dossier contenant les fichiers.

Si le terminal `pngcairo` n'est pas disponible dans votre installation, vous
pouvez remplacer la première ligne par :

```gnuplot
set terminal png size 1200,900
```

ou générer un SVG :

```gnuplot
set terminal svg size 1200,900
set output 'comparaison.svg'
```

### 11.7 Limites des mesures

- Au-delà de 200 étudiants, seules 50 tailles sont mesurées : la courbe est
  échantillonnée, pas tracée pour chaque entier.
- Les temps sont des moyennes par opération, pas des temps totaux pour n
  opérations.
- `clock()` mesure le temps CPU, pas le temps mural.
- Les résultats varient selon la machine et les options de compilation.
- Les mesures incluent les effets de cache et d'allocation mémoire.
- La mémoire est une formule théorique, pas une mesure réelle.
- Les temps très petits (quelques dixièmes de microseconde) restent sensibles
  au bruit et à la résolution de `clock()`.
- Les très grandes tailles peuvent prendre plusieurs minutes, surtout pour la
  liste et le tableau dont les opérations sont linéaires.

Pour une comparaison plus rigoureuse, il faudrait prendre la médiane de
plusieurs exécutions, fixer la graine aléatoire et compiler en `-O2`.

---

## 12. Portabilité et détails de compilation

Le code C n'utilise plus d'appels spécifiques à Linux/POSIX :

- pas de `mkdir` ;
- pas de `system()` ;
- pas d'en-têtes `<sys/stat.h>` ou `<sys/types.h>`.

Les fichiers `mesures.dat` et `mesures.gp` sont écrits dans le **dossier
courant**, avec des noms relatifs. C'est portable, mais cela signifie que le
dossier doit être accessible en écriture.

Points d'attention :

- `clear_screen()` utilise des séquences ANSI. Elles fonctionnent sur la
  plupart des terminaux modernes (Linux, macOS, Windows Terminal), mais pas
  forcément dans une vieille console Windows ou dans une sortie redirigée.
- `lroundf()` vient de `<math.h>` ; sous Linux/GCC, il faut lier avec `-lm`.
- Le code utilise des fonctionnalités C99/C11 : `bool`, déclarations au milieu
  d'un bloc, littéraux composés comme `(TabEtu){NULL, 0, 0}`. Compilez avec
  `-std=c11` (ou `-std=gnu11`).
- Un `Makefile` GNU Make est fourni (`make`, `make run`, `make clean`,
  `make distclean`). La ligne `gcc` complète reste utilisable sans `make`.

---

## 13. Exemple de session

Exemple d'enchaînement :

```text
Votre choix : 1
--- Liste chainee ---
Votre choix : 2
Nombre d'etudiants a generer : 5
5 etudiant(s) genere(s).
Appuyez sur Entree pour continuer...
Votre choix : 3
(affiche les 5 étudiants triés par moyenne croissante)
Appuyez sur Entree pour continuer...
Votre choix : 7
(retour au menu principal)
Votre choix : 4
(affiche le tableau des complexités)
Appuyez sur Entree pour continuer...
Taille maximale du jeu de donnees (1 a 1000000) : 1000
(mesures sur 50 points de 0 a 1000 + resume ASCII)
Fichiers ecrits dans le dossier courant :
  donnees : mesures.dat
  script  : mesures.gp
Pour generer l'image : gnuplot mesures.gp (produit comparaison.png)
Appuyez sur Entree pour continuer...
Votre choix : 5
Au revoir !
```

Puis, dans le terminal :

```sh
gnuplot mesures.gp
```

Crée (ou écrase) `comparaison.png`.

---

## 14. Bugs connus et limitations

### 14.1 Commentaire obsolète dans `arbre.h`

L'en-tête décrit une clé égale à la somme des notes, alors que le code stocke
la moyenne arrondie. Le comportement réel est celui décrit au §8.

### 14.2 `liste.h` n'inclut pas ses dépendances

`liste.h` utilise `etudiant` et `bool` sans inclure `etudiant.h` ni
`<stdbool.h>`. Les fichiers actuels incluent ces en-têtes avant, mais un
nouveau fichier pourrait ne pas compiler. Correction recommandée :

```c
#include <stdbool.h>
#include "etudiant.h"
```

### 14.3 `nouveau_noeud()` et l'échec de `malloc`

En cas d'échec, la fonction imprime un message mais continue et déréférence
`n->e`. Il faudrait renvoyer `NULL` et faire remonter l'erreur.

### 14.4 `generer_liste_etudiant()` ne vérifie pas `generer_etudiant()`

Si `generer_etudiant()` renvoie `NULL`, un nœud contenant `NULL` est ajouté et
plantera plus tard. Cas rare (mémoire insuffisante), mais réel.

### 14.5 Comparaison de `float` avec `==`

Toutes les clés sont des moyennes arrondies à deux décimales, recalculées par la
même fonction. Cela fonctionne en pratique, mais reste fragile. Une clé entière
en centièmes (`lroundf(moyenne * 100)`) serait plus robuste et éviterait toute
ambiguïté de représentation.

### 14.6 `vider()` termine le programme sur EOF

En entrée redirigée, si le flux se termine au mauvais moment, `vider()` appelle
`exit(EXIT_FAILURE)`. Les scripts de test doivent fournir toutes les nouvelles
lignes attendues.

### 14.7 Une seule occurrence supprimée

Les trois structures suppriment au plus un étudiant par appel. Si plusieurs
étudiants partagent la même moyenne, les autres restent présents. C'est un choix
de conception, pas un bug, mais il faut le savoir.

### 14.8 Le top-k de la liste modifie l'ordre

`afficher_k_meilleur_etudiant()` trie la liste en place. Après l'appel, la liste
n'est plus dans son ordre d'origine.

### 14.9 Récursion de l'ABR

Les parcours, la hauteur, la taille et la suppression sont récursifs. Un arbre
très déséquilibré peut entraîner une pile profonde. L'insertion, elle, est
itérative.

### 14.10 Mesures indicatives

Voir §11.7. Les chiffres sont pédagogiques, pas des benchmarks scientifiques.

### 14.11 Interface hétérogène

Dans le sous-menu liste, la recherche n'affiche que le nombre de résultats ;
dans les sous-menus tableau et arbre, elle affiche ou confirme la présence.
C'est une différence d'interface, pas un problème algorithmique.

### 14.12 Effacement d'écran ANSI

Les séquences d'échappement apparaissent dans les sorties redirigées et peuvent
ne pas fonctionner sur certains terminaux. Une détection de terminal ou une
option `--no-clear` serait plus portable.

### 14.13 Pas de persistance

Tout est perdu à la fermeture du programme. Il n'y a ni fichier de sauvegarde,
ni chargement.

### 14.14 Duplication de la suppression dans `graph.c`

`graph.c` contient une petite fonction `supprimer_tableau()` non interactive,
car `SuppTab()` lit au clavier et affiche. Une fonction publique
`SuppTabMoyenne(TabEtu*, float)` dans `tableau.c` éviterait cette duplication.

### 14.15 Dépendance à `pngcairo`

Le script gnuplot suppose un terminal `pngcairo`. Il est très courant, mais pas
universel. Voir §11.6 pour les alternatives.

---

## 15. Pistes d'amélioration

1. **Ajouter les includes manquants** dans `liste.h`.
2. **Clé entière en centièmes** au lieu de `float` pour toutes les comparaisons.
3. **Fonction de suppression non interactive** dans `tableau.c`.
4. **Persistance** : sauvegarde/chargement dans un fichier texte ou CSV.
5. **ABR équilibré** (AVL ou arbre rouge-noir) pour garantir O(log n).
6. **Recherche par nom** en plus de la moyenne.
7. **Benchmarks répétés** avec médiane et écart-type, et export CSV.
8. **Tests unitaires** (assertions ou framework léger) pour chaque module.
9. **Cibles `install` / `test`** dans le Makefile.
10. **Option `--no-clear`** ou détection de terminal.
11. **Meilleure gestion des erreurs d'allocation** dans tous les modules.
12. **Interface plus cohérente** entre les trois sous-menus.
13. **Documentation Doxygen** dans les en-têtes.
14. **Compilation en `-O2`** pour des mesures plus réalistes.

---

## 16. Tests et vérifications

### 16.1 Compilation stricte

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Aucun avertissement ne devrait apparaître.

### 16.2 AddressSanitizer / UBSan

```sh
gcc -g -fsanitize=address,undefined -std=c11 -o main_asan \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Parcours conseillés :

- ajouter, afficher, rechercher, supprimer dans les trois structures ;
- générer des étudiants dans l'ABR et afficher hauteur/taille ;
- lancer la comparaison avec `n = 500` ou `n = 1000`.

### 16.3 Cas limites

Quelques scénarios à vérifier à la main :

- lancer la comparaison avec `n = 1` ;
- rechercher une moyenne absente dans chaque structure ;
- supprimer une moyenne absente ;
- demander un top-k avec `k` supérieur au nombre d'étudiants ;
- revenir au menu puis quitter, et relancer le programme.

### 16.4 Test du module de graphes

```sh
printf '4\n\n500\n\n5\n' | ./main
ls -l mesures.dat mesures.gp
gnuplot mesures.gp
file comparaison.png
```

Attendu :

- `mesures.dat` contient une ligne par taille mesurée (50 points au-delà de
  200 étudiants) ;
- `mesures.gp` contient un `multiplot` 2×2 avec des tracés `with lines` ;
- `comparaison.png` est une image PNG 1200×900.

### 16.5 Test rapide de non-régression

```sh
printf '1\n2\n3\n\n3\n\n7\n2\n2\n3\n\n3\n\n7\n3\n2\n3\n\n3\n\n9\n5\n' | ./main
```

Chaque sous-menu doit s'ouvrir, générer trois étudiants, les afficher et revenir
au menu principal. Les lignes vides correspondent aux pauses
`attendre_entree()`.

---

## 17. Répartition du travail

D'après `REPARTITION.md` (proposition initiale) :

| Étudiant | Rôle principal |
|---|---|
| **A — MOUSSAOUI Juba** | Socle, `etudiant.c`, liste non triée, tri rapide, top-k, rapport S1. |
| **B — MEDJEDOUB Chihab** | Tableau trié, insertion, dichotomie, comptage, suppression, top-k, `main.c` / menu, rapport S2. |
| **C — BELLIL Rayane** | ABR, doublons, suppression 3 cas, parcours, libération, rapport S3. |
| **D — MESSAOUDI Oussama** | Chronométrage, jeux de données, export, courbes gnuplot, protocole et synthèse. |

Le travail d'analyse et de conclusion est prévu en commun. Chacun doit pouvoir
expliquer tout le code lors de la soutenance.

---

## 18. Glossaire

| Terme | Définition |
|---|---|
| **ABR** | Arbre binaire de recherche : arbre ordonné où gauche < nœud ≤ droit. |
| **Clé** | Valeur utilisée pour ordonner et rechercher : ici la moyenne arrondie. |
| **Dichotomie** | Recherche binaire dans un tableau trié, en divisant l'intervalle par deux. |
| **Top-k** | Les k meilleurs éléments selon un critère (ici la moyenne). |
| **Complexité O(...)** | Ordre de grandeur du coût d'un algorithme quand la taille augmente. |
| **h** | Hauteur d'un arbre (nombre de niveaux). |
| **Parcours infixe** | Gauche, nœud, droit : donne les clés croissantes dans un ABR. |
| **Doublon** | Deux étudiants ayant exactement la même moyenne. |
| **Nœud** | Élément d'une liste ou d'un arbre contenant une donnée et des liens. |
| **`malloc` / `free`** | Allocation et libération de mémoire dynamique en C. |
| **Fuite mémoire** | Mémoire allouée mais jamais libérée. |
| **Benchmark** | Mesure comparative de performances. |
| **Gnuplot** | Logiciel de tracé de courbes et de graphes. |
| **PNG** | Format d'image produit par le script gnuplot. |

---

## 19. FAQ

### Pourquoi la moyenne est-elle arrondie à deux décimales ?

Pour que deux étudiants ayant les mêmes notes aient exactement la même clé, et
pour que l'utilisateur puisse saisir une moyenne « propre » comme `12.35`.
L'arrondi est appliqué par `moyenne_etudiant()`.

### Pourquoi les doublons vont-ils à droite dans l'ABR ?

C'est l'invariant choisi : `gauche < clé <= droit`. Cela rend l'insertion et le
comptage simples. L'inconvénient est qu'un grand nombre de doublons peut
déséquilibrer l'arbre.

### Pourquoi l'ajout dans la liste est-il O(n) alors qu'une liste chaînée peut
être O(1) ?

Parce que l'implémentation ajoute en **queue** et n'a pas de pointeur vers le
dernier nœud : il faut parcourir toute la liste. Un ajout en tête serait O(1),
mais changerait l'ordre d'affichage.

### Pourquoi le tableau est-il plus lent que l'ABR en insertion ?

Le tableau décale des éléments à chaque insertion (O(n)) et recalcule la moyenne
plusieurs fois. L'ABR descend simplement de la racine vers une feuille (O(h)),
et `h` est souvent bien plus petit que `n`.

### Pourquoi le programme n'appelle-t-il pas gnuplot ?

Pour rester portable : `system()` et les chemins d'exécution dépendent du
système. Le programme écrit les fichiers, et l'utilisateur lance gnuplot
lui-même.

### Pourquoi les noms générés sont-ils illisibles ?

`generernom()` génère des majuscules aléatoires pour créer rapidement des
données de test. Ce ne sont pas de vrais noms.

### Puis-je utiliser mes propres étudiants ?

Oui, avec l'option 1 des sous-menus (saisie manuelle). Vous pouvez aussi
modifier `generer_etudiant()` ou écrire un chargeur de fichier.

---

*Fin de la documentation.*
