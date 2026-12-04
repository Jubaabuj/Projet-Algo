# Projet-Algo — Student directory manager

> Complete code documentation: data structures, algorithms, interface,
> performance measurements and graph generation.
>
> Version française : [REPORT_FR.md](REPORT_FR.md)

This project is a student directory written in C. It stores the same students in
three different structures — **linked list**, **sorted array** and **binary
search tree (BST)** — and lets you compare their performance.

The educational goal is twofold:

1. implement the classic operations (insert, search, delete, sorted traversal,
   top-k) on three structures;
2. measure and compare the real cost of those operations.

---

## Table of contents

1. [Overview](#1-overview)
2. [Building and running](#2-building-and-running)
3. [Project tree](#3-project-tree)
4. [Data model](#4-data-model)
5. [Architecture and execution flow](#5-architecture-and-execution-flow)
6. [Structure 1: linked list](#6-structure-1-linked-list)
7. [Structure 2: sorted array](#7-structure-2-sorted-array)
8. [Structure 3: binary search tree](#8-structure-3-binary-search-tree)
9. [Comparing the structures](#9-comparing-the-structures)
10. [User interface](#10-user-interface)
11. [Measurements and gnuplot graphs](#11-measurements-and-gnuplot-graphs)
12. [Portability and build details](#12-portability-and-build-details)
13. [Example session](#13-example-session)
14. [Known bugs and limitations](#14-known-bugs-and-limitations)
15. [Possible improvements](#15-possible-improvements)
16. [Tests and checks](#16-tests-and-checks)
17. [Division of work](#17-division-of-work)
18. [Glossary](#18-glossary)
19. [FAQ](#19-faq)

---

## 1. Overview

The program is a console menu in French. From the main menu, the user picks a
structure, then works with an in-memory directory:

- add a student typed at the keyboard;
- generate random students;
- display students by increasing average;
- search for the students with a given average;
- display the *k* best students;
- delete a student by their average;
- display the height and size of the BST;
- compare the three approaches (theoretical table, measurements, graphs).

Important points:

- **The comparison key is the general average**, rounded to two decimals.
- **Data lives only in memory**: nothing is saved between two runs.
- Each structure is used separately; the program does not convert one structure
  into another.
- The measurement module (`graph.c`) builds the three structures from the
  **same dataset** so the comparison is fair.

---

## 2. Building and running

### Prerequisites

- A C compiler (GCC, Clang or MinGW on Windows).
- The standard math library (`libm`) for `lroundf`.
- Gnuplot **only** if you want to turn the exported files into an image.

### Building with make (recommended)

From the project root:

```sh
make
```

The resulting binary is named `main` (`main.exe` on Windows with MinGW). Other
available targets:

```sh
make run        # build then run the program
make clean      # remove objects and the binary
make distclean  # also remove mesures.dat, mesures.gp and the images
```

Variables can be overridden, for example:

```sh
make CFLAGS="-O2 -Wall -Wextra -std=c11"
```

### Manual build

If `make` is not available, from the project root:

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

On Windows with MinGW, the same command works; `-lm` is accepted even when it is
not always required.

### Running

```sh
./main
```

On Windows:

```bat
main.exe
```

### Graphs (optional)

After using option **4. Comparer les approches**, two files are created in the
current directory:

```sh
gnuplot mesures.gp     # produces comparaison.png
```

The program does not launch gnuplot itself: it only writes the files.

---

## 3. Project tree

```text
Projet-Algo_mine/
├── main.c              Minimal entry point (calls lancer_menu)
├── menu.c / menu.h     Main menu, submenus, input, screen
├── etudiant.c / .h     Student type, average, random generation
├── liste.c / liste.h   Unsorted linked list
├── tableau.c / .h      Dynamic array kept sorted + binary search
├── arbre.c / arbre.h   Binary search tree indexed on the average
├── graph.c / graph.h   Comparative measurements + gnuplot export
├── Makefile            Build (make)
├── README.md           Project summary
├── REPORT_FR.md        This document (French)
├── REPORT_EN.md        This document (English)
├── REPARTITION.md      Proposed division of work
└── .gitignore          Ignored files (*.exe, *.o, ...)
```

### Role of each file

| File | Role |
|---|---|
| `main.c` | Entry point: a single call to `lancer_menu()`. |
| `menu.c` | The whole interface: menus, input validation, screen clearing. |
| `etudiant.c` | Data model and random generation. |
| `liste.c` | Singly linked list, append at tail, bubble sort, top-k. |
| `tableau.c` | Dynamic array sorted by average, binary search. |
| `arbre.c` | BST with duplicates to the right, inorder traversal, 3-case deletion. |
| `graph.c` | Benchmarks of the three structures, ASCII summary, gnuplot export (curves). |

The program may generate `mesures.dat`, `mesures.gp` and `comparaison.png` in the
current directory; these files are not part of the source code. The `main` /
`main.exe` executables are also build artifacts.

---

## 4. Data model

### 4.1 The `etudiant` type

Declared in `etudiant.h`:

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

Fields:

| Field | Type | Note |
|---|---|---|
| `nom` | `char[50]` | 49 usable characters + `'\0'`. |
| `prenom` | `char[50]` | Same. |
| `age` | `int` | No upper bound enforced on input. |
| `sexe` | `Sexe` | `'M'` or `'F'`. |
| `notes` | `float[5]` | Five grades between 0 and 20. |

### 4.2 The average

```c
float moyenne_etudiant(etudiant *e);
```

The function:

1. adds up the five grades;
2. divides by 5;
3. rounds to two decimals with `lroundf(m * 100) / 100.0`.

This rounded value is the **key** everywhere: search, deletion, sorting,
comparison, BST indexing.

Important consequence: comparisons use `==` on `float`. This works here because
the key is always recomputed by the same function, from the same grades. You
must not compare a raw `float` sum directly.

### 4.3 Random generation

```c
void generernom(char mot[]);
etudiant *generer_etudiant(void);
```

`generernom()` produces a random name of length 10 to 49, using only uppercase
letters (`'A'` to `'Z'`). Generated names therefore look like
`ZHTBBRNRAGYWYTYECFD...`: this is intentional, they are test data.

`generer_etudiant()`:

- allocates an `etudiant` with `malloc`;
- generates a first and last name;
- draws an age between 18 and 37;
- draws a sex;
- draws five grades of the form `(rand() % 81) / 4.0`, hence in
  `{0, 0.25, 0.5, ..., 20}`.

The average of a random student is therefore always a multiple of `0.05`
(401 possible values from 0 to 20). With many students, average duplicates are
frequent: this matters for testing search, deletion and top-k.

### 4.4 Memory ownership

| Structure | Who owns the students? | Release |
|---|---|---|
| List | Each node owns an `etudiant*` allocated separately. | `detruire_liste()` frees the students and the nodes. |
| Array | The array owns `etudiant` **values** (copies). | `LibTab()` frees only the array. |
| BST | Each node owns an `etudiant` **value**. | `detruit_arbre()` frees the nodes. |

This difference explains why `graph.c` allocates individual copies before
inserting into the list: `detruire_liste()` calls `free()` on each `e`, so those
pointers must come from `malloc`, not from an array.

---

## 5. Architecture and execution flow

```text
main.c
  └── menu.c : lancer_menu()
        ├── menu()                         main menu
        ├── menu_liste()      ──────────►  liste.c
        ├── menu_tableau()    ──────────►  tableau.c
        ├── menu_arbre()      ──────────►  arbre.c
        └── comparer_approches()
              └── graph.c : afficher_graphes()
                    ├── liste.c
                    ├── tableau.c
                    ├── arbre.c
                    └── writes mesures.dat + mesures.gp
```

Responsibilities:

- `main.c` contains no logic: it calls `lancer_menu()`.
- `menu.c` handles interaction and only knows the modules' public APIs.
- Each structure module is self-contained and depends only on `etudiant.h`.
- `graph.c` is a measurement module: it uses the three structures without
  changing their code.

---

## 6. Structure 1: linked list

### 6.1 Representation

```c
typedef struct liste {
    etudiant *e;
    struct liste *suivant;
} liste;
```

This is a **singly linked** list, unsorted. Insertion happens at the tail.

```text
[etudiant*] -> [etudiant*] -> [etudiant*] -> NULL
```

### 6.2 API

| Function | Role | Complexity |
|---|---|---|
| `creeNoeud(e)` | Allocates a node pointing to `e`. | O(1) |
| `ajouter_liste(l, e)` | Appends `e` at the tail. | O(n) (O(1) if empty) |
| `etudiant_existe_l(l, moy)` | Tests whether a student has this average. | O(n) |
| `nombre_moyenne(l, moy)` | Counts the students with this average. | O(n) |
| `supprimer_etudiant(l, moy)` | Deletes the **first** occurrence. | O(n) |
| `trier_liste(l)` | Ascending bubble sort on averages. | O(n²), O(n) at best |
| `afficher_liste_trie(l)` | Sorts then displays. | O(n²) |
| `trier_liste_decroissant(l)` | Descending bubble sort. | O(n²) |
| `afficher_k_meilleur_etudiant(l, k)` | Sorts descending then displays k elements. | O(n² + k) |
| `detruire_liste(&l)` | Frees students + nodes, sets `l` to `NULL`. | O(n) |
| `generer_liste_etudiant(l, n)` | Appends n random students. | O(n²) |

### 6.3 Algorithms

**Insertion**: `ajouter_liste()` walks the list to the last node, then links the
new node. That is why insertion is O(n) rather than O(1): the implementation
keeps no tail pointer.

**Search**: linear traversal. `etudiant_existe_l()` stops at the first student
whose average equals the target value. `nombre_moyenne()` traverses the whole
list to count.

**Deletion**: if the head matches, it is freed and the function returns the
second node. Otherwise, it finds the node before the one to delete, detaches it,
then frees the student and the node.

**Sorting**: bubble sort on the **student pointers** (the nodes do not move,
only the `e` fields are swapped). It is adaptive: if no swap happens during a
pass, the list is considered sorted.

**Top-k**: sorts the list in descending order, then displays the first k
elements. Warning: this operation **changes the order of the list**.

### 6.4 Notes

- The list keeps no order: every traversal is linear.
- `supprimer_etudiant()` deletes only one occurrence of the average.
- `detruire_liste()` frees the `etudiant*`: never give it pointers to an array
  or to values not allocated by `malloc`.
- `generer_liste_etudiant()` does not check whether `generer_etudiant()` returns
  `NULL` (out-of-memory case).
- `liste.h` uses `etudiant` and `bool` without including the matching headers.
  The `.c` files must include `<stdbool.h>` and `etudiant.h` **before**
  `liste.h`.

---

## 7. Structure 2: sorted array

### 7.1 Representation

```c
typedef struct TabEtu {
    etudiant *E;   /* dynamic array */
    int taille;    /* number of stored students */
    int capacite;  /* number of allocated slots */
} TabEtu;
```

The array is **kept sorted by increasing average** after every insertion.

### 7.2 API

| Function | Role | Complexity |
|---|---|---|
| `vider()` | Drains the input buffer up to `'\n'`. | O(line length) |
| `InitTab(T, cap)` | Allocates the array. | O(1) |
| `InserTab(T, e)` | Inserts `e` at its place, with shifting. | O(n), O(1) at the end |
| `AjoutTab(T)` | Keyboard input then `InserTab`. | O(n) |
| `Dichotomie(T, moy, &deb, &fin)` | Binary search + duplicate block. | O(log n + d) |
| `RechTab(T)` | Reads an average and displays the results. | O(log n + d) |
| `SuppTab(T)` | Reads an average, picks a student, deletes. | O(n) |
| `AfchTabUp(T)` | Displays in increasing order. | O(n) |
| `TopkTab(T)` | Displays the k best. | O(k) |
| `AleaTaB(T)` | Generates n random students. | O(n²) |
| `LibTab(T)` | Frees the array. | O(1) |

### 7.3 Insertion

`InserTab()`:

1. if `taille == capacite`, doubles the capacity with `realloc`;
2. starts from the end and shifts right every student whose average is greater
   than that of the new student;
3. inserts the new student into the gap.

The worst case is O(n) (insertion at the beginning), the best O(1) (insertion at
the end, when the average is the largest).

Note: the new student's average is recomputed at every comparison
(`moyenne_etudiant(&e)`), which adds a non-negligible constant. The measurement
module highlights this.

### 7.4 Binary search

```c
int Dichotomie(TabEtu *T, float moy, int *DebutMoy, int *FinMoy);
```

The function performs a classic binary search on the sorted array:

- compares `moy` with the average of the middle element;
- if smaller, continues left; if larger, right;
- if equal, it expands the result left and right to find **all** occurrences of
  the same average.

Return values and outputs:

- returns a valid index (an element of the block) if found;
- returns `-1` if absent;
- on success, `*DebutMoy` receives the first index of the block and `*FinMoy`
  the last.

Example: averages `[8, 10, 10, 10, 15]`, searching for `10` → returns `2`,
`*DebutMoy = 1`, `*FinMoy = 3`.

Complexity: O(log n + d), where `d` is the number of duplicates.

A historical bug existed in the left expansion:

```c
while (i - 1 < T->taille && ...)   /* wrong: true for i == 0 */
```

When the block started at index 0, the condition was true and the code read
`Tab[-1]` (buffer overflow). The correct condition is:

```c
while (i - 1 >= 0 && ...)
```

This corrected version is the one present in the repository.

### 7.5 Deletion

`SuppTab()`:

1. asks for the average;
2. calls `Dichotomie()` to find the block `[debut, fin]`;
3. displays every student in the block with a number;
4. asks which one to delete;
5. shifts the following elements one slot left and decrements `taille`.

Deleting an element at the beginning is O(n) because of the shift.

### 7.6 Top-k

Since the array is sorted ascending, the k best are the last k. `TopkTab()` walks
the array from the end toward the beginning and stops after k elements. If
`k > taille`, it is clamped to `taille`.

### 7.7 `vider()`

`vider()` reads characters up to the next `'\n'`. If it encounters `EOF`, it
terminates the program with `exit(EXIT_FAILURE)`. This is convenient
interactively, but it means a program fed through a pipe must always provide the
expected newlines.

---

## 8. Structure 3: binary search tree

### 8.1 Representation

```c
typedef struct NoeudABR {
    etudiant e;
    float cle;                    /* student's average */
    struct NoeudABR *gauche;
    struct NoeudABR *droit;
} NoeudABR;
```

Each node stores a **copy** of the student and its key (the rounded average).

### 8.2 Invariant and duplicates

Invariant:

```text
all keys in the left subtree  <  node key
all keys in the right subtree >= node key
```

In other words: `left < key <= right`. Identical averages therefore go into the
**right subtree**. This simplifies insertion and deletion, but can unbalance the
tree if many duplicates arrive in the same order.

> Warning: the header comment in `arbre.h` mentions a key equal to the **sum of
> grades**. That is no longer what the code does: `cle` is
> `moyenne_etudiant(&e)`. The rest of this documentation describes the actual
> behavior.

### 8.3 API

| Function | Role | Complexity |
|---|---|---|
| `inserer_abr(a, e)` | Inserts a copy of `e`. | O(h) |
| `rechercher_abr(a, moy)` | Tests whether an average is present. | O(h) |
| `compter_abr(a, moy)` | Counts the nodes with this average. | O(h + d) |
| `topk_abr(a, k)` | Displays the k best. | O(h + k) |
| `supprimer_abr(a, moy, &ok)` | Deletes one node with this average. | O(h) |
| `afficher_croissant_abr(a)` | Inorder traversal (ascending). | O(n) |
| `parcours_croissant_abr(a, tab)` | Fills `tab` in ascending order. | O(n) |
| `hauteur_abr(a)` | Height in levels (0 if empty). | O(n) |
| `taille_abr(a)` | Number of nodes. | O(n) |
| `detruit_arbre(a)` | Frees all nodes. | O(n) |
| `construire_abr_equilibre(tab, n)` | Builds a balanced BST from a sorted array. | O(n log n) |

`h` is the height of the tree: O(log n) if balanced, O(n) in the worst case
(degenerate tree, for example insertion in ascending order).

### 8.4 Insertion

`inserer_abr()` is **iterative** (no recursion):

1. creates a new node;
2. descends the tree comparing keys;
3. attaches the new node on the left if its key is strictly smaller, on the
   right otherwise.

Iterative insertion avoids stack overflows on a very unbalanced tree.

### 8.5 Search and counting

- `rechercher_abr()` descends like a classic BST and returns `1` as soon as it
  finds the key, `0` otherwise.
- `compter_abr()` does not stop at the first match: when it finds the key, it
  increments the counter and continues **to the right**, since duplicates are in
  the right subtree.

### 8.6 Deletion

`supprimer_abr()` delegates to the recursive `supprimer_cle()`, which handles the
three classic cases:

1. **Leaf**: free it and return `NULL`.
2. **Single child**: return the child (the node is freed).
3. **Two children**: find the successor (minimum of the right subtree), copy its
   data into the current node, then delete the successor in the right subtree.

The `int *supprime` parameter is set to `1` if a node was deleted, `0` otherwise.
The function deletes only **one** node for a given average; remaining duplicates
are untouched.

### 8.7 Traversals and top-k

- `afficher_croissant_abr()` performs an inorder traversal: left, node, right. It
  therefore displays increasing averages.
- `parcours_croissant_abr()` performs the same traversal but stores the students
  in an array supplied by the caller. The array must be large enough.
- `topk_abr()` performs a **reverse** traversal (right, node, left) and stops
  after k elements: it therefore starts with the largest averages.

### 8.8 Balanced construction

`construire_abr_equilibre(tab, n)`:

1. takes the middle of the sorted array;
2. inserts it;
3. repeats recursively on the left and right halves.

The result is as balanced a BST as possible. This function is not used by the
current menu, but it is available for experiments or tests.

### 8.9 Notes

- `nouveau_noeud()` prints a message if `malloc` fails but does not return
  `NULL`: the code then dereferences a null pointer. This is an unhandled
  out-of-memory case.
- The traversals, height, size and deletion are recursive: a very degenerate
  tree can theoretically cause a stack overflow.
- The BST does not rebalance automatically: insertion order strongly influences
  its height.

---

## 9. Comparing the structures

### 9.1 Theoretical complexities

| Operation | List | Sorted array | BST |
|---|---|---|---|
| Insertion | O(n) | O(n) | O(h) |
| Search by average | O(n) | O(log n + d) | O(h) |
| Deletion | O(n) | O(n) | O(h) |
| Sorted traversal | O(n²) (bubble sort) | O(n) | O(n) |
| Top-k | O(n² + k) | O(k) | O(h + k) |
| Memory per student | node + student | student | node |

Notes:

- `d` = number of duplicates of the searched average.
- `h` = BST height: O(log n) if balanced, O(n) in the worst case.
- The sorted array has fast search, but insertion and deletion are expensive
  because of shifting.
- The list has simple but linear operations; its sort is quadratic.
- The BST is the fastest on average, but its worst case is linear.

### 9.2 Memory (estimate)

The `graph.c` module computes a theoretical estimate:

| Structure | Formula |
|---|---|
| List | `n * (sizeof(liste) + sizeof(etudiant))` |
| Array | `n * sizeof(etudiant)` |
| BST | `n * sizeof(NoeudABR)` |

These are estimates: they ignore the allocator's internal overhead and reserved
but unused capacity.

### 9.3 Sample measurements

Example on the development machine, with `n = 1000` (average times per
operation):

| Structure | Insertion (µs/op) | Search (µs/op) | Deletion (µs/op) | Memory (KB) |
|---|---:|---:|---:|---:|
| List | 4.240 | 3.140 | 3.320 | 140.625 |
| Array | 19.940 | 0.560 | 5.260 | 125.000 |
| Tree | 0.180 | 0.120 | 0.200 | 148.438 |

These figures are **indicative**: they depend on the CPU, the compiler, the
optimization options and the system state. They mainly illustrate orders of
magnitude:

- the BST is very fast on random data;
- the sorted array excels at search but pays for insertion;
- the list is the slowest at search and deletion at large scale.

---

## 10. User interface

### 10.1 `main.c`

```c
#include "menu.h"

int main(void) {
    lancer_menu();
    return 0;
}
```

The entry point only calls the menu loop.

### 10.2 Main menu

`menu()` clears the screen, displays the five options and returns the chosen
value:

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

### 10.3 List submenu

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

Option 4 uses `nombre_moyenne()`: it only reports **how many** students have
that average, without displaying them.

### 10.4 Array submenu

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

Each option calls the matching function in `tableau.c` directly.

### 10.5 Tree submenu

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

### 10.6 Input and validation

- `lire_entier()`: reads an integer, drains the buffer, asks again on failure.
- `lire_moyenne()`: checks that the value is in `[0, 20]`.
- `saisir_etudiant()`: reads first name, last name, age, sex and five grades,
  validating each field.
- `attendre_entree()`: waits for the user to press Enter so results can be read.
- `clear_screen()`: sends the ANSI sequence `\033[2J\033[H` (clears the screen
  and moves the cursor to the top-left).

After each submenu action (except going back), the program waits for Enter then
clears the screen. With piped input, you must therefore provide a blank line
after each action.

### 10.7 Main loop

`lancer_menu()`:

1. seeds the random generator with `srand(time(NULL))`;
2. calls `menu()`;
3. dispatches to the submenu or the comparison;
4. repeats until option 5.

When leaving a submenu, the local structure is freed (`detruire_liste`,
`LibTab`, `detruit_arbre`).

---

## 11. Measurements and gnuplot graphs

### 11.1 Role of `graph.c`

`afficher_graphes(int n)`:

1. generates **a single set of n students** with `generer_etudiant()`;
2. shuffles the query order (Fisher-Yates);
3. chooses the sizes to measure: every integer from 0 to n if `n <= 200`,
   otherwise 50 sizes evenly spread from 0 to n;
4. for each size, measures the average time of an insertion, a search and a
   deletion in the three structures;
5. displays a comparative summary at the last measured point;
6. writes `mesures.dat` and `mesures.gp` in the current directory.

The maximum accepted size is `MAX_ETUDIANTS` (1,000,000). Above 200, measurements
are sampled to keep the runtime reasonable.

The program **does not call gnuplot**. The user runs it themselves:

```sh
gnuplot mesures.gp
```

which produces `comparaison.png`.

### 11.2 Why a single dataset?

If each structure received separately generated students, the measured times
would be about different data. Here, the three structures receive exactly the
same averages, so the comparison is fair.

### 11.3 Why shuffle the query order?

Without shuffling, searches and deletions would happen in insertion order. For
the list, deletion would almost always hit the head, which would give
artificially low times. The Fisher-Yates shuffle avoids this bias.

### 11.4 What is measured

For each size `s` and each structure, the **average time per operation** (in
microseconds) is measured:

- **Insertion**: a structure of `s` elements is prepared (outside the
  measurement), then extra insertions are timed;
- **Search**: several searches for averages in the set, in shuffled order;
- **Deletion**: several deletions, in shuffled order;
- **Memory**: theoretical estimate for `s` elements.

Fairness details:

- preparing the structures is not timed; only the measured operations are;
- the list is prepared with head insertions (O(s)) so that its O(s) tail append
  is not paid during preparation;
- the array is prepared from a sorted copy of the set;
- the BST is built from the same `s` students, in the set's random order.

The number of repetitions adapts to the size (from 1000 for small sizes down to
3 for very large ones). Time is measured with `clock()` (CPU time) and converted
to microseconds.

### 11.5 `mesures.dat` file

Format: two commented header lines, then one line per measured size. Times are
averages per operation, in microseconds.

```text
# Croissance des operations pour n = 0 a 1000
# n liste_ins tableau_ins arbre_ins liste_rech tableau_rech arbre_rech liste_sup tableau_sup arbre_sup liste_mem tableau_mem arbre_mem
# temps moyens par operation en microsecondes (us), memoire en Ko
0 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000000 0.000 0.000 0.000
20 3.542000 0.764000 3.406000 0.767000 0.394000 0.081000 0.800000 0.450000 0.150000 2.812 2.500 2.969
...
1000 4.240000 19.940000 0.180000 3.140000 0.560000 0.120000 3.320000 5.260000 0.200000 140.625 125.000 148.438
```

Columns:

| Column | Content |
|---|---|
| 1 | `n`, number of students |
| 2 | List insertion (µs/op) |
| 3 | Array insertion (µs/op) |
| 4 | Tree insertion (µs/op) |
| 5 | List search (µs/op) |
| 6 | Array search (µs/op) |
| 7 | Tree search (µs/op) |
| 8 | List deletion (µs/op) |
| 9 | Array deletion (µs/op) |
| 10 | Tree deletion (µs/op) |
| 11 | List memory (KB) |
| 12 | Array memory (KB) |
| 13 | Tree memory (KB) |

### 11.6 `mesures.gp` script

The generated script is self-contained and draws four curves:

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

It produces a 1200×900 image with four curve subplots. The paths are relative:
run gnuplot from the directory containing the files.

If the `pngcairo` terminal is not available in your installation, you can
replace the first line with:

```gnuplot
set terminal png size 1200,900
```

or generate an SVG:

```gnuplot
set terminal svg size 1200,900
set output 'comparaison.svg'
```

### 11.7 Limits of the measurements

- Above 200 students, only 50 sizes are measured: the curve is sampled, not
  plotted for every integer.
- Times are averages per operation, not total times for n operations.
- `clock()` measures CPU time, not wall-clock time.
- Results vary with the machine and build options.
- Measurements include cache and memory-allocation effects.
- Memory is a theoretical formula, not a real measurement.
- Very small times (a few tenths of a microsecond) remain sensitive to noise and
  to `clock()` resolution.
- Very large sizes can take several minutes, especially for the list and the
  array whose operations are linear.

For a more rigorous comparison, you would take the median of several runs, fix
the random seed and compile with `-O2`.

---

## 12. Portability and build details

The C code no longer uses any Linux/POSIX-specific calls:

- no `mkdir`;
- no `system()`;
- no `<sys/stat.h>` or `<sys/types.h>` headers.

The files `mesures.dat` and `mesures.gp` are written to the **current
directory**, with relative names. This is portable, but it means the directory
must be writable.

Points to watch:

- `clear_screen()` uses ANSI sequences. They work on most modern terminals
  (Linux, macOS, Windows Terminal), but not necessarily in an old Windows
  console or in redirected output.
- `lroundf()` comes from `<math.h>`; on Linux/GCC you must link with `-lm`.
- The code uses C99/C11 features: `bool`, declarations in the middle of a block,
  compound literals such as `(TabEtu){NULL, 0, 0}`. Compile with `-std=c11` (or
  `-std=gnu11`).
- A GNU Make `Makefile` is provided (`make`, `make run`, `make clean`,
  `make distclean`). The full `gcc` line still works without `make`.

---

## 13. Example session

Example sequence:

```text
Votre choix : 1
--- Liste chainee ---
Votre choix : 2
Nombre d'etudiants a generer : 5
5 etudiant(s) genere(s).
Appuyez sur Entree pour continuer...
Votre choix : 3
(displays the 5 students sorted by increasing average)
Appuyez sur Entree pour continuer...
Votre choix : 7
(back to the main menu)
Votre choix : 4
(displays the complexity table)
Appuyez sur Entree pour continuer...
Taille maximale du jeu de donnees (1 a 1000000) : 1000
(measurements on 50 points from 0 to 1000 + ASCII summary)
Fichiers ecrits dans le dossier courant :
  donnees : mesures.dat
  script  : mesures.gp
Pour generer l'image : gnuplot mesures.gp (produit comparaison.png)
Appuyez sur Entree pour continuer...
Votre choix : 5
Au revoir !
```

Then, in the terminal:

```sh
gnuplot mesures.gp
```

Creates (or overwrites) `comparaison.png`.

---

## 14. Known bugs and limitations

### 14.1 Stale comment in `arbre.h`

The header describes a key equal to the sum of grades, while the code stores the
rounded average. The actual behavior is the one described in §8.

### 14.2 `liste.h` does not include its dependencies

`liste.h` uses `etudiant` and `bool` without including `etudiant.h` or
`<stdbool.h>`. The current files include those headers first, but a new file
might not compile. Recommended fix:

```c
#include <stdbool.h>
#include "etudiant.h"
```

### 14.3 `nouveau_noeud()` and `malloc` failure

On failure, the function prints a message but continues and dereferences `n->e`.
It should return `NULL` and propagate the error.

### 14.4 `generer_liste_etudiant()` does not check `generer_etudiant()`

If `generer_etudiant()` returns `NULL`, a node containing `NULL` is appended and
will crash later. A rare case (out of memory), but real.

### 14.5 Comparing `float` with `==`

All keys are averages rounded to two decimals, recomputed by the same function.
This works in practice, but remains fragile. An integer key in hundredths
(`lroundf(average * 100)`) would be more robust and would avoid any
representation ambiguity.

### 14.6 `vider()` exits the program on EOF

With redirected input, if the stream ends at the wrong time, `vider()` calls
`exit(EXIT_FAILURE)`. Test scripts must provide all the expected newlines.

### 14.7 Only one occurrence deleted

All three structures delete at most one student per call. If several students
share the same average, the others remain. This is a design choice, not a bug,
but it must be known.

### 14.8 The list's top-k changes the order

`afficher_k_meilleur_etudiant()` sorts the list in place. After the call, the
list is no longer in its original order.

### 14.9 BST recursion

The traversals, height, size and deletion are recursive. A very unbalanced tree
can lead to a deep stack. Insertion, however, is iterative.

### 14.10 Indicative measurements

See §11.7. The figures are educational, not scientific benchmarks.

### 14.11 Inconsistent interface

In the list submenu, the search only displays the number of results; in the
array and tree submenus, it displays or confirms presence. This is an interface
difference, not an algorithmic problem.

### 14.12 ANSI screen clearing

Escape sequences appear in redirected output and may not work on some terminals.
Terminal detection or a `--no-clear` option would be more portable.

### 14.13 No persistence

Everything is lost when the program closes. There is neither a save file nor
loading.

### 14.14 Duplicated deletion in `graph.c`

`graph.c` contains a small non-interactive `supprimer_tableau()` function,
because `SuppTab()` reads from the keyboard and displays. A public
`SuppTabMoyenne(TabEtu*, float)` function in `tableau.c` would avoid this
duplication.

### 14.15 Dependency on `pngcairo`

The gnuplot script assumes a `pngcairo` terminal. It is very common, but not
universal. See §11.6 for alternatives.

---

## 15. Possible improvements

1. **Add the missing includes** in `liste.h`.
2. **Integer key in hundredths** instead of `float` for all comparisons.
3. **Non-interactive deletion function** in `tableau.c`.
4. **Persistence**: save/load to a text or CSV file.
5. **Balanced BST** (AVL or red-black tree) to guarantee O(log n).
6. **Search by name** in addition to the average.
7. **Repeated benchmarks** with median and standard deviation, plus CSV export.
8. **Unit tests** (assertions or a lightweight framework) for each module.
9. **`install` / `test` targets** in the Makefile.
10. **`--no-clear` option** or terminal detection.
11. **Better allocation error handling** in all modules.
12. **More consistent interface** across the three submenus.
13. **Doxygen documentation** in the headers.
14. **Build with `-O2`** for more realistic measurements.

---

## 16. Tests and checks

### 16.1 Strict build

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

No warning should appear.

### 16.2 AddressSanitizer / UBSan

```sh
gcc -g -fsanitize=address,undefined -std=c11 -o main_asan \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Suggested walkthrough:

- add, display, search, delete in all three structures;
- generate students in the BST and display height/size;
- run the comparison with `n = 500` or `n = 1000`.

### 16.3 Edge cases

A few scenarios to check by hand:

- run the comparison with `n = 1`;
- search for an absent average in each structure;
- delete an absent average;
- request a top-k with `k` greater than the number of students;
- return to the menu, quit, and run the program again.

### 16.4 Graph module test

```sh
printf '4\n\n500\n\n5\n' | ./main
ls -l mesures.dat mesures.gp
gnuplot mesures.gp
file comparaison.png
```

Expected:

- `mesures.dat` contains one line per measured size (50 points above 200
  students);
- `mesures.gp` contains a 2×2 `multiplot` with `with lines` plots;
- `comparaison.png` is a 1200×900 PNG image.

### 16.5 Quick non-regression test

```sh
printf '1\n2\n3\n\n3\n\n7\n2\n2\n3\n\n3\n\n7\n3\n2\n3\n\n3\n\n9\n5\n' | ./main
```

Each submenu must open, generate three students, display them and return to the
main menu. The blank lines correspond to the `attendre_entree()` pauses.

---

## 17. Division of work

From `REPARTITION.md` (initial proposal):

| Student | Main role |
|---|---|
| **A — MOUSSAOUI Juba** | Foundation, `etudiant.c`, unsorted list, quick sort, top-k, S1 report. |
| **B — MEDJEDOUB Chihab** | Sorted array, insertion, binary search, counting, deletion, top-k, `main.c` / menu, S2 report. |
| **C — BELLIL Rayane** | BST, duplicates, 3-case deletion, traversals, freeing, S3 report. |
| **D — MESSAOUDI Oussama** | Timing, datasets, export, gnuplot curves, protocol and synthesis. |

The analysis and conclusion work is planned jointly. Everyone must be able to
explain all of the code during the defense.

---

## 18. Glossary

| Term | Definition |
|---|---|
| **BST** | Binary search tree: an ordered tree where left < node ≤ right. |
| **Key** | Value used to order and search: here the rounded average. |
| **Binary search** | Search in a sorted array by halving the interval. |
| **Top-k** | The k best elements according to a criterion (here the average). |
| **O(...) complexity** | Order of magnitude of an algorithm's cost as size grows. |
| **h** | Height of a tree (number of levels). |
| **Inorder traversal** | Left, node, right: yields increasing keys in a BST. |
| **Duplicate** | Two students with exactly the same average. |
| **Node** | Element of a list or tree holding data and links. |
| **`malloc` / `free`** | Dynamic memory allocation and release in C. |
| **Memory leak** | Memory that is allocated but never freed. |
| **Benchmark** | Comparative performance measurement. |
| **Gnuplot** | Software for plotting curves and graphs. |
| **PNG** | Image format produced by the gnuplot script. |

---

## 19. FAQ

### Why is the average rounded to two decimals?

So that two students with the same grades have exactly the same key, and so the
user can enter a "clean" average such as `12.35`. The rounding is applied by
`moyenne_etudiant()`.

### Why do duplicates go to the right in the BST?

That is the chosen invariant: `left < key <= right`. It makes insertion and
counting simple. The downside is that a large number of duplicates can unbalance
the tree.

### Why is insertion into the list O(n) when a linked list can be O(1)?

Because the implementation appends at the **tail** and keeps no pointer to the
last node: it must traverse the whole list. Appending at the head would be O(1),
but would change the display order.

### Why is the array slower than the BST at insertion?

The array shifts elements on every insertion (O(n)) and recomputes the average
several times. The BST simply descends from the root to a leaf (O(h)), and `h`
is often much smaller than `n`.

### Why doesn't the program call gnuplot?

To stay portable: `system()` and execution paths depend on the system. The
program writes the files, and the user runs gnuplot themselves.

### Why are the generated names unreadable?

`generernom()` generates random uppercase letters to create test data quickly.
They are not real names.

### Can I use my own students?

Yes, with option 1 of the submenus (manual input). You can also modify
`generer_etudiant()` or write a file loader.

---

*End of documentation.*
