# Projet-Algo — Gestionnaire d'annuaire d'étudiants

Annuaire d'étudiants en C, avec un menu console en français. Vous choisissez la
structure utilisée : liste chaînée, tableau trié ou arbre binaire de recherche
(ABR).

## Fonctionnalités

Le programme permet de :

- choisir la structure (liste, tableau trié ou ABR) ;
- ajouter un étudiant aléatoire ;
- afficher les étudiants ;
- rechercher une moyenne (les informations de l'étudiant trouvé sont
  affichées) ;
- supprimer une moyenne ;
- comparer les trois approches : complexités théoriques O(), puis temps
  d'insertion, de recherche, de suppression et mémoire.

La clé de comparaison est la **moyenne générale arrondie à deux décimales**.
Toutes les données sont stockées en mémoire : rien n'est sauvegardé entre deux
exécutions.

## Prérequis

- Un compilateur C (GCC, Clang ou MinGW sous Windows).
- La bibliothèque mathématique standard (`libm`) pour `lroundf`.
- `make` (facultatif, mais recommandé).
- [Gnuplot](http://www.gnuplot.info/) **uniquement** pour transformer les
  fichiers exportés en image.

## Compilation

### 1. Installer les outils

Exemples selon le système :

```sh
# Debian / Ubuntu
sudo apt install build-essential

# Fedora
sudo dnf install gcc make

# macOS (installe aussi make)
xcode-select --install
```

Sous Windows, installer [MSYS2](https://www.msys2.org/) et MinGW-w64, puis
travailler depuis le terminal MSYS2.

Gnuplot est optionnel :

```sh
sudo apt install gnuplot     # Debian / Ubuntu
brew install gnuplot         # macOS
```

### 2. Compiler

Depuis la racine du projet, avec `make` :

```sh
make
```

Cela produit le binaire `main` (`main.exe` sous Windows).

Si `make` n'est pas disponible, compiler directement :

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c annuaire.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Sous Windows avec MinGW :

```sh
gcc -Wall -Wextra -std=c11 -o main.exe \
    main.c menu.c annuaire.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

> `-lm` doit rester **à la fin** de la commande : c'est l'ordre attendu par
> l'éditeur de liens.

### 3. Lancer le programme

```sh
./main
```

Sous Windows :

```bat
main.exe
```

### Cibles `make` utiles

```sh
make run        # compile puis lance le programme
make clean      # supprime les objets et le binaire
make distclean  # supprime aussi les fichiers générés par les graphes
```

## Utilisation

Le menu principal propose :

```text
 1. Utiliser la liste chaînée
 2. Utiliser le tableau trié
 3. Utiliser l'arbre binaire de recherche
 4. Comparer les approches
 5. Quitter
```

Chaque espace structure propose : ajouter un étudiant aléatoire, afficher les
étudiants, rechercher une moyenne, supprimer une moyenne, revenir au menu.

Les options sont saisies au clavier sous forme de numéros.

L'affichage utilise des encadrés ASCII et, lorsque le terminal le permet,
quelques couleurs ANSI. Il fonctionne dans les terminaux Unix classiques et
dans Windows Terminal (UTF-8 et séquences ANSI activées automatiquement si
possible). Les couleurs sont désactivées pour les sorties redirigées, les
terminaux `dumb`, ou lorsque la variable `NO_COLOR` est définie.

## Graphes

L'option **4. Comparer les approches** mesure les trois structures sur cinq
tailles réparties jusqu'à la taille maximale demandée (jusqu'à 1 000 000
étudiants), puis écrit deux fichiers dans le dossier courant :

- `mesures.dat` — une ligne par taille mesurée, avec les temps moyens par
  opération (insertion, recherche, suppression) et la mémoire ;
- `mesures.gp` — le script gnuplot qui trace les courbes de croissance.

Pour chaque taille, 100 insertions, 100 recherches et 100 suppressions sont
chronométrées sur chaque structure.

Le programme n'appelle pas gnuplot lui-même. Pour produire l'image :

```sh
gnuplot mesures.gp     # crée comparaison.png (1200 x 900)
```

Les quatre courbes comparent l'insertion, la recherche, la suppression et la
mémoire des trois structures en fonction de `n`.

## Organisation du projet

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée : lance le menu console. |
| `menu.c` / `menu.h` | Menu console : choix de la structure et opérations. |
| `annuaire.c` / `annuaire.h` | Opérations communes aux trois structures. |
| `etudiant.c` / `etudiant.h` | Type `etudiant`, moyenne, génération aléatoire. |
| `liste.c` / `liste.h` | Liste chaînée, tri, recherche, top-k. |
| `tableau.c` / `tableau.h` | Tableau trié, insertion, dichotomie, suppression. |
| `arbre.c` / `arbre.h` | ABR, doublons, parcours, suppression, hauteur. |
| `graph.c` / `graph.h` | Mesures comparatives et export gnuplot. |
| `Makefile` | Compilation et cibles utilitaires. |

## Auteurs

Projet réalisé par MOUSSAOUI Juba, MEDJEDOUB Chihab, BELLIL Rayane et
MESSAOUDI Oussama.
