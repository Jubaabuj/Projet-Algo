# codebase.md — Complete technical walkthrough of Projet-Algo

> **Scope.** This document explains the current repository: every source file, every header, every public API, every internal helper, every data structure, the build system, the classic console menu, and the measurement pipeline.

---

## Table of contents

1. [Project overview](#1-project-overview)
2. [Repository inventory](#2-repository-inventory)
3. [Build and run](#3-build-and-run)
4. [Data model and key invariants](#5-data-model-and-key-invariants)
5. [Memory ownership and conventions](#6-memory-ownership-and-conventions)
6. [Module reference](#7-module-reference)
   - [6.1 `main.c`](#61-mainc)
   - [6.2 `etudiant.h` / `etudiant.c`](#62-etudianth--etudiantc)
   - [6.3 `liste.h` / `liste.c`](#63-listeh--listec)
   - [6.4 `tableau.h` / `tableau.c`](#64-tableauh--tableauc)
   - [6.5 `arbre.h` / `arbre.c`](#65-arbreh--arbrec)
   - [6.6 `annuaire.h` / `annuaire.c`](#66-annuaireh--annuairec)
   - [6.7 `graph.h` / `graph.c`](#67-graphh--graphc)
   - [6.8 `menu.h` / `menu.c`](#68-menuh--menuc)
   - [6.9 `Makefile`](#69-makefile)
7. [Algorithm and complexity reference](#7-algorithm-and-complexity-reference)
8. [Known bugs and limitations](#8-known-bugs-and-limitations)

---

## 1. Project overview

Projet-Algo is a student-directory manager written in C. It allows managing student records using three distinct data structures:
1. **Singly linked list** (`liste.c` / `liste.h`) — unsorted, tail insertion.
2. **Dynamic sorted array** (`tableau.c` / `tableau.h`) — maintained in ascending order by general average, binary search.
3. **Binary search tree (ABR)** (`arbre.c` / `arbre.h`) — indexed on general average, duplicates go right.

A student is represented by the `etudiant` structure (name, first name, age, sex, 5 grades). The sorting and searching key is the **general average rounded to two decimals**:
```c
lroundf(sum_of_5_grades / 5.0f * 100.0f) / 100.0f
```

The application provides a classic console menu (`menu.c`) where the user selects a structure, performs operations (add random student, display, search by moyenne, delete by moyenne), or compares performance across all three structures via `graph.c`.

---

## 2. Repository inventory

| File | Lines | Role |
|---|---:|---|
| `main.c` | 6 | Entry point; calls `lancer_menu()` |
| `etudiant.h` | 24 | Student model (`etudiant`, `Sexe`) |
| `etudiant.c` | 72 | Student average, display, random generation |
| `liste.h` | 21 | Singly linked list API |
| `liste.c` | 224 | Unsorted list operations, search, delete, sorts, top-k |
| `tableau.h` | 23 | Sorted dynamic array API (`TabEtu`) |
| `tableau.c` | 206 | Dynamic array, binary search (`Dichotomie`), interactive helpers |
| `arbre.h` | 55 | Binary search tree API (`NoeudABR`) |
| `arbre.c` | 229 | BST insertion, search, count, delete, traversal, height/size |
| `annuaire.h` | 36 | Unified multi-structure container API (`Annuaire`) |
| `annuaire.c` | 146 | Dispatcher and bulk loaders over the 3 structures |
| `graph.h` | 14 | Measurement API and `MAX_ETUDIANTS` (1,000,000) |
| `graph.c` | 148 | Benchmarking (100 reps across 5 sizes) and `mesures.dat`/`.gp` export |
| `menu.h` | 13 | Console menu API |
| `menu.c` | 113 | Interactive console menu and operation loops |
| `Makefile` | 54 | Build system (`make`, `run`, `clean`, `distclean`) |
| `README.md` | 102 | User documentation |

---

## 3. Build and run

- **Compile:** `make`
- **Run:** `make run` (or `./main`)
- **Clean objects & binary:** `make clean`
- **Clean all generated graph files (`mesures.dat`, `mesures.gp`, `comparaison.png`):** `make distclean`

Direct compilation command:
```sh
gcc -Wall -Wextra -std=c11 -o main main.c menu.c annuaire.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

---

## 4. Data model and key invariants

- **Grades & Average:** Grades are floating-point values between 0 and 20. `moyenne_etudiant(etudiant *e)` sums them, divides by 5, multiplies by 100, rounds with `lroundf`, and divides by 100.0.
- **Linked List:** Unsorted singly linked list. `ajouter_liste` appends to tail (O(n)). Nodes own heap-allocated `etudiant` structures (`free` on deletion/destruction).
- **Sorted Array:** `TabEtu` stores a dynamically reallocated array (`realloc`) kept sorted in ascending order by average. Binary search (`Dichotomie`) handles exact matches and returns index spans for duplicates.
- **BST (ABR):** Iterative insertion (`inserer_abr`). Invariant: left child < key <= right child (duplicates go right). Deletion handles 0, 1, or 2 children via in-order successor (`minimum_abr`).

---

## 5. Memory ownership and conventions

- **Linked List:** Nodes (`liste`) and student pointers (`etudiant *e`) inside them are heap-allocated. `supprimer_etudiant` and `detruire_liste` free both the node and the student.
- **Sorted Array (`TabEtu`):** Stores students by value in a contiguous heap buffer `T->E`. `InitTab` allocates, `InserTab` reallocates (`realloc`), `LibTab` frees `T->E`.
- **BST (`NoeudABR`):** Stores students by value in tree nodes (`NoeudABR`). `detruit_arbre` frees nodes recursively; student data lives inside the nodes.
- **Annuaire:** Manages instances of all three structures simultaneously for unified operations and benchmarking.

---

## 6. Module reference and function inventory

### 6.1 `main.c`
- `int main(void)`: Program entry point. Immediately invokes `lancer_menu()`.

### 6.2 `etudiant.h` / `etudiant.c`
- `float moyenne_etudiant(etudiant *e)`: Computes general average rounded to two decimals using `lroundf`.
- `void afficher_etudiant(etudiant *e)`: Prints student details (name, first name, age, sex, average) to stdout.
- `Sexe saisir_sexe(void)`: Prompts until valid sex ('M' or 'F') is entered.
- `void generernom(char mot[])`: Generates a random uppercase string of length 10–49.
- `etudiant *generer_etudiant(void)`: Allocates and returns a student filled with random data (name, age 18–37, sex, 5 grades between 0 and 20).

### 6.3 `liste.h` / `liste.c`
- `liste *creeNoeud(etudiant *e)`: Allocates and initializes a list node owning `e`.
- `liste *ajouter_liste(liste *l, etudiant *e)`: Appends node to tail. Time: O(n).
- `bool etudiant_existe_l(liste *l, float val)`: Linear search for average `val`. Time: O(n).
- `int nombre_moyenne(liste *l, float val)`: Counts students matching average `val`. Time: O(n).
- `liste *supprimer_etudiant(liste *l, float val)`: Removes first node matching average `val`, freeing node and student. Time: O(n).
- `void trier_liste(liste *l)` / `trier_liste_decroissant(liste *l)`: Bubble sorts list in ascending or descending order. Time: O(n²).
- `void afficher_liste_trie(liste *l)`: Displays sorted list.
- `void afficher_k_meilleur_etudiant(liste *l, int k)`: Displays top-k students.
- `void detruire_liste(liste **l)`: Frees all nodes and student pointers in list.
- `liste *generer_liste_etudiant(liste *l, int n)`: Appends `n` random students.

### 6.4 `tableau.h` / `tableau.c`
- `void vider(void)`: Clears stdin input buffer.
- `int InitTab(TabEtu *T, int capacite)`: Allocates dynamic array of given capacity.
- `int InserTab(TabEtu *T, etudiant e)`: Inserts student while maintaining ascending order, reallocating if full. Time: O(n).
- `void AjoutTab(TabEtu *T)`: Interactive prompt to add a student.
- `int Dichotomie(TabEtu *T, float moy, int *Debut, int *Fin)`: Binary search finding exact average, writing start and end indices of duplicates. Time: O(log n).
- `void RechTab(TabEtu *T)` / `SuppTab` / `AfchTabUp` / `TopkTab` / `AleaTaB` / `LibTab`: Interactive array search, deletion, display, top-k, random generation, and freeing.

### 6.5 `arbre.h` / `arbre.c`
- `NoeudABR *nouveau_noeud(etudiant e)`: Allocates a new BST node.
- `NoeudABR *inserer_abr(NoeudABR *a, etudiant e)`: Iterative BST insertion (duplicates go right). Time: O(h).
- `int rechercher_abr(NoeudABR *a, float moyenne)`: Returns 1 if average exists, 0 otherwise. Time: O(h).
- `int compter_abr(NoeudABR *a, float moyenne)`: Counts nodes matching average. Time: O(h + matches).
- `NoeudABR *minimum_abr(NoeudABR *racine)`: Returns node with minimum key in subtree.
- `static NoeudABR *supprimer_moyenne(...)` / `NoeudABR *supprimer_abr(...)`: Three-case BST deletion. Time: O(h).
- `void afficher_croissant_abr(NoeudABR *a)`: In-order traversal displaying students.
- `int parcours_croissant_abr(NoeudABR *a, etudiant *tab)`: Fills array via in-order traversal.
- `void topk_abr(NoeudABR *a, int k)`: Displays top-k students via reverse in-order.
- `int hauteur_abr(NoeudABR *a)` / `taille_abr(NoeudABR *a)`: Computes tree height and node count.
- `void detruit_arbre(NoeudABR *a)`: Recursively frees all tree nodes.
- `NoeudABR *construire_abr_equilibre(etudiant *tab, int n)`: Builds balanced BST from sorted array.

### 6.6 `annuaire.h` / `annuaire.c`
- `void ann_init(Annuaire *an)` / `ann_libere(Annuaire *an)`: Initializes or frees all three structures in an `Annuaire` container.
- `const char *ann_nom(Structure s)`: Returns human-readable structure name.
- `void ann_charge(Annuaire *an, Structure s, etudiant *tab, int n)`: Bulk loader (uses O(1) head insertion for lists, standard insertion for array/BST).
- `void ann_ajoute(Annuaire *an, Structure s, etudiant e)`: Adds one student to specified structure.
- `int ann_nombre(Annuaire *an, Structure s)`: Returns total student count in structure.
- `int ann_liste(Annuaire *an, Structure s, etudiant *buf, int cap)`: Collects and sorts students into a flat buffer.
- `etudiant *ann_chercher(Annuaire *an, Structure s, float moy)`: Returns pointer to matching student, or NULL.
- `bool ann_trouve(Annuaire *an, Structure s, float moy)`: Returns true if student with average exists.
- `void ann_supprime(Annuaire *an, Structure s, float moy)`: Removes student matching average from structure.

### 6.7 `graph.h` / `graph.c`
- `static double ms(clock_t debut)`: Converts CPU clock ticks to milliseconds.
- `static void mesurer_point(...)`: Benchmarks 100 reps of insertion, search, and deletion across all three structures for sample size `k`, and computes theoretical memory usage in KiB.
- `static void ecrire_ligne(...)` / `static void ecrire_script(void)`: Writes `mesures.dat` (13 columns: `n`, 9 timing columns, 3 memory columns) and `mesures.gp` (gnuplot 2x2 multiplot script).
- `void afficher_graphes(int n)`: Public entry point. Generates random dataset of size `n`, samples 5 points, runs measurements, writes `mesures.dat` and `mesures.gp`.

### 6.8 `menu.h` / `menu.c`
- `void clear_screen(void)`: Clears terminal screen via ANSI escape sequence.
- `static int lire_entier(const char *invite)` / `static float lire_moyenne(const char *invite)`: Robust console input readers.
- `static void ajouter(Structure s)` / `static void afficher(Structure s)`: Console wrappers for adding and displaying students.
- `static void espace(Structure s)`: Sub-menu loop for a selected structure (add, display, search with `afficher_etudiant`, delete, return).
- `static void afficher_complexites(void)`: Prints theoretical O() complexity table for all operations and structures.
- `static void mesurer(void)`: Prompts for max size `n`, prints complexities, and invokes `afficher_graphes(n)`.
- `int menu(void)` / `void lancer_menu(void)`: Main console menu and application loop.

---

## 7. Algorithm and complexity reference

| Operation | Singly linked list | Dynamic sorted array | Binary search tree (ABR) |
|---|---|---|---|
| Insertion | O(n) (tail append) | O(n) (shift + potential realloc) | O(h) (O(log n) balanced, O(n) worst) |
| Search by average | O(n) (linear scan) | O(log n) (binary search) | O(h) |
| Deletion by average | O(n) | O(n) (shift) | O(h) |
| Sorted traversal | O(n²) (bubble sort) | O(n) (already sorted) | O(n) (in-order traversal) |
| Top-k | O(n²) | O(k) (sorted slice) | O(h + k) (reverse in-order) |

---

## 8. Known bugs and limitations
1. **`Dichotomie` out-of-bounds scan:** In `tableau.c` (line 87), the duplicate scan checks `i + 1 >= 0` instead of `i + 1 < T->taille` (fixed in our checkout to `i + 1 < T->taille`).
2. **Timing precision:** Uses `clock()` (CPU clock ticks). For very small `n`, values can be 0.0 ms/op due to clock resolution.
3. **Memory estimation:** `graph.c` computes theoretical struct sizes rather than measuring real RSS allocations.
