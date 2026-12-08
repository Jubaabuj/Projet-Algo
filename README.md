# Projet-Algo — Gestionnaire d'annuaire d'étudiants

Annuaire d'étudiants en C, avec une **interface texte plein écran (TUI)** en
français, navigable au clavier (flèches, Entrée, Échap). Le même jeu de données
peut être manipulé avec trois structures différentes afin de comparer leurs
performances :

- **liste simplement chaînée** (non triée) ;
- **tableau dynamique trié** par moyenne, avec recherche dichotomique ;
- **arbre binaire de recherche (ABR)** indexé sur la moyenne.

## Fonctionnalités

Depuis un menu unique, chaque structure permet de :

- ajouter un étudiant saisi au clavier ;
- générer des étudiants aléatoires ;
- afficher les étudiants par moyenne croissante ;
- rechercher les étudiants d'une moyenne donnée ;
- afficher les *k* meilleurs étudiants ;
- supprimer un étudiant par sa moyenne ;
- afficher la hauteur et la taille de l'ABR (pour l'arbre) ;
- comparer les trois approches : complexités théoriques, mesures réelles et
  graphes.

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
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Sous Windows avec MinGW :

```sh
gcc -Wall -Wextra -std=c11 -o main.exe \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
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

### Interface TUI (par défaut)

```sh
./main
```

L'écran se découpe en fenêtres : un menu de navigation à gauche, un panneau de
données à droite et une barre d'état en bas.

| Touche | Action |
|---|---|
| `↑` / `↓` | Naviguer dans le menu ou faire défiler les étudiants |
| `Tab` | Basculer entre le menu et le panneau de données |
| `Entrée` | Exécuter l'option sélectionnée / valider un champ |
| `1` – `6` | Raccourci direct vers une option du menu principal |
| `PageUp` / `PageDown` | Faire défiler la liste d'étudiants |
| `Échap` / `q` | Annuler un dialogue ou revenir au menu précédent |

L'option **5. Choisir un thème** propose un aperçu en direct parmi plusieurs
palettes (`Défaut`, `Catppuccin Mocha`, `Catppuccin Latte`, `Tokyo Night`,
`Argonaut`, `Dracula`, `Rosé Pine`, `Gruvbox Dark`, `Solarized Dark`), avec
sauvegarde automatique dans `~/.config/projet-algo/theme` (ou surcharge via
`PROJET_ALGO_THEME`).

Depuis un espace « liste », « tableau » ou « arbre », chaque menu permet
d'ajouter un étudiant (formulaire complet), d'en générer aléatoirement,
d'afficher la moyenne croissante, de rechercher ou compter une moyenne,
d'afficher les *k* meilleurs, de supprimer un étudiant (avec confirmation) et,
pour l'ABR, d'afficher sa hauteur et sa taille.

L'option **Comparer les trois approches** affiche les complexités théoriques,
lance les mesures, puis présente les résultats du dernier point mesuré dans
une fenêtre dédiée (les fichiers `mesures.dat` et `mesures.gp` sont toujours
écrits pour gnuplot).

L'interface n'utilise que des séquences ANSI : aucune bibliothèque
supplémentaire n'est nécessaire (pas même ncurses).

### Mode console classique

Le menu numéroté historique reste disponible pour les scripts et les tests :

```sh
./main --classic      # ou ./main -c
```

Le menu principal propose alors :

```text
 1. Utiliser la liste chainee
 2. Utiliser le tableau trie
 3. Utiliser l'arbre binaire de recherche (ABR)
 4. Comparer les approches
 5. Quitter le programme
```

## Graphes

L'option **4. Comparer les approches** mesure les trois structures sur un même
jeu de données, de 0 jusqu'à la taille maximale demandée (jusqu'à 1 000 000
étudiants), puis écrit deux fichiers dans le dossier courant :

- `mesures.dat` — une ligne par taille mesurée, avec les temps moyens par
  opération (insertion, recherche, suppression) et la mémoire ;
- `mesures.gp` — le script gnuplot qui trace les courbes de croissance.

Jusqu'à 200 étudiants, chaque taille est mesurée. Au-delà, 50 tailles sont
réparties régulièrement entre 0 et la taille demandée pour garder un temps
d'exécution raisonnable.

Le programme n'appelle pas gnuplot lui-même. Pour produire l'image :

```sh
gnuplot mesures.gp     # crée comparaison.png (1200 x 900)
```

Les quatre courbes comparent l'insertion, la recherche, la suppression et la
mémoire des trois structures en fonction de `n`.

## Organisation du projet

| Fichier | Rôle |
|---|---|
| `main.c` | Point d'entrée : TUI par défaut, `--classic` pour l'ancien menu. |
| `tui.c` / `tui.h` | Écrans du TUI, fenêtres modales, vues d'étudiants. |
| `ui.c` / `ui.h` | Moteur d'affichage ANSI, clavier et champs de saisie. |
| `menu.c` / `menu.h` | Menus, sous-menus, saisies et validation (mode classique). |
| `etudiant.c` / `etudiant.h` | Type `etudiant`, moyenne, génération aléatoire. |
| `liste.c` / `liste.h` | Liste chaînée, tri, recherche, top-k. |
| `tableau.c` / `tableau.h` | Tableau trié, insertion, dichotomie, suppression. |
| `arbre.c` / `arbre.h` | ABR, doublons, parcours, suppression, hauteur. |
| `graph.c` / `graph.h` | Mesures comparatives et export gnuplot. |
| `Makefile` | Compilation et cibles utilitaires. |

## Auteurs

Projet réalisé par MOUSSAOUI Juba, MEDJEDOUB Chihab, BELLIL Rayane et
MESSAOUDI Oussama.
