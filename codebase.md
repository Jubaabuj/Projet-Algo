# codebase.md — plain, complete reference to Projet-Algo

This document explains every source file in the repository, line by line. It is
written for someone reading the code for the first time. No prior knowledge of
the project is assumed.

**How to use it**

- Start with sections 1–6 for the big picture.
- Section 7 is the detailed reference. Every file has a **line map** that covers
  every block of code (blank lines aside), followed by short explanations of
  each function and each important block of code. Line numbers refer to the
  current checkout.
- Use the table of contents below to jump around. Each file has its own section.
- "n" means the number of students currently stored. "h" means the height of
  the binary tree. "O(...)" describes how the work grows as n grows.

---

## Contents

1. [What the program does](#1-what-the-program-does)
2. [Map of the repository](#2-map-of-the-repository)
3. [How the pieces fit together](#3-how-the-pieces-fit-together)
4. [One run, step by step](#4-one-run-step-by-step)
5. [Shared rules and invariants](#5-shared-rules-and-invariants)
6. [Memory ownership](#6-memory-ownership)
7. [File-by-file line reference](#7-file-by-file-line-reference)
   - [7.1 main.c](#71-mainc)
   - [7.2 menu.h](#72-menuh)
   - [7.3 menu.c](#73-menuc)
   - [7.4 etudiant.h](#74-etudianth)
   - [7.5 etudiant.c](#75-etudiantc)
   - [7.6 liste.h](#76-listeh)
   - [7.7 liste.c](#77-listec)
   - [7.8 tableau.h](#78-tableauh)
   - [7.9 tableau.c](#79-tableauc)
   - [7.10 arbre.h](#710-arbreh)
   - [7.11 arbre.c](#711-arbrec)
   - [7.12 annuaire.h](#712-annuaireh)
   - [7.13 annuaire.c](#713-annuairec)
   - [7.14 graph.h](#714-graphh)
   - [7.15 graph.c](#715-graphc)
   - [7.16 Makefile](#716-makefile)
8. [Complexity summary](#8-complexity-summary)
9. [Input, output, and screen handling](#9-input-output-and-screen-handling)
10. [Build and run](#10-build-and-run)
11. [Limitations and sharp edges](#11-limitations-and-sharp-edges)

---

## 1. What the program does

Projet-Algo is a command-line student directory. A student has a last name, a
first name, an age, a sex, and five grades. Students are stored in three
separate containers at the same time:

1. **Singly linked list** (`liste.c`) — unsorted, new students go at the end.
2. **Sorted dynamic array** (`tableau.c`) — always kept in ascending order of
   average.
3. **Binary search tree** (`arbre.c`) — ordered by average; equal averages go
   to the right.

The user picks one container in a text menu and can add a random student, list
all students, search by average, delete by average, or go back. A fourth menu
option runs a benchmark that measures the three containers and writes two
files: `mesures.dat` (numbers) and `mesures.gp` (a gnuplot script).

The sorting, searching, and deleting key is the student's **general average**,
rounded to two decimals. Every container uses exactly the same definition of
the key, so results are comparable.

---

## 2. Map of the repository

| File | Lines | Role |
|---|---:|---|
| `main.c` | 8 | Program entry point; calls the menu loop |
| `menu.h` | 10 | Declarations for the three menu functions |
| `menu.c` | 270 | All console input/output, screen handling, and the main/submenu loops |
| `etudiant.h` | 28 | Student data types and function declarations |
| `etudiant.c` | 95 | Average calculation, bubble sort, display, random students |
| `liste.h` | 24 | Linked-list node type and declarations |
| `liste.c` | 180 | Linked-list operations |
| `tableau.h` | 28 | Sorted-array type and declarations |
| `tableau.c` | 224 | Sorted-array operations and interactive helpers |
| `arbre.h` | 28 | Tree-node type and declarations |
| `arbre.c` | 230 | Binary search tree operations |
| `annuaire.h` | 33 | The `Annuaire` container and the `Structure` selector |
| `annuaire.c` | 140 | Dispatcher: routes one operation to the chosen container |
| `graph.h` | 11 | Benchmark entry point and the size limit |
| `graph.c` | 149 | Benchmark and output files |
| `Makefile` | 65 | Build rules and cleanup targets |
| `README.md` | — | Short user-facing documentation |
| `codebase.md` | — | This reference |

Source files are grouped as **header / implementation** pairs. A header says
*what* exists; the matching `.c` file says *how* it works. `main.c` is the only
file with a `main` function.

---

## 3. How the pieces fit together

The call graph is layered. Higher layers call lower layers; lower layers never
call higher ones.

```
main.c
  └─ menu.c                         console UI
       ├─ annuaire.c                one API for all three containers
       │    ├─ liste.c              linked list
       │    ├─ tableau.c            sorted array
       │    ├─ arbre.c              binary search tree
       │    └─ etudiant.c           average + bubble sort helper
       └─ graph.c                   benchmark
            └─ annuaire.c           same API again
                 └─ (the three containers)
```

Key points:

- **Only `menu.c` talks to the user.** It prints menus, reads choices, and
  formats results. It never implements a data-structure algorithm.
- **Only `annuaire.c` decides which container an operation goes to.** Both the
  menu and the benchmark call it, so the dispatch logic exists once.
- **`etudiant.c` owns the shared key** (`moyenne_etudiant`) and the shared
  bubble sort (`trier_etudiants`). There is no `qsort` anywhere in the project.
- **Each container is independent.** Adding a student to the list does not add
  it to the array or the tree. The menu operates on one chosen container at a
  time; the benchmark builds all three from the same input to compare them.

---

## 4. One run, step by step

1. `make` builds `main` from the eight `.c` files and links `-lm` (needed by
   `lroundf`).
2. `main()` calls `lancer_menu()`.
3. `lancer_menu()` detects the terminal, seeds `rand()`, initialises the empty
   `Annuaire`, clears the screen once, and prints the main menu.
4. Choosing 1, 2, or 3 clears the screen and enters that container's submenu.
   The submenu is printed again below the previous results after every action;
   nothing is erased between actions.
5. Choosing 5 in a submenu clears the screen and returns to the main menu.
6. Choosing 4 in the main menu clears the screen, prints the complexity table,
   asks for a dataset size (1 to 10,000), runs the benchmark, and writes the
   output files.
7. Choosing 5 in the main menu ends the loop; all memory is freed.
8. End of input (EOF, for example Ctrl-D or a redirected file that runs out)
   also ends the loop instead of spinning forever.

---

## 5. Shared rules and invariants

**The key: a rounded average.** `moyenne_etudiant` sums the five grades, divides
by 5, multiplies by 100, rounds to the nearest integer with `lroundf`, and
divides by 100. So 12.345 becomes 12.35. All comparisons in all containers use
this rounded `float` value with direct `==` / `<` comparisons.

**Linked list.** Unsorted. New nodes are appended at the tail in normal use.
The node owns a separately allocated student. Sorting is done by swapping the
student *pointers* between nodes, never the nodes themselves.

**Sorted array.** `E[0]` through `E[taille-1]` are always in ascending average
order. This is what makes binary search valid. Students are stored by value in
one heap buffer. The buffer grows by doubling when full.

**Binary tree.** For every node: everything in the left subtree has a smaller
average; everything in the right subtree has an average greater than **or
equal to** the node's average. Equal averages therefore form a chain going
right. A balanced tree has height about log2(n); a degenerate (chain-like)
tree has height n.

**Annuaire.** Holds one list, one array, and one tree. The three sets of
students are independent. Functions take a `Structure` value
(`STR_LISTE`, `STR_TABLEAU`, `STR_ABR`) to select the container.

**Bubble sort only.** `etudiant.c:22-36` (`trier_etudiants`) sorts an array of
students. `liste.c:93-113` and `liste.c:126-146` sort a linked list. No standard
library sorting function is used.

---

## 6. Memory ownership

| Data | Where it lives | Who frees it |
|---|---|---|
| `etudiant` returned by `generer_etudiant` | Heap | Caller, or the list that takes ownership |
| List node `liste` | Heap | `supprimer_etudiant` / `detruire_liste` |
| Student pointer inside a list node | Heap | Same functions free both node and student |
| Array elements `T->E[i]` | Heap buffer, by value | `LibTab` frees the whole buffer |
| Tree nodes `NoeudABR` | Heap, student inside by value | `detruit_arbre` |
| `buf` in `menu.c:afficher` | Heap, temporary | Freed at the end of that function |
| `sous` in `graph.c:mesurer_point` | Heap, temporary sorted copy | Freed after setup |
| `jeu` in `graph.c:afficher_graphes` | Heap, shared random dataset | Freed before files are written |

Borrowed pointers: `ann_chercher` returns a pointer *inside* a container. Do
not free it, and do not keep it after an insertion or deletion in that same
container.

Failure rules: `generer_etudiant` returns `NULL` if `malloc` fails. `ann_ajoute`
silently ignores a failed student copy. `AleaTaB` stops early on failure. The
menu reports "Allocation impossible." when a generated student is `NULL`.

---

## 7. File-by-file line reference

### 7.1 main.c

8 lines. Purpose: start the application.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3 | Includes `menu.h` for `lancer_menu` |
| 5–8 | `main`: calls `lancer_menu()`, returns 0 |

`main(void)` takes no arguments. Command-line arguments are ignored; older
invocation styles such as `./main --classic` still work. All real behaviour is
in `menu.c`.

---

### 7.2 menu.h

10 lines. Purpose: expose the three menu functions.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 10 | Include guard `MENU_H` |
| 6 | `clear_screen`: clear the terminal |
| 7 | `menu`: print the main menu and return the choice |
| 8 | `lancer_menu`: run the main loop until quit |

No types are defined here. `menu.c`, `main.c` and nothing else include this
header.

---

### 7.3 menu.c

270 lines. Purpose: the whole user interface — prompts, printing, screen
clearing, and dispatch to the data structures.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–6 | Standard headers: stdio, stdlib, string, time |
| 8–15 | Platform headers: `windows.h` + a fallback definition of the virtual-terminal flag on Windows; `unistd.h` for `isatty` elsewhere |
| 17–20 | Project headers: etudiant, annuaire, graph, menu |
| 22–23 | Constants: `LIGNE` (input buffer size, 64), `LARGEUR_BLOC` (frame width, 62) |
| 25 | The one shared `Annuaire` |
| 28–29 | `interactif` (real terminal?) and `ansi` (escape sequences supported?) |
| 32–38 | Seven colour/style strings, empty when styling is off |
| 41–50 | `activer_couleurs` |
| 53–76 | `configurer_terminal` |
| 79–88 | `clear_screen` |
| 91–96 | `largeur_affichee` |
| 98–103 | `ligne_bloc` |
| 106–115 | `titre_bloc` |
| 117–118 | `erreur` and `succes` |
| 121–126 | `lire` |
| 129–133 | `lire_entier` |
| 136–140 | `lire_moyenne` |
| 142–149 | `ajouter` |
| 152–166 | `afficher` |
| 169–199 | `espace` (submenu loop) |
| 202–221 | `afficher_complexites` |
| 224–232 | `mesurer` (benchmark menu option) |
| 235–248 | `menu` (main menu) |
| 251–270 | `lancer_menu` (application loop) |

#### `menu.c:41-50` — `activer_couleurs`

Fills the seven style strings with ANSI escape codes. If the environment
variable `NO_COLOR` exists, it returns immediately and the strings stay empty,
so the program prints plain text. It is called only after the terminal has been
checked.

#### `menu.c:53-76` — `configurer_terminal`

Runs once at startup. On Windows (54–66): gets the standard output handle, sets
`interactif` if `GetConsoleMode` succeeds, switches the console to UTF-8, and
tries to enable virtual-terminal processing. If that succeeds, `ansi` becomes 1
and colours are enabled. On POSIX systems (67–75): `interactif` is
`isatty(STDOUT_FILENO)`; if `TERM` is not `dumb`, `ansi` becomes 1 and colours
are enabled. Output redirected to a file or pipe therefore gets no escape
codes and no colours.

#### `menu.c:79-88` — `clear_screen`

Public function declared in `menu.h`. Returns immediately when there is no
interactive terminal. On Windows without virtual-terminal support it calls
`system("cls")` and stops. Otherwise (and on POSIX with ANSI support) it writes
`\033[2J\033[H` — clear the visible screen, move the cursor to the top-left —
and flushes stdout so the clear happens before the next output.

Screen policy: this function is called at startup, when entering a structure or
the benchmark, and when leaving a submenu. It is deliberately **not** called
between actions, so results stay on screen and the next menu is printed below
them. There is no timer and no "press Enter" pause any more.

#### `menu.c:91-96` — `largeur_affichee`

Counts the visible characters of a UTF-8 string. Lines 93–94 skip bytes whose
top two bits are `10`, which are continuation bytes of multi-byte characters.
This keeps the ASCII box borders aligned when a title contains accented
letters such as "chaînée".

#### `menu.c:98-115` — `ligne_bloc` and `titre_bloc`

`ligne_bloc` prints a cyan `+`, 60 dashes, `+`, a reset code, and a newline.
`titre_bloc` prints that border, then the title in bold at the left, pads the
rest of the line with spaces (loop at 112–113), then another border. The result
is the framed heading used by every screen.

#### `menu.c:117-118` — `erreur` and `succes`

One-line helpers that print a message in red or green and then reset the
colour. They always end with a newline.

#### `menu.c:121-140` — input helpers

`lire` prints the prompt in yellow, flushes stdout so the prompt is visible
immediately, then reads one line with `fgets`. It removes the trailing newline
or carriage return (line 125). If the input stream has ended, it writes an
empty string instead of leaving stale data in the buffer.

`lire_entier` reads a line and returns `atoi(buf)`. An empty or non-numeric line
becomes 0, which every caller treats as an invalid choice. `lire_moyenne` does
the same with `atof`, returning 0.0 for bad input.

#### `menu.c:142-149` — `ajouter`

Generates one random student on the heap. On failure it prints an error and
returns. Line 145 copies the student *by value* into the chosen container via
`ann_ajoute`. Line 146 prints the average. Line 148 frees the temporary heap
student: the container owns its own copy.

#### `menu.c:152-166` — `afficher`

Prints every student of one container, sorted by average. Line 153 counts the
students; if the count is zero, "Aucun étudiant." is printed and the function
returns. Lines 157–158 allocate a temporary array; if allocation fails it
returns silently. Line 159 calls `ann_liste`, which fills the array and sorts
it with bubble sort. Lines 160–164 print a header and one row per student:
rank, last name, first name, and rounded average. Line 165 frees the array.

#### `menu.c:169-199` — `espace`

The submenu loop. Lines 173–181 print a blank line, the framed name of the
container, and the five options. Line 182 reads the choice. The `if` chain
dispatches:

- `1` (183): add one random student via `ajouter`.
- `2` (184): list all students via `afficher`.
- `3` (185–189): ask for an average, call `ann_chercher`; print the full record
  with `afficher_etudiant` or "Introuvable.".
- `4` (190–195): ask for an average, check existence with `ann_trouve`, delete
  with `ann_supprime`, print a success or error message.
- `5` (196): clear the screen before returning to the main menu.
- anything else (197): print "Choix invalide.".

Line 198 repeats the loop until choice 5 or end of input. Because there is no
clear at the top of the loop, results from the previous action remain visible
above the next submenu.

#### `menu.c:202-221` — `afficher_complexites`

Prints the theoretical complexity table. Lines 203–209 hold five rows of four
strings: operation name, list complexity, array complexity, tree complexity.
Lines 212–218 print a blank line, the framed title, a header, and the rows.
Lines 219–220 explain `h`: O(log n) for a balanced tree, O(n) in the worst
case.

#### `menu.c:224-232` — `mesurer`

Handles main-menu option 4. Line 226 prints the complexity table. Line 227
asks for the maximum dataset size; the prompt shows 10,000 because
`MAX_ETUDIANTS` is 10,000. Line 228 rejects values outside 1–10,000. Line 229
runs `afficher_graphes(n)`. Lines 230–231 report the two output files and show
the gnuplot command.

#### `menu.c:235-248` — `menu`

Prints the main menu: blank line, framed title, one sentence, five options, and
an empty line. Line 247 returns the number typed by the user. This function
does **not** clear the screen — clearing is done by the caller when it is
actually wanted, so an invalid choice and its error message stay visible.

#### `menu.c:251-270` — `lancer_menu`

The application loop. Lines 254–256 detect the terminal, seed the random
generator with the current time, and initialise the shared `Annuaire`. Line 257
clears the screen for a fresh start. Inside the loop:

- line 259 gets the choice;
- lines 260–262: choices 1–3 clear the screen and enter that submenu;
- lines 263–265: choice 4 clears the screen and runs the benchmark;
- line 266: any other value except 5 prints "Choix invalide.";
- line 267 repeats until choice 5 or EOF.

Line 269 frees everything through `ann_libere` before returning.

---

### 7.4 etudiant.h

28 lines. Purpose: define the student record and its helpers.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 28 | Include guard `ETUDIANT_H` |
| 5 | Includes `math.h` for `lroundf` |
| 7–10 | `Sexe` enum: `M = 'M'`, `F = 'F'` |
| 12–19 | `etudiant` struct |
| 21 | `moyenne_etudiant` declaration |
| 22 | `trier_etudiants` declaration |
| 23 | `afficher_etudiant` declaration |
| 24 | `saisir_sexe` declaration |
| 25 | `generernom` declaration |
| 26 | `generer_etudiant` declaration |

The `etudiant` struct has `nom[50]`, `prenom[50]`, `age` (int), `sexe` (M or F),
and `notes[5]` (floats in [0, 20]). The 50-byte arrays allow at most 49
characters plus the terminating zero.

---

### 7.5 etudiant.c

95 lines. Purpose: calculate averages, sort arrays of students, print a
student, and generate random students.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–7 | Standard headers: stdio, string, stdlib, time, math |
| 9 | Includes `etudiant.h` |
| 11–19 | `moyenne_etudiant` |
| 21–36 | `trier_etudiants` |
| 38–49 | `afficher_etudiant` |
| 51–63 | `saisir_sexe` |
| 65–72 | `generernom` |
| 74–95 | `generer_etudiant` |

#### `etudiant.c:12-19` — `moyenne_etudiant`

Lines 13–16 add the five grades. Line 17 divides by 5. Line 18 multiplies by
100, rounds with `lroundf`, and divides by 100.0. The result is the key used by
sorting, searching, deletion, and the tree.

#### `etudiant.c:22-36` — `trier_etudiants`

Bubble sort of `tab[0..n-1]` in ascending average order. Line 24 walks over the
array from the outside in; the last `i` positions are already in place. Lines
25–33 compare each neighbouring pair and swap whole `etudiant` values when the
left one is larger. Line 34 stops early if a whole pass made no swap, which
makes already-sorted input cheap. Worst case: O(n²) comparisons, each comparing
two rounded averages.

This is the only array sort in the project. It replaced `qsort` and is used
both by `ann_liste` (for display) and by `mesurer_point` (to prepare the array
input for the benchmark).

#### `etudiant.c:38-49` — `afficher_etudiant`

Prints five lines: last name, first name, age, sex (as "Homme" or "Femme"), and
the rounded average with two decimals. The caller must pass a valid student.

#### `etudiant.c:52-63` — `saisir_sexe`

Prompts for M or F. Lines 56–61 return the matching enum value. If the input is
anything else, line 62 calls itself again. This is a legacy helper; the menu
does not use it (the array's `AjoutTab` reads the sex directly).

#### `etudiant.c:66-72` — `generernom`

Picks a random length from 10 to 49 (line 67), fills the buffer with random
uppercase letters (68–70), and terminates the string (71). The caller's buffer
must have room for 50 bytes.

#### `etudiant.c:75-95` — `generer_etudiant`

Allocates one student on the heap. Lines 77–79 return `NULL` if allocation
fails. Lines 80–81 build random names. Line 82 picks an age from 18 to 37.
Lines 83–89 pick the sex. Lines 90–93 give each of the five grades a random
value from 0 to 20 in steps of 0.25 (`rand() % 81` divided by 4). Line 94
returns the student. The caller owns it and must free it or hand it to a
container that copies it.

---

### 7.6 liste.h

24 lines. Purpose: define a list node and declare the list operations.

**Line map**

| Lines | Content |
|---|---|
| 1–2 | File comment, including the ownership rule |
| 4–5, 24 | Include guard `LISTE_H` |
| 7–10 | `liste` struct |
| 12 | `creeNoeud` |
| 13 | `ajouter_liste` |
| 14 | `etudiant_existe_l` |
| 15 | `nombre_moyenne` |
| 16 | `supprimer_etudiant` |
| 17 | `trier_liste` |
| 18 | `afficher_liste_trie` |
| 19 | `trier_liste_decroissant` |
| 20 | `afficher_k_meilleur_etudiant` |
| 21 | `detruire_liste` |
| 22 | `generer_liste_etudiant` |

The node has `e`, an owned pointer to a heap student, and `suivant`, the next
node or `NULL`. This header expects `etudiant.h` and `stdbool.h` to have been
included before it (they are, through `annuaire.h` and the `.c` files).

---

### 7.7 liste.c

180 lines. Purpose: implement the unsorted singly linked list.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–8 | Standard and project includes |
| 10–18 | `creeNoeud` |
| 21–35 | `ajouter_liste` |
| 38–49 | `etudiant_existe_l` |
| 52–64 | `nombre_moyenne` |
| 67–90 | `supprimer_etudiant` |
| 93–113 | `trier_liste` |
| 116–123 | `afficher_liste_trie` |
| 126–146 | `trier_liste_decroissant` |
| 149–160 | `afficher_k_meilleur_etudiant` |
| 163–171 | `detruire_liste` |
| 174–180 | `generer_liste_etudiant` |

#### `liste.c:10-18` — `creeNoeud`

Allocates a node (line 11), returns `NULL` if allocation fails (12–14), sets
`suivant` to `NULL` and stores the student pointer (15–16), then returns the
node. Ownership of `e` moves into the node. O(1).

#### `liste.c:21-35` — `ajouter_liste`

Creates a new node (22). If creation failed, line 24 returns the list unchanged.
If the list was empty, line 27 returns the new node as the new head. Lines
29–32 walk to the last node; line 33 links the new node there. Line 34 returns
the unchanged head. O(n) for a non-empty list.

#### `liste.c:38-49` — `etudiant_existe_l`

Returns `false` for an empty list (39–41). Lines 42–47 walk the list and return
`true` at the first student whose average equals `val`. Line 48 returns `false`
when nothing matched. O(n).

#### `liste.c:52-64` — `nombre_moyenne`

Returns 0 for an empty list (53–55). Lines 56–63 count all students with an
average exactly equal to `val`. Always O(n) because the whole list is scanned.

#### `liste.c:67-90` — `supprimer_etudiant`

Removes the **first** matching student. Lines 68–70 handle an empty list.
Lines 71–77 handle the special case where the head itself matches: save the
next node, free the student and the node, return the new head. Lines 78–81 walk
until the *next* node has the wanted average. Lines 82–84 return the list
unchanged if no node matched. Lines 85–88 unlink the found node, free its
student and the node itself. Line 89 returns the head. O(n).

#### `liste.c:93-113` — `trier_liste`

Bubble sort in ascending average order. Lines 94–96 do nothing for an empty or
one-element list. Line 99 starts with a non-zero counter so the outer loop runs.
Lines 100–112 make one full pass: reset the counter, compare each pair
(103–104), swap the two **student pointers** (105–108) when they are out of
order, and count the swap. If a pass makes no swap (the counter stays 0), line
112 leaves the loop. O(n) on already-sorted input, O(n²) otherwise.

#### `liste.c:116-123` — `afficher_liste_trie`

Sorts the list first (117), then prints a dashed separator and the full record
of each student (118–122). The list is left sorted.

#### `liste.c:126-146` — `trier_liste_decroissant`

Same bubble sort as above with the comparison reversed at line 137, so the
largest averages move to the front. O(n²) worst case.

#### `liste.c:149-160` — `afficher_k_meilleur_etudiant`

Does nothing when the list is empty or `k <= 0` (150–152). Line 153 sorts the
list descending. Line 154 prints a heading. Lines 155–159 print at most `k`
students with their rank. The list is left sorted descending.

#### `liste.c:163-171` — `detruire_liste`

Frees the whole list. Line 165 loops while the head is not `NULL`; line 166
saves the next node before freeing; lines 167–168 free the student and the node;
line 169 advances the head. Taking the address of the head pointer (`liste **l`)
lets the caller's pointer end up `NULL`. O(n).

#### `liste.c:174-180` — `generer_liste_etudiant`

Adds `n` random students by repeated tail insertion (175–179). Because each
append walks the whole list, the total work is O(n²). Not used by the menu.

---

### 7.8 tableau.h

28 lines. Purpose: define the sorted array type and declare its operations.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 28 | Include guard `TABLEAU_H` |
| 6 | Includes `etudiant.h` |
| 8–14 | `TabEtu` struct |
| 16 | `vider` |
| 17 | `InitTab` |
| 18 | `InserTab` |
| 19 | `AjoutTab` |
| 20 | `Dichotomie` |
| 21 | `RechTab` |
| 22 | `SuppTab` |
| 23 | `AfchTabUp` |
| 24 | `TopkTab` |
| 25 | `AleaTaB` |
| 26 | `LibTab` |

`TabEtu` has `E` (the heap buffer), `taille` (how many students are in it), and
`capacite` (how many fit). The invariant `capacite >= taille` is maintained,
and the first `taille` entries are always sorted by average.

---

### 7.9 tableau.c

224 lines. Purpose: implement the sorted dynamic array. The interactive
functions here use `scanf` and are legacy: the menu itself does not call them.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–6 | Standard and project includes |
| 9–13 | `vider` |
| 16–26 | `InitTab` |
| 29–45 | `InserTab` |
| 48–86 | `AjoutTab` |
| 89–112 | `Dichotomie` |
| 115–133 | `RechTab` |
| 136–170 | `SuppTab` |
| 172–178 | `AfchTabUp` |
| 181–195 | `TopkTab` |
| 198–217 | `AleaTaB` |
| 220–224 | `LibTab` |

#### `tableau.c:9-13` — `vider`

Reads characters until a newline. If the input ends first, it exits the whole
program with `EXIT_FAILURE`. It is called after every `scanf` in this file so
leftover characters cannot corrupt the next read.

#### `tableau.c:16-26` — `InitTab`

Forces a capacity of at least 1 (17), allocates the buffer (18), prints an
error and returns 0 on failure (19–22), then sets `taille = 0` and `capacite`
(23–24) and returns 1.

#### `tableau.c:29-45` — `InserTab`

If the buffer is full (30), doubles `capacite` — or starts at 1 if it was 0 —
and `realloc`s (31–36). On failure it returns 0 without changing the array.
Lines 37–41 walk backwards, shifting each larger student one slot to the right.
Line 42 writes the new student into the free slot, line 43 increases `taille`,
and line 44 returns 1. Insertion is O(n) because of the shifting; appending an
already-larger student is effectively O(1).

#### `tableau.c:48-86` — `AjoutTab`

Interactive student entry. Lines 52–57 read the last and first name with a
width limit of 49 and flush the rest of each line. Lines 58–65 re-prompt until
a positive age is entered. Lines 66–72 do the same for the sex. Lines 74–83
read five grades, each between 0 and 20, re-prompting on bad input. Line 85
inserts the student through `InserTab` or prints a failure message.

#### `tableau.c:89-112` — `Dichotomie`

Binary search for an exact average. Lines 90–92 take a shortcut to the buffer
and set the search range. Lines 93–110 halve the range each time. When a match
is found at `milieu` (95), lines 96–98 move right while the next student has the
same average and store the last such index in `*FinMoy`; lines 100–102 move
left similarly and store the first index in `*DebutMoy`. Line 104 returns one
matching index. If the loop ends without a match, line 111 returns -1. The
bounds checks (`i + 1 < T->taille` and `i - 1 >= 0`) prevent reading outside the
array. O(log n) for the search plus O(d) to span d duplicate students.

#### `tableau.c:115-133` — `RechTab`

Asks for a target average in [0, 20] with validation (116–123), calls
`Dichotomie` (124–125), prints every student in the duplicate range and the
count (126–131), or prints "Aucun etudiant trouver." (132).

#### `tableau.c:136-170` — `SuppTab`

Asks for an average (137–146), uses `Dichotomie` to find the duplicate range
(147), lists those students numbered from 1 (148–155), asks which number to
delete (156–162), shifts the tail one slot left (163–165), and reduces `taille`
(166). If nothing matched, line 168 prints a message.

#### `tableau.c:172-178` — `AfchTabUp`

Prints all students in ascending order. The array is already sorted, so this is
a simple forward loop.

#### `tableau.c:181-195` — `TopkTab`

Asks for a positive k (182–188), clamps it to `taille` (189), then walks the
array backwards from the end, printing rank and record (190–194). O(k).

#### `tableau.c:198-217` — `AleaTaB`

Asks for a positive n (200–206), sets `capacite` and `taille` to n (207–208),
then inserts n generated students through `InserTab` (209–216), stopping early
if generation or insertion fails. See section 11 for a caveat about lines
207–208.

#### `tableau.c:220-224` — `LibTab`

Frees the buffer, sets `E` to `NULL`, and sets `taille` and `capacite` to 0.
Safe on an already-empty array because `free(NULL)` does nothing.

---

### 7.10 arbre.h

28 lines. Purpose: define the tree node and declare the tree operations.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 28 | Include guard `ARBRE_H` |
| 6–8 | Includes: `etudiant.h`, stdio, stdlib |
| 10–14 | `NoeudABR` struct |
| 16 | `inserer_abr` |
| 17 | `rechercher_abr` |
| 18 | `compter_abr` |
| 19 | `topk_abr` |
| 20 | `supprimer_abr` |
| 21 | `afficher_croissant_abr` |
| 22 | `parcours_croissant_abr` |
| 23 | `hauteur_abr` |
| 24 | `taille_abr` |
| 25 | `detruit_arbre` |
| 26 | `construire_abr_equilibre` |

A node stores one `etudiant` **by value** plus two child pointers. Only nodes
are allocated; there is no separately allocated student inside a node.

---

### 7.11 arbre.c

230 lines. Purpose: implement the binary search tree.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3 | Includes `arbre.h` (which brings in the rest) |
| 6–18 | `nouveau_noeud` |
| 21–49 | `inserer_abr` |
| 52–67 | `rechercher_abr` |
| 70–87 | `compter_abr` |
| 90–96 | `minimum_abr` |
| 99–132 | `supprimer_moyenne` (static helper) |
| 134–138 | `supprimer_abr` |
| 140–147 | `afficher_croissant_abr` |
| 150–161 | `parcours_croissant_abr` |
| 164–174 | `topk_rec` (static helper) |
| 176–181 | `topk_abr` |
| 184–193 | `hauteur_abr` |
| 196–201 | `taille_abr` |
| 204–211 | `detruit_arbre` |
| 214–225 | `equilibre_rec` |
| 227–230 | `construire_abr_equilibre` |

#### `arbre.c:6-18` — `nouveau_noeud`

Allocates a node, prints an error and returns `NULL` on failure (8–12), copies
the student into the node (13), sets both children to `NULL` (15–16), and
returns it. Not declared in the header; used inside this file only.

#### `arbre.c:21-49` — `inserer_abr`

Creates the new node first (23) and returns the old tree unchanged if that
failed (24–26). Line 27 caches the new average. Lines 28–29 set up an iterative
descent; the loop at 32–38 moves left for smaller averages and right for equal
or larger ones, so duplicates go right. Lines 40–42 handle an empty tree by
returning the new node as the root. Lines 44–47 attach the node to the parent.
Line 48 returns the root. The descent is iterative rather than recursive to
avoid stack overflow on a degenerate tree. O(h).

#### `arbre.c:52-67` — `rechercher_abr`

Walks the tree (56–65): equal average returns 1 (58–59), smaller goes left
(61–62), larger goes right (63–64). Reaching `NULL` means not found, so line 66
returns 0. O(h).

#### `arbre.c:70-87` — `compter_abr`

Counts all students with a given average. For a smaller target it goes left
(77–78). Otherwise, if the current node matches it increments the counter
(80–82); it then always goes right (83), because all duplicates were inserted
to the right. O(h + number of matches).

#### `arbre.c:90-96` — `minimum_abr`

Follows left children until there is no left child (92–94) and returns that
node. Used to find the in-order successor during deletion. The caller must pass
a non-`NULL` root.

#### `arbre.c:99-132` — `supprimer_moyenne`

Recursive deletion helper. Lines 101–103 stop at an empty subtree. Lines
105–107 recurse left or right while searching. Once the node is found, line 109
sets the caller's `supprime` flag to 1. Then the three classic cases:

- leaf (111–114): free the node and return `NULL`;
- one child (115–124): free the node and return the child as the new subtree
  root;
- two children (125–129): find the in-order successor in the right subtree,
  copy its student into the current node, then delete that successor from the
  right subtree using a throwaway flag.

Line 131 returns the possibly new subtree root. O(h).

#### `arbre.c:134-138` — `supprimer_abr`

Public wrapper. Line 136 resets `supprime` to 0, then calls the helper, so the
flag means "a node was actually deleted".

#### `arbre.c:140-147` — `afficher_croissant_abr`

In-order traversal: left subtree, print the node's student, right subtree.
Prints students in ascending average order. O(n).

#### `arbre.c:150-161` — `parcours_croissant_abr`

Same in-order order, but copies students into `tab` instead of printing. Line
156 fills from the left subtree, 157 stores the current student, 159 fills
from the right subtree starting at the running index `n`. Returns how many
students were written. The caller must provide an array large enough for the
whole tree; `taille_abr` is normally used to size it.

#### `arbre.c:164-174` — `topk_rec`

Reverse in-order traversal: right subtree first (168), print the current node
if fewer than k have been printed (169–172), then the left subtree (173). Line
166 stops the recursion when the tree is empty or k students have been printed.
O(h + k).

#### `arbre.c:176-181` — `topk_abr`

Public wrapper: resets the shared counter to 0 (178) and starts `topk_rec`
(180).

#### `arbre.c:184-193` — `hauteur_abr`

Returns 0 for an empty tree (188–189). Otherwise computes both subtree heights
(190–191) and returns 1 plus the larger one (192). O(n).

#### `arbre.c:196-201` — `taille_abr`

Returns 0 for an empty tree (198–199), otherwise 1 plus the sizes of both
subtrees (200). O(n).

#### `arbre.c:204-211` — `detruit_arbre`

Post-order free: free children first (208–209), then the node itself (210).
Students need no separate free because they live inside the nodes.

#### `arbre.c:214-225` — `equilibre_rec`

Builds a balanced tree from a sorted array. Lines 218–220 stop when the index
range is empty and pick the middle element. Line 221 inserts that element;
lines 222–223 recurse on the left and right halves. Inserting the middle first
keeps the height logarithmic. O(n log n) in total.

#### `arbre.c:227-230` — `construire_abr_equilibre`

Public wrapper: starts `equilibre_rec` with a `NULL` root over indices
`0..n-1`. Not used by the menu or the benchmark.

---

### 7.12 annuaire.h

33 lines. Purpose: expose one API for all three containers.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 33 | Include guard `ANNUAIRE_H` |
| 6–11 | Includes and the four data-structure headers |
| 13 | `Structure` enum |
| 15–20 | `Annuaire` struct |
| 22 | `ann_init` |
| 23 | `ann_libere` |
| 24 | `ann_nom` |
| 25 | `ann_charge` |
| 26 | `ann_ajoute` |
| 27 | `ann_nombre` |
| 28 | `ann_liste` |
| 29 | `ann_chercher` |
| 30 | `ann_trouve` |
| 31 | `ann_supprime` |

`Structure` is `STR_LISTE`, `STR_TABLEAU`, or `STR_ABR` — the selector passed
to every operation. `Annuaire` holds ` liste *l`, `TabEtu t`, and `NoeudABR *a`;
these are three independent sets of students.

---

### 7.13 annuaire.c

140 lines. Purpose: dispatch each operation to the selected container. It
contains no data-structure algorithms of its own.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–6 | Includes |
| 8–14 | `ann_init` |
| 16–21 | `ann_libere` |
| 23–27 | `ann_nom` |
| 30–47 | `ann_charge` |
| 49–60 | `ann_ajoute` |
| 62–72 | `ann_nombre` |
| 75–83 | `collecter` (static helper) |
| 85–98 | `ann_liste` |
| 100–121 | `ann_chercher` |
| 123–125 | `ann_trouve` |
| 127–140 | `ann_supprime` |

#### `annuaire.c:8-14` — `ann_init`

Sets the list head and tree root to `NULL` and the array to
`E = NULL, taille = 0, capacite = 0`. Safe on a fresh or already-freed
container.

#### `annuaire.c:16-21` — `ann_libere`

Frees the list with `detruire_liste` (17), frees the array buffer if it was
allocated (18), frees the tree with `detruit_arbre` (19), and resets the
container with `ann_init` (20).

#### `annuaire.c:23-27` — `ann_nom`

Returns the French display name: "Liste chaînée", "Tableau trié", or "Arbre
binaire de recherche". Used as the submenu title.

#### `annuaire.c:30-47` — `ann_charge`

Bulk load for benchmark setup only. For the list (34–42) it copies each student
to the heap and inserts at the **head**, which is O(1) per student and keeps
large setups fast; it stops early if a copy or node allocation fails. For the
other two containers it uses normal insertion (43–45). There is no `qsort`
here: callers pass an already-sorted array when the array container is wanted.

#### `annuaire.c:49-60` — `ann_ajoute`

Inserts one student into the chosen container. List (50–54): make a heap copy
and append it; a failed copy is silently ignored. Array (55–56): `InserTab`
keeps the sorted order. Tree (57–58): `inserer_abr` maintains the tree rule.
The student is stored by value in the array and tree; the list owns a copy.

#### `annuaire.c:62-72` — `ann_nombre`

Count students in the chosen container. List: walk and count (66–68), O(n).
Array: return the cached `taille` (70), O(1). Tree: `taille_abr` (71), O(n).

#### `annuaire.c:75-83` — `collecter`

Recursive in-order helper for the tree. Line 78 stops at `NULL`. Lines 79–81
collect the left subtree, the current student (only if there is room), and the
right subtree with the remaining capacity. This guarantees no write past
`buf[cap-1]`.

#### `annuaire.c:85-98` — `ann_liste`

Fills the caller's array with up to `cap` students from one container and
sorts it in ascending average order. List (89–90): copy each student pointer's
value, stopping at `cap`. Array (91–92): copy the first `taille` entries. Tree
(93–94): use `collecter`. Line 96 calls `trier_etudiants` — the bubble sort —
on the result. Line 97 returns the number written. The caller owns `buf`.

#### `annuaire.c:100-121` — `ann_chercher`

Find a student by exact rounded average. List (105–109): linear scan. Array
(110–113): `Dichotomie`, returning `&an->t.E[i]` or `NULL`. Tree (114–120):
iterative descent using the left-smaller / right-or-equal rule. Returns a
borrowed pointer into the container, or `NULL`.

#### `annuaire.c:123-125` — `ann_trouve`

Convenience wrapper: true when `ann_chercher` found something.

#### `annuaire.c:127-140` — `ann_supprime`

Delete the first student with the given average. List (130–131):
`supprimer_etudiant`. Array (132–136): binary search, then shift the tail left
and reduce `taille`. Tree (137–138): `supprimer_abr` with a throwaway flag.
Nothing happens if the average is absent.

---

### 7.14 graph.h

11 lines. Purpose: declare the benchmark entry point and its size limit.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–4, 11 | Include guard `GRAPH_H` |
| 6 | `MAX_ETUDIANTS` = 10,000 |
| 8–9 | `afficher_graphes` declaration |

The limit of 10,000 was chosen because the setup sort is a bubble sort, which
becomes very slow for larger datasets.

---

### 7.15 graph.c

149 lines. Purpose: time the three containers, estimate memory, and write the
data and plot script.

**Line map**

| Lines | Content |
|---|---|
| 1 | File comment |
| 3–8 | Includes and project headers |
| 10–13 | `REPS` (100), `NB_POINTS` (5), output filenames |
| 15–20 | `Mesure` struct |
| 23–25 | `ms` |
| 28–73 | `mesurer_point` |
| 76–86 | `ecrire_ligne` |
| 89–113 | `ecrire_script` |
| 116–149 | `afficher_graphes` |

#### `graph.c:10-13` — constants

`REPS` is the number of operations timed per measurement. `NB_POINTS` is the
number of dataset sizes sampled. The two filenames are written in the current
directory.

#### `graph.c:15-20` — `Mesure`

One sampled point. `n` is the dataset size. `temps[3][3]` holds milliseconds
per operation: index 0 = insertion, 1 = search, 2 = deletion; the second index
is the container (`Structure` order: list, array, tree). `memoire[3]` holds a
theoretical memory estimate in KiB for each container.

#### `graph.c:23-25` — `ms`

Converts CPU ticks since `debut` into milliseconds:
`(clock() - debut) * 1000 / CLOCKS_PER_SEC`. Callers divide by `REPS` to get
milliseconds per operation. `clock()` measures CPU time, not wall time.

#### `graph.c:28-73` — `mesurer_point`

Measures one sample size `k`:

- Lines 34–38: copy the first `k` students into `sous` and sort that copy with
  `trier_etudiants`. The array container needs sorted input so its insertion
  stays O(k) instead of O(k²).
- Lines 40–45: build all three containers from the same students with
  `ann_charge`. This setup is deliberately **not** timed; `sous` is freed.
- Lines 47–65: for each container, time `REPS` insertions (49–52), `REPS`
  searches on averages known to exist (54–58), and `REPS` deletions (60–64).
  Results go into `temps[operation][container]`.
- Lines 67–70: estimate memory as `k` times the size of the node/element
  structures, in KiB. These are calculations, not measured memory usage.
- Line 72: free the measurement container.

#### `graph.c:76-86` — `ecrire_ligne`

Writes one data row: `n`, then the nine timings in operation-major order, then
the three memory values. All values are whitespace-separated, so gnuplot can
read the file directly. 13 numbers per line.

#### `graph.c:89-113` — `ecrire_script`

Writes `mesures.gp`. Lines 90–93 define four panel titles and the first data
column of each group (2, 5, 8, 11). Lines 98–102 set a PNG output, grid, legend,
and a 2×2 layout. Lines 103–110 emit one `plot` command per panel, drawing
three curves (list, array, tree). Line 111 closes the multiplot; line 112
closes the file.

#### `graph.c:116-149` — `afficher_graphes`

Public benchmark entry point. Lines 122–123 reject n < 1 and clamp n to
`MAX_ETUDIANTS`. Lines 125–132 allocate the shared dataset and fill it with
random students; if any allocation fails the function returns without writing
files. Lines 134–138 sample five sizes — n/5, 2n/5, ... n — and measure each.
Line 139 frees the dataset. Lines 141–148 open `mesures.dat`, write a comment
header and the five rows, close it, and write the gnuplot script. Running
`gnuplot mesures.gp` then produces `comparaison.png`.

---

### 7.16 Makefile

65 lines. Purpose: build, run, and clean the project.

**Line map**

| Lines | Content |
|---|---|
| 1–10 | Header comment with the useful targets |
| 14–17 | Overridable toolchain variables: `CC`, `CFLAGS`, `LDFLAGS`, `LDLIBS` |
| 21–23 | Source list and derived object/dependency lists |
| 26–31 | Windows vs POSIX executable name (`main.exe` vs `main`) |
| 35 | Generated benchmark files for `distclean` |
| 38 | `.PHONY` declaration |
| 41 | Default target `all` |
| 44–45 | Link rule: all objects plus `-lm` |
| 49–50 | Compile rule with `-MMD -MP` dependency generation |
| 53–54 | `run` target |
| 57–58 | `clean` target |
| 61–62 | `distclean` target |
| 65 | Include the generated `.d` files if present |

Details:

- `CFLAGS` defaults to `-Wall -Wextra -std=c11`. Any of the variables can be
  overridden on the command line, for example
  `make CFLAGS="-O2 -Wall -Wextra -std=c11"`.
- `-lm` links the math library, needed by `lroundf` in `etudiant.c`.
- `-MMD -MP` writes one `.d` file per object, listing the headers it uses. The
  `-include` at line 65 makes `make` rebuild the right objects when a header
  changes. Missing `.d` files are fine on a first build.
- `clean` removes objects, dependency files, and the binary. `distclean` also
  removes `mesures.dat`, `mesures.gp`, `comparaison.png`, and
  `comparaison.svg`.

---

## 8. Complexity summary

| Operation | Linked list | Sorted array | Binary tree |
|---|---|---|---|
| Insert one student | O(n) tail scan | O(n) shifting | O(h) |
| Search by average | O(n) linear scan | O(log n) binary search | O(h) |
| Delete by average | O(n) | O(n) shifting | O(h) |
| Count equal averages | O(n) | O(d) after binary search | O(h + d) |
| Sorted listing | O(n²) bubble sort | O(n) already sorted | O(n) in-order |
| Top-k | O(n²) sort + k prints | O(k) from the end | O(h + k) |
| Bulk load (benchmark setup) | O(n) head insertion | O(k) with sorted input | O(k log k) typical |

`d` is the number of duplicate students with the same average. `h` is the tree
height: O(log n) when balanced, O(n) when the tree is a chain.

The project deliberately uses bubble sort for array sorting, so displaying a
large list is O(n²). This is why the benchmark cap is 10,000.

---

## 9. Input, output, and screen handling

**Two input styles exist.**

- `menu.c` uses `fgets` through `lire` (lines 121–126). Bad input becomes 0,
  and end-of-input becomes an empty string. The menu loops also stop on EOF,
  so Ctrl-D exits cleanly.
- `tableau.c` uses `scanf` plus `vider` after each read. These are older
  interactive helpers and are not called by the current menu. `vider` exits the
  program on EOF.

**Screen handling.** `configurer_terminal` decides whether output is going to
a real terminal. `clear_screen` does nothing for redirected output or a `dumb`
terminal; on Windows without ANSI support it falls back to `system("cls")`;
otherwise it writes ANSI codes and flushes. Colours are disabled by `NO_COLOR`
or an unsupported terminal. The menu prints results first and the next menu
below them; clears only happen at startup, when entering a structure or the
benchmark, and when leaving a submenu.

**Output files.** The benchmark writes `mesures.dat` (whitespace-separated
numbers with a comment header) and `mesures.gp` (a gnuplot script that reads
that file and writes `comparaison.png`). Both are created in the current
working directory, not next to the executable.

---

## 10. Build and run

```sh
make              # build ./main (or main.exe on Windows)
make run          # build and start the menu
make clean        # remove objects, .d files and the binary
make distclean    # also remove benchmark output files
```

A direct build, without the Makefile:

```sh
cc -Wall -Wextra -std=c11 -o main \
   main.c menu.c annuaire.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

`annuaire.h` includes all four data-structure headers, so any file that
includes `annuaire.h` can use `etudiant`, `liste`, `TabEtu`, and `NoeudABR`
without extra includes.

---

## 11. Limitations and sharp edges

These are real properties of the current code, useful to know when reading or
changing it.

1. **Bubble sort everywhere.** `trier_etudiants` and the list sorts are O(n²).
   Large displays and large benchmark setups are slow by design; the cap of
   10,000 exists for that reason.
2. **`AleaTaB` sets `taille` before inserting.** At `tableau.c:207-208` it sets
   `taille = n` and `capacite = n`, then calls `InserTab` n times. `InserTab`
   reads `E[taille-1]` while shifting, which is uninitialized at that point,
   and increases `taille` past n. The function is legacy and is not used by the
   menu; prefer `ann_charge` for bulk loading.
3. **`generer_liste_etudiant` has no allocation check.** At `liste.c:176` a
   failed `generer_etudiant()` would produce a node with a `NULL` student, and
   later average calculations would dereference it. Not used by the menu.
4. **`saisir_sexe` recurses on bad input.** A long run of invalid characters
   would grow the call stack. Not used by the menu.
5. **Exact float equality.** Searches compare rounded averages with `==`.
   Students whose averages round to the same value are treated as the same key;
   containers keep duplicates, and deletion removes only the first one in the
   list and tree, or a chosen one in the array's `SuppTab`.
6. **`clock()` measures CPU time.** Very small measurements can show 0.000000
   ms/op because of timer resolution.
7. **Memory figures are estimates.** `graph.c:68-70` multiplies struct sizes by
   `k`; it does not measure actual heap usage or allocator overhead.
8. **Functions that are defined but not part of the main flow.**
   `generer_liste_etudiant`, `afficher_liste_trie`,
   `afficher_k_meilleur_etudiant`, `rechercher_abr`, `compter_abr`,
   `construire_abr_equilibre`, `AjoutTab`, `RechTab`, `SuppTab`, `AfchTabUp`,
   `TopkTab`, and `AleaTaB` exist as library/interactive helpers. The menu
   reaches the containers only through the `ann_*` functions.
9. **`Dichotomie` is correctly bounded.** The duplicate scans use
   `i + 1 < T->taille` and `i - 1 >= 0`; older notes in this file described a
   bug that is not present in the current source.
10. **No persistence.** All data lives in memory for one run. Nothing is saved
    when the program exits; only the benchmark writes files.
