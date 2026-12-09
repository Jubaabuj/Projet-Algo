# codebase.md — Complete technical walkthrough of Projet-Algo

> **Scope.** This document explains the entire repository: every source file, every header, every public API, every internal helper, every data structure, the build system, the two user interfaces, the measurement pipeline, the theme system, the configuration files, and the known defects. Line numbers refer to the files as they exist in this checkout. Small files are annotated line by line; large functions are annotated in contiguous line bands small enough that every statement is accounted for.
>
> **Snapshot.** `HEAD = 2769772` (`"TUI >>> GUI :/", a wise man once said`), branch `main`. The repository is a C11 project written in French identifiers and English/French comments. The default entry point is the full-screen ANSI TUI; a classic numbered console menu remains available with `--classic`.

---

## Table of contents

1. [Project overview](#1-project-overview)
2. [Repository inventory](#2-repository-inventory)
3. [Build and run](#3-build-and-run)
4. [Architecture and execution flow](#4-architecture-and-execution-flow)
5. [Data model and key invariants](#5-data-model-and-key-invariants)
6. [Memory ownership](#6-memory-ownership)
7. [Module reference](#7-module-reference)
   - [7.1 `main.c`](#71-mainc)
   - [7.2 `etudiant.h`](#72-etudianth)
   - [7.3 `etudiant.c`](#73-etudiantc)
   - [7.4 `liste.h`](#74-listeh)
   - [7.5 `liste.c`](#75-listec)
   - [7.6 `tableau.h`](#76-tableauh)
   - [7.7 `tableau.c`](#77-tableauc)
   - [7.8 `arbre.h`](#78-arbreh)
   - [7.9 `arbre.c`](#79-arbrec)
   - [7.10 `graph.h`](#710-graphh)
   - [7.11 `graph.c`](#711-graphc)
   - [7.12 `menu.h`](#712-menuh)
   - [7.13 `menu.c`](#713-menuc)
   - [7.14 `ui.h`](#714-uih)
   - [7.15 `ui.c`](#715-uic)
   - [7.16 `themes.h`](#716-themesh)
   - [7.17 `themes.c`](#717-themesc)
   - [7.18 `tui.h`](#718-tuih)
   - [7.19 `tui.c`](#719-tuic)
   - [7.20 `Makefile`](#720-makefile)
   - [7.21 Documentation and repository metadata](#721-documentation-and-repository-metadata)
8. [Public API catalog](#8-public-api-catalog)
9. [Algorithm and complexity reference](#9-algorithm-and-complexity-reference)
10. [TUI reference](#10-tui-reference)
11. [Theme system and configuration](#11-theme-system-and-configuration)
12. [Measurement pipeline and output formats](#12-measurement-pipeline-and-output-formats)
13. [Known bugs, limitations, and inconsistencies](#13-known-bugs-limitations-and-inconsistencies)
14. [Testing and verification](#14-testing-and-verification)
15. [Glossary](#15-glossary)

---

## 1. Project overview

Projet-Algo is a student-directory manager written in C. The same in-memory collection of students can be stored in three different data structures so their behavior and performance can be compared:

| # | Structure | File pair | Ordering | Key operations |
|---|---|---|---|---|
| 1 | Singly linked list | `liste.c` / `liste.h` | Unsorted; append to tail | Linear search, bubble sort, top-k by sorting |
| 2 | Dynamic sorted array | `tableau.c` / `tableau.h` | Ascending by average | Binary search, insertion with shifting, deletion with shifting |
| 3 | Binary search tree (ABR) | `arbre.c` / `arbre.h` | In-order ascending; duplicates go right | Search, count duplicates, top-k by reverse in-order, three-case deletion |

A student is an `etudiant` structure containing a last name, first name, age, sex, and five grades. The comparison key everywhere is the **general average rounded to two decimals**:

```c
lroundf(sum_of_5_grades / 5.0f * 100.0f) / 100.0f
```

The average is recomputed by the same function whenever it is needed. It is the sort key, the search key, the deletion key, and the BST key.

The project has two front ends:

- **TUI (default).** Full-screen ANSI terminal interface with arrow-key navigation, modal dialogs, data panels, live theme preview, and direct measurement screens. Implemented by `tui.c` on top of the custom UI engine in `ui.c`.
- **Classic console menu.** Numbered menus that read from `stdin` and print to `stdout`. Enabled with `./main --classic` or `./main -c`. Implemented by `menu.c` plus the interactive helpers in `tableau.c`.

Everything is held in RAM. There is no persistence of student data. The only persisted state is the selected theme, stored in a small configuration file.

The academic context is a three-week mini-project with four authors (see `REPARTITION.md`): linked list, sorted array, BST, and experimentation/measurement.

---

## 2. Repository inventory

Line counts in this checkout:

| File | Lines | Kind | Role |
|---|---:|---|---|
| `main.c` | 19 | C source | Entry point; dispatches to TUI or classic menu |
| `etudiant.h` | 24 | C header | `Sexe`, `etudiant`, student API |
| `etudiant.c` | 72 | C source | Average, display, sex input, random generation |
| `liste.h` | 21 | C header | Linked-list type and API |
| `liste.c` | 224 | C source | Unsorted list, search/count/delete, bubble sorts, top-k |
| `tableau.h` | 23 | C header | `TabEtu` and sorted-array API |
| `tableau.c` | 206 | C source | Dynamic sorted array, binary search, interactive operations |
| `arbre.h` | 56 | C header | `NoeudABR` and BST API |
| `arbre.c` | 220 | C source | BST insertion, search, count, delete, traversals, height/size |
| `graph.h` | 17 | C header | `MAX_ETUDIANTS`, measurement entry point |
| `graph.c` | 686 | C source | Sampling, timing, comparison table, gnuplot export |
| `menu.h` | 13 | C header | Classic-menu API |
| `menu.c` | 462 | C source | Classic main menu, three submenus, comparison screen |
| `ui.h` | 91 | C header | Cell attributes, keys, drawing primitives, text fields |
| `ui.c` | 985 | C source | ANSI canvas, input parser, UTF-8, themes, config persistence |
| `themes.h` | 51 | C header | Theme model and semantic attributes |
| `themes.c` | 10 | C source | Compatibility placeholder; implementations live in `ui.c` |
| `tui.h` | 7 | C header | TUI entry point |
| `tui.c` | 1207 | C source | Full-screen screens, dialogs, forms, state, actions |
| `Makefile` | 54 | Build | Compilation, dependency generation, run/clean targets |
| `README.md` | 211 | Doc | User-facing build/usage description |
| `REPARTITION.md` | 95 | Doc | Proposed division of work |
| `REPORT_EN.md` | 1231 | Doc | Full English academic report |
| `REPORT_FR.md` | 1248 | Doc | Full French academic report |
| `.gitignore` | 12 | Config | Ignores objects, binary, generated graph files |

Total: 7,233 lines including documentation, 4,394 lines of C and headers.

### Module dependency graph

```text
                       +-----------+
                       |  etudiant |  (Sexe, etudiant, moyenne)
                       +-----+-----+
                             |
          +------------------+------------------+
          |                  |                  |
       +--v---+           +--v----+         +---v---+
       |liste |           |tableau|         | arbre |
       +--+---+           +---+---+         +---+---+
          |                   |                 |
          +---------+---------+---------+-------+
                    |                   |
                 +--v---+            +--v---+
                 | menu |            | tui  |
                 +--+---+            +--+---+
                    |                   |
                 +--v---+            +--v---+
                 | graph|            |  ui  |
                 +------+            +--+---+
                                        |
                                     +--v-----+
                                     | themes |
                                     +--------+
```

Actual `#include` dependencies:

- `etudiant.h` includes `<math.h>`; `etudiant.c` includes `<stdio.h>`, `<string.h>`, `<stdlib.h>`, `<time.h>`, `<math.h>`.
- `liste.h` includes **nothing**; it relies on `etudiant` and `bool` already being defined by the translation unit.
- `tableau.h` and `arbre.h` include `etudiant.h`.
- `graph.c` includes all three structure modules.
- `menu.c` includes the three structure modules and `graph.h`.
- `tui.c` includes `themes.h`, `ui.h`, and all data modules.
- `themes.h` includes `ui.h`; `ui.c` includes `themes.h`.
- `themes.c` only includes `themes.h` and defines a dummy symbol.
- `main.c` includes only `menu.h` and `tui.h`.

---

## 3. Build and run

### 3.1 Default make build

The `Makefile` compiles:

```text
main.c menu.c tui.c ui.c themes.c graph.c etudiant.c liste.c tableau.c arbre.c
```

and links with `-lm`.

```sh
make
./main            # full-screen TUI
./main --classic  # classic numbered menu
./main -c         # same
```

Useful targets:

```sh
make run        # build and run ./main
make clean      # remove *.o, *.d and the executable
make distclean  # make clean + remove mesures.dat, mesures.gp, comparaison.png, comparaison.svg
```

### 3.2 Verified build caveat (important)

On the current machine, the **default `make` fails** because the Makefile uses strict `-std=c11` while `tui.c` calls POSIX `fileno()`:

```text
tui.c:1067:21: error: implicit declaration of function 'fileno'
```

`fileno` is a POSIX function hidden by glibc under strict ISO C mode. Two working builds were verified:

```sh
# Option A: GNU C mode exposes POSIX declarations
make CFLAGS="-Wall -Wextra -std=gnu11"

# Option B: keep strict C11 and request POSIX 2008
make CFLAGS="-Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L"
```

A source-level fix would be to define `_POSIX_C_SOURCE 200809L` at the top of `tui.c` (before any include), or to replace `fileno(stdout)` with a portable wrapper, or simply compile with `-std=gnu11`.

### 3.3 README manual command is stale

`README.md` gives a manual command that omits `tui.c`, `ui.c`, and `themes.c`:

```sh
gcc -Wall -Wextra -std=c11 -o main \
    main.c menu.c graph.c etudiant.c liste.c tableau.c arbre.c -lm
```

Since `main.c` calls `lancer_tui()`, this command fails at link time with an undefined reference. The correct full manual command is:

```sh
gcc -Wall -Wextra -std=gnu11 -o main \
    main.c menu.c tui.c ui.c themes.c graph.c \
    etudiant.c liste.c tableau.c arbre.c -lm
```

`themes.c` may be omitted because the theme implementation is physically inside `ui.c`; the file exists only for compatibility if someone adds it explicitly.

### 3.4 Runtime requirements

- A terminal at least **62 columns × 18 rows** for the TUI (enforced by `assez_grand()` in `tui.c`).
- ANSI/VT escape support, or Windows 10+ with virtual-terminal processing enabled by `ui.c`.
- `libm` for `lroundf`.
- Gnuplot is optional and only used manually to turn `mesures.gp` into an image.
- No ncurses, no external runtime library.

### 3.5 Generated files

| File | Producer | Meaning |
|---|---|---|
| `mesures.dat` | `graph.c` | One row per sampled size `n`, 13 columns |
| `mesures.gp` | `graph.c` | Gnuplot script, 2×2 multiplot |
| `comparaison.png` | gnuplot | 1200×900 image created only when the user runs gnuplot |
| `comparaison.svg` | potential alternative | Ignored/cleaned, not produced by the generated script by default |
| `~/.config/projet-algo/theme` | `theme_sauver_config()` | One line containing the theme identifier |

---

## 4. Architecture and execution flow

### 4.1 Default TUI flow

```text
main()
 └─ lancer_tui()                         tui.c
     ├─ ui_init()                        raw mode, alternate screen, grid
     ├─ theme_charger_config()           env/config -> theme_appliquer()
     ├─ srand(time(NULL))
     └─ loop:
         ├─ ui_begin()                   clear logical canvas
         ├─ peindre_accueil(&sel)        draw header, menu, about panel
         ├─ ui_end()                     serialize canvas as ANSI
         ├─ ui_key()                     decode one key
         ├─ sel 0 -> ecran_structure(STR_LISTE)
         ├─ sel 1 -> ecran_structure(STR_TABLEAU)
         ├─ sel 2 -> ecran_structure(STR_ABR)
         ├─ sel 3 -> ecran_comparaison()
         ├─ sel 4 -> ecran_themes()
         └─ sel 5 / Esc / q -> ui_close()
```

Inside `ecran_structure`, the same pattern repeats: draw the structure screen, read a key, change menu selection or data-panel scroll, or execute an action. Actions open modal dialogs/forms and then rebuild an independent `Vue` (a flat array of student copies) for display.

### 4.2 Classic menu flow

```text
main(--classic)
 └─ lancer_menu()                        menu.c
     ├─ srand(time(NULL))
     └─ loop:
         ├─ menu()                       print 5 options, read choice
         ├─ 1 -> menu_liste()            liste.c
         ├─ 2 -> menu_tableau()          tableau.c
         ├─ 3 -> menu_arbre()            arbre.c
         ├─ 4 -> comparer_approches()
         │       └─ afficher_graphes()   graph.c
         └─ 5 -> exit
```

### 4.3 Design split between TUI and classic code

The TUI deliberately does **not** call the interactive `tableau.c` functions that print to stdout (`AjoutTab`, `RechTab`, `SuppTab`, `AfchTabUp`, `TopkTab`, `AleaTaB`) or the printing functions of `liste.c`/`arbre.c`. Instead it:

- builds a `Vue` array by copying/sorting/traversing the structure (`vue_construire`);
- draws rows itself;
- calls non-printing APIs (`InserTab`, `Dichotomie`, `inserer_abr`, `supprimer_abr`, `parcours_croissant_abr`, `compter_abr`, `hauteur_abr`, `taille_abr`);
- implements its own deletion and top-k logic over the copied array.

The one exception is `afficher_graphes()` in `graph.c`, which prints progress and a summary to stdout. The TUI temporarily redirects file descriptor 1 to `/dev/null` (or `NUL` on Windows) while it runs, restores stdout, and then reads `mesures.dat` to show the last measured point.

### 4.4 Layering of the TUI engine

| Layer | Responsibilities |
|---|---|
| `ui.c` | Terminal raw mode, alternate screen, a 2-D grid of `Cellule {codepoint, attribute}`, UTF-8 encode/decode, ANSI color emission, key decoding, text-field editing |
| `themes.h` / `ui.c` | Semantic palette, theme list, current theme, config load/save, attribute factories |
| `tui.c` | Application screens, layout, state machines, dialogs, forms, data views, actions |
| data modules | Actual storage and algorithms |

The grid is fully redrawn into an output buffer and written with one `fwrite` per frame, which avoids flicker and intermediate cursor jumps.

---

## 5. Data model and key invariants

### 5.1 `Sexe`

```c
typedef enum {
    M = 'M',   /* 77 */
    F = 'F'    /* 70 */
} Sexe;
```

The enumerators are intentionally the ASCII codes of `'M'` and `'F'`, so a `Sexe` value can be printed with `%c` after casting and compared to character literals.

### 5.2 `etudiant`

```c
typedef struct etudiant {
    char nom[50];       /* 49 chars + NUL */
    char prenom[50];    /* 49 chars + NUL */
    int age;
    Sexe sexe;
    float notes[5];     /* five grades, normally 0..20 */
} etudiant;
```

Approximate size on x86-64: 50 + 50 + 4 + 4 + 20 = **128 bytes** (4-byte alignment).

Fields:

| Field | Meaning | Invariants/notes |
|---|---|---|
| `nom` | Last name | Generated names are 10–49 uppercase letters. Manual input limited to 49 bytes. |
| `prenom` | First name | Same. |
| `age` | Age | Random: 18–37. Manual classic input only enforces `> 0`; TUI enforces 1–120. |
| `sexe` | Sex | `M` or `F`. |
| `notes[0..4]` | Five grades | Random: multiples of 0.25 in `[0, 20]`. Manual input validated 0–20. |

### 5.3 The comparison key

`moyenne_etudiant()` computes:

```c
S = sum of 5 notes;
m = S / 5.0;                         /* double after promotion */
return lroundf(m * 100) / 100.0;     /* rounded to 2 decimals */
```

Consequences:

- The key is a `float` containing a value rounded to hundredths.
- All modules call the same function, so the same student always produces the same bit pattern.
- Equality tests use `==` on `float`. This is fragile but consistent because both sides are produced by the same rounding function. User input is parsed by `scanf("%f")`/`strtod` and converted to `float`; the nearest representable float to a two-decimal value normally matches the rounded result.
- Generated grades are `(rand() % 81) / 4.0`, i.e. `0, 0.25, 0.5, …, 20`. Their averages are therefore multiples of `0.05`: only **401 distinct generated averages** from 0 to 20. Manual grades can produce any value that rounds to a hundredth, so the theoretical key space is 2001 values (0.00–20.00).
- The small key space explains why duplicates are frequent in generated datasets and why BST duplicate handling matters.

### 5.4 Structural invariants

**Linked list (`liste`)**

- Singly linked, unsorted.
- New students are appended at the tail.
- Each node owns a heap-allocated `etudiant*`.
- Sorting is done by swapping the `etudiant*` values, not by relinking nodes.
- `afficher_k_meilleur_etudiant` sorts the list in place in descending order, permanently changing its order.

**Sorted array (`TabEtu`)**

- `E` points to a heap array of `etudiant` values.
- `taille` is the number of valid elements.
- `capacite` is the allocated capacity.
- `E[0..taille-1]` is always sorted ascending by `moyenne_etudiant`.
- Insertion shifts larger elements one slot to the right.
- Deletion shifts following elements one slot to the left.
- Duplicates are allowed and are contiguous.

**BST (`NoeudABR`)**

- Each node owns an `etudiant` **value**.
- `cle` caches the rounded average.
- Left subtree keys are strictly less than the node key.
- Right subtree keys are greater than **or equal to** the node key; duplicates always go right.
- In-order traversal is therefore ascending.
- Height is measured in levels: empty tree = 0, single node = 1.
- The tree is not rebalanced during insertion. It can degenerate, especially with duplicate chains.

### 5.5 Why the BST duplicate rule matters

With `duplicate >= key` going right:

- `rechercher_abr` returns as soon as it finds one equal key.
- `compter_abr` can count all duplicates: at an equal key it increments then goes right; at a larger key it goes left; at a smaller key it goes right. Because all equal keys are reachable by this rule, the count is complete.
- Deleting one occurrence removes one node and promotes the in-order successor when the node has two children.

Recursive operations (`hauteur_abr`, `taille_abr`, `parcours_croissant_abr`, `detruit_arbre`, `supprimer_cle`, `topk_rec`) follow tree height. A degenerate tree with a million duplicate keys can overflow the call stack.

---

## 6. Memory ownership

| Structure | Owns | Freeing function | Notes |
|---|---|---|---|
| `liste` node | `etudiant *e` allocated separately | `detruire_liste(&l)` frees each `e` then each node | `supprimer_etudiant` also frees the removed student |
| `TabEtu` | Array of `etudiant` values | `LibTab(&t)` frees only `E` | Students are copied into the array |
| `NoeudABR` | An `etudiant` value inside the node | `detruit_arbre(a)` frees nodes | No separate student allocation |
| `Vue` (TUI) | Flat array of `etudiant` copies | `vue_libérer(v)` | Used only for display |
| `Champ` | Fixed `char buf[80]` | none | Value type, no heap |
| UI grid/output | `grille`, `sortie` | `ui_close` / process exit | `ui_close` is registered with `atexit` |

Important consequences:

- `graph.c` must allocate individual `etudiant` copies before inserting into a list, because `detruire_liste` calls `free()` on each student pointer. It cannot point into the shared `jeu` array.
- When the TUI deletes from a list, `supprimer_etudiant` frees the student; the TUI copies the target student into a local `cible` **before** deleting, so the confirmation display remains valid.
- The TUI's `Vue` is independent of the underlying structure. Deleting or inserting in the structure does not invalidate the view until `vue_construire` is called again.
- The array's `capacite` can exceed `taille`; `LibTab` frees the whole allocation regardless.

---

## 7. Module reference

### 7.1 `main.c`

**Purpose:** process entry point and front-end dispatch.

**Dependencies:** `<string.h>` for `strcmp`, `menu.h` for `lancer_menu`, `tui.h` for `lancer_tui`.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1 | Include `<string.h>`; used only for `strcmp`. |
| 2 | Blank. |
| 3 | Include `menu.h`; declares `lancer_menu`. |
| 4 | Include `tui.h`; declares `lancer_tui`. |
| 5 | Blank. |
| 6 | `int main(int argc, char **argv)` — standard entry point. |
| 7 | `int i;` — argument loop index. |
| 9 | Comment: the historical console menu remains available for tests/scripts. |
| 10 | Loop over every command-line argument from index 1. |
| 11 | If the argument is exactly `--classic` or `-c`, choose classic mode. |
| 12 | Call `lancer_menu()`. |
| 13 | Return 0 immediately after the classic menu exits. |
| 15 | End of the argument loop/if block; blank line. |
| 17 | No classic flag found: call `lancer_tui()` (default interface). |
| 18 | Return 0 after the TUI exits. |
| 19 | Closing brace. |

**Behavioral notes:**

- Unknown arguments are silently ignored; the TUI starts.
- The first matching `--classic`/`-c` wins and the process returns without inspecting later arguments.
- `main` contains no application logic beyond dispatch.

---

### 7.2 `etudiant.h`

**Purpose:** public student model and student-level API.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1 | Blank. |
| 2 | `#ifndef ETUDIANT_H` — include guard. |
| 3 | `#define ETUDIANT_H`. |
| 4 | `#include <math.h>` — exposes `lroundf` declaration to users of the header, although only `etudiant.c` needs it. |
| 5 | Blank. |
| 6–9 | `typedef enum { M='M', F='F' } Sexe;` — sex encoded as ASCII letters. |
| 10 | Blank. |
| 11–17 | `typedef struct etudiant { ... } etudiant;` — name, first name, age, sex, five grades. |
| 18–19 | Blank lines. |
| 20 | `float moyenne_etudiant(etudiant *e);` |
| 21 | `void afficher_etudiant(etudiant *e);` |
| 22 | `Sexe saisir_sexe();` — old-style empty parameter list (means unspecified parameters in C, should be `void`). |
| 23 | `void generernom(char mot[]);` |
| 24 | `etudiant* generer_etudiant();` — again empty parameter list. |
| 25 | `#endif` — end of include guard. |

**API notes:**

- `moyenne_etudiant` takes a non-const pointer even though it does not modify the student.
- `saisir_sexe` and `generer_etudiant` are declared with `()` rather than `(void)`; in C this means “unspecified arguments,” not “no arguments.” Calls with no arguments still work.
- The header leaks `<math.h>` into every includer.

---

### 7.3 `etudiant.c`

**Purpose:** implement the student type: average computation, console display, sex prompt, random name generation, random student generation.

**Includes:**

| Lines | Header | Why |
|---|---|---|
| 1 | `<stdio.h>` | `printf`, `scanf` |
| 2 | `<string.h>` | Included but not used directly in this file |
| 3 | `<stdlib.h>` | `malloc`, `rand` |
| 4 | `<time.h>` | Included but seeding happens in `menu.c`/`tui.c` |
| 5 | `<math.h>` | `lroundf` |
| 7 | `"etudiant.h"` | Own declarations |

### `float moyenne_etudiant(etudiant *e)` — lines 10–17

| Lines | Explanation |
|---|---|
| 10 | Function signature. |
| 11 | `float S = 0;` — accumulator. |
| 12 | Loop `i = 0..4`. |
| 13 | Add `e->notes[i]`. |
| 14 | End loop. |
| 15 | `float m = S / 5.0;` — arithmetic average (`double` division, then converted back to `float`). |
| 16 | `return lroundf(m * 100) / 100.0;` — round to nearest hundredth, divide by 100. `lroundf` returns `long`; the result is converted to `double` by `/ 100.0`, then to `float` by the return type. |
| 17 | Closing brace. |

**Complexity:** O(1) (exactly five additions). **Pure:** does not modify the student. **Key:** this is the canonical key function used by every module.

### `void afficher_etudiant(etudiant *e)` — lines 19–30

| Lines | Explanation |
|---|---|
| 19 | Signature. |
| 20 | Print last name. |
| 21 | Print first name. |
| 22 | Print age. |
| 23 | If `sexe == M`: |
| 24 | print “Homme”. |
| 25 | Else: |
| 26 | print “Femme”. |
| 27 | End if. |
| 28 | (blank inside braces) |
| 29 | Print average with `%.2f`. |
| 30 | Closing brace. |

**Output style:** one `printf` per field, each ending with `\n`. Used by the classic menu and by list/tree printing functions, not by the TUI.

**Null safety:** none; a NULL pointer crashes.

### `Sexe saisir_sexe(void)` — lines 32–43

| Lines | Explanation |
|---|---|
| 32 | Signature. |
| 33 | `char c;` |
| 34 | Print prompt with a leading newline. |
| 35 | `scanf(" %c", &c);` — skip whitespace, read one character. |
| 36 | If `c == 'M'`, return `M`. |
| 39 | Else if `c == 'F'`, return `F`. |
| 42 | Otherwise recurse and retry. |
| 43 | Closing brace. |

**Notes:**

- Only uppercase `M`/`F` are accepted.
- Recursion on every invalid character; a long invalid stream could grow the stack. It is not used by the current menus (they implement their own validation) but remains part of the API.
- Input failure/EOF is not handled; recursion can loop indefinitely on a broken stream.

### `void generernom(char mot[])` — lines 45–51

| Lines | Explanation |
|---|---|
| 45 | Signature; caller must provide enough storage. |
| 46 | `int taille = rand() % 40 + 10;` — length 10..49. |
| 47 | Loop over the chosen length. |
| 48 | Store `'A' + rand() % 26`, i.e. an uppercase letter. |
| 49 | End loop. |
| 50 | NUL-terminate at `mot[taille]`. |
| 51 | Closing brace. |

**Buffer requirement:** at least 50 bytes. The generated `etudiant.nom`/`prenom` fields are exactly 50 bytes, so this is safe. The function does not know the destination capacity and cannot validate it.

**Randomness:** uses the global C `rand()` stream seeded once by the front end.

### `etudiant *generer_etudiant(void)` — lines 53–73

| Lines | Explanation |
|---|---|
| 53 | Signature; returns a heap-allocated student or NULL. |
| 54 | `malloc(sizeof(etudiant))`. |
| 55–57 | If allocation failed, return `NULL`. |
| 58 | Generate random last name. |
| 59 | Generate random first name. |
| 60 | `age = rand() % 20 + 18` → 18..37. |
| 61 | `int c = rand() % 2`. |
| 62–64 | If `c == 0`, sex = `M`. |
| 65–67 | Else sex = `F`. |
| 68 | Loop over five grades. |
| 69 | `int tmp = rand() % 81` → 0..80. |
| 70 | `notes[i] = tmp / 4.0` → 0, 0.25, …, 20. |
| 71 | End grade loop. |
| 72 | Return the student. |
| 73 | Closing brace. |

**Call sites:** `menu.c` (list/array/tree generation), `graph.c` (`generer_jeu`), `tui.c` (`action_generer`), `liste.c` (`generer_liste_etudiant`).

---

### 7.4 `liste.h`

**Purpose:** linked-list node type and API.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1 | `#ifndef LISTE_H`. |
| 2 | `#define LISTE_H`. |
| 3 | Blank. |
| 4–7 | `typedef struct liste { etudiant *e; struct liste *suivant; } liste;` — node holds a pointer to a student and a next pointer. |
| 8 | Blank. |
| 9 | `liste *creeNoeud(etudiant *e);` |
| 10 | `liste *ajouter_liste(liste *l, etudiant *e);` |
| 11 | `bool etudiant_existe_l(liste *l, float val);` |
| 12 | `int nombre_moyenne(liste *l, float val);` |
| 13 | `liste *supprimer_etudiant(liste *l, float val);` |
| 14 | `void trier_liste(liste *l);` |
| 15 | `void afficher_liste_trie(liste *l);` |
| 16 | `void trier_liste_decroissant(liste *l);` |
| 17 | `void afficher_k_meilleur_etudiant(liste *l, int k);` |
| 18 | `void detruire_liste(liste **l);` |
| 19 | `liste *generer_liste_etudiant(liste *l, int n);` |
| 20–21 | Blank + `#endif`. |

**Critical header bug:** `liste.h` uses `etudiant` and `bool` but does not include `"etudiant.h"` or `<stdbool.h>`. Every current translation unit happens to include those first (`menu.c`, `graph.c`, `tui.c`), so it compiles, but the header is not self-contained. Including `liste.h` first in a new file fails. The academic report lists this as a known issue.

**Node size:** 16 bytes on x86-64 (two pointers).

---

### 7.5 `liste.c`

**Purpose:** unsorted singly linked list with linear operations, two in-place bubble sorts, and top-k by sorting.

**Includes:**

| Lines | Header | Why |
|---|---|---|
| 1 | `<stdio.h>` | `printf` |
| 2 | `<stdlib.h>` | `malloc`, `free` |
| 3 | `<time.h>` | Included but unused |
| 4 | `<stdbool.h>` | `bool` |
| 5 | `"etudiant.h"` | Student type and average |
| 6 | `"liste.h"` | Own declarations |

### `liste *creeNoeud(etudiant *e)` — lines 10–18

| Lines | Explanation |
|---|---|
| 10 | Signature. |
| 11 | Allocate one node. |
| 12–14 | If allocation failed, return `NULL`. |
| 15 | `l->suivant = NULL`. |
| 16 | `l->e = e` — stores the caller’s pointer, does not copy. |
| 17 | Return node. |
| 18 | Closing brace. |

**Complexity:** O(1). **Ownership:** the node does not own the student yet in a formal sense, but `detruire_liste` will `free` it, so callers must pass heap pointers.

### `liste *ajouter_liste(liste *l, etudiant *e)` — lines 21–35

| Lines | Explanation |
|---|---|
| 21 | Signature; returns the (possibly new) head. |
| 22 | Create node. |
| 23–25 | On allocation failure, return the original list unchanged (student is not freed). |
| 26–28 | If list is empty, return the new node. |
| 29 | `tmp = l`. |
| 30–32 | Walk to the last node (`tmp->suivant == NULL`). |
| 33 | Attach new node at tail. |
| 34 | Return original head. |
| 35 | Closing brace. |

**Complexity:** O(n) worst/average; O(1) if empty. **Why append:** preserves insertion order before sorting; the report notes this is the main insertion cost of the list.

**Comment lines 36–39:** best O(1) empty, average/worst O(n).

### `bool etudiant_existe_l(liste *l, float val)` — lines 41–52

| Lines | Explanation |
|---|---|
| 41 | Signature. |
| 42–44 | Empty list → `false`. |
| 45 | Loop over nodes. |
| 46 | Compare `moyenne_etudiant(l->e) == val`. |
| 47 | On match → `true`. |
| 49 | Advance. |
| 51 | Not found → `false`. |
| 52 | Closing brace. |

**Complexity:** O(n); best O(1) if head matches. Exact `float` equality. Used by `graph.c` for list search measurements.

### `int nombre_moyenne(liste *l, float val)` — lines 59–71

| Lines | Explanation |
|---|---|
| 59 | Signature. |
| 60–62 | Empty list → 0. |
| 63 | Counter `c = 0`. |
| 64 | Loop. |
| 65–67 | Increment on exact average match. |
| 68 | Advance. |
| 70 | Return count. |
| 71 | Closing brace. |

**Complexity:** O(n) in all cases (must scan everything). Used by classic list menu for search and pre-deletion checks.

### `liste *supprimer_etudiant(liste *l, float val)` — lines 78–101

| Lines | Explanation |
|---|---|
| 78 | Signature; returns new head. |
| 79–81 | Empty → `NULL`. |
| 82 | If head student’s average matches: |
| 83 | Save `l->suivant` as new head. |
| 84 | Free the student. |
| 85 | Free the node. |
| 86 | Return the saved next. |
| 89 | `tmp = l` (node before the candidate). |
| 90–92 | While there is a successor and its average does not match, advance. |
| 93–95 | If no successor, not found; return original list. |
| 96 | `tmp2 = tmp->suivant` (matching node). |
| 97 | Unlink it. |
| 98 | Free its student. |
| 99 | Free the node. |
| 100 | Return head. |
| 101 | Closing brace. |

**Behavior:** removes the **first** matching student only. Frees both student and node. **Complexity:** O(n); O(1) if head matches.

**Used by:** classic list menu (after a count check), TUI `action_supprimer`, `graph.c` deletion timing.

### `void trier_liste(liste *l)` — lines 108–128

| Lines | Explanation |
|---|---|
| 108 | Signature; sorts in place. |
| 109–111 | Empty or single-node list → return. |
| 112 | `ltmp` traversal pointer. |
| 113 | `tmp` student-pointer swap temporary. |
| 114 | `i = 1` (set to 0 when a pass makes no swap). |
| 115 | Repeat while swaps occurred. |
| 116 | Start at head. |
| 117 | `i = 0` (assume sorted this pass). |
| 118 | While successor exists. |
| 119 | If current average > next average: |
| 120–122 | Swap the two `etudiant*` values. |
| 123 | Increment swap counter/flag. |
| 124 | End if. |
| 125 | Advance. |
| 126 | End inner loop. |
| 127 | End outer loop. |
| 128 | Closing brace. |

**Algorithm:** bubble sort with early exit when a full pass performs no swap. **Complexity:** best O(n) if already sorted; average/worst O(n²). **Stability:** swapping only on strict `>` makes it stable for equal keys. **Effect:** reorders student data in the existing nodes; node links are unchanged.

### `void afficher_liste_trie(liste *l)` — lines 136–143

| Lines | Explanation |
|---|---|
| 136 | Signature. |
| 137 | Sort ascending. |
| 138 | Loop over nodes. |
| 139 | Print separator. |
| 140 | Print student. |
| 141 | Advance. |
| 142 | End loop. |
| 143 | Closing brace. |

**Complexity:** O(n²) due to sorting, plus O(n) printing. Modifies list order. Used by the classic list menu.

### `void trier_liste_decroissant(liste *l)` — lines 150–170

Same bubble sort as `trier_liste`, but the comparison is `<` (line 161), so larger averages move forward. Best O(n), average/worst O(n²), stable for equal keys. Used by top-k.

### `void afficher_k_meilleur_etudiant(liste *l, int k)` — lines 177–188

| Lines | Explanation |
|---|---|
| 177 | Signature. |
| 178–180 | Empty list or `k <= 0` → return. |
| 181 | Sort descending. |
| 182 | Print a heading without trailing newline. |
| 183 | Loop while `i < k` and list not exhausted. |
| 184 | Print rank `i+1`. |
| 185 | Print student. |
| 186 | Advance. |
| 187 | End loop. |
| 188 | Closing brace. |

**Complexity:** O(n² + k). **Side effect:** permanently sorts the list descending. Used by classic list menu. The heading is `"classement des etudiant"` (no newline, minor formatting quirk).

### `void detruire_liste(liste **l)` — lines 195–203

| Lines | Explanation |
|---|---|
| 195 | Signature; takes a pointer to the head pointer so it can null it. |
| 196 | `tmp` for the next node. |
| 197 | While `*l` is not NULL. |
| 198 | Save successor. |
| 199 | Free the student. |
| 200 | Free the node. |
| 201 | Move head to saved successor. |
| 202 | End loop. |
| 203 | Closing brace. |

**Complexity:** O(n). **Ownership:** assumes every `e` was heap-allocated with `malloc` and not shared. `graph.c` respects this by copying students into individually allocated blocks.

### `liste *generer_liste_etudiant(liste *l, int n)` — lines 210–216

| Lines | Explanation |
|---|---|
| 210 | Signature. |
| 211 | While `n > 0`. |
| 212 | Append `generer_etudiant()` to the list. |
| 213 | Decrement. |
| 214 | End loop. |
| 215 | Return head. |
| 216 | Closing brace. |

**Complexity:** O(n²) because each append walks to the tail. **Defect:** does not check whether `generer_etudiant()` returned `NULL`; a NULL student would be stored and later dereferenced. Used by the classic list menu and TUI `action_generer`.

---

### 7.6 `tableau.h`

**Purpose:** dynamic sorted-array type and API.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `TABLEAU_H`. |
| 3 | Blank. |
| 4 | `#include "etudiant.h"` — needed for `etudiant`. |
| 5 | Blank. |
| 6–11 | `typedef struct TabEtu { etudiant *E; int taille; int capacite; } TabEtu;` — heap pointer, used length, allocated capacity. |
| 12 | Blank. |
| 13 | `void vider();` — flush the rest of the current input line. |
| 14 | `int InitTab(TabEtu *T, int capacite);` — allocate. |
| 15 | `int InserTab(TabEtu *T, etudiant e);` — sorted insert. |
| 16 | `void AjoutTab(TabEtu *T);` — interactive full form. |
| 17 | `int Dichotomie(TabEtu *T, float moy, int* Debut, int* Fin);` — binary search + duplicate range. |
| 18 | `void RechTab(TabEtu *T);` — interactive search. |
| 19 | `void SuppTab(TabEtu *T);` — interactive deletion. |
| 20 | `void AfchTabUp(TabEtu *T);` — print ascending. |
| 21 | `void TopkTab(TabEtu *T);` — interactive top-k. |
| 22 | `void AleaTaB(TabEtu *T);` — interactive random generation. |
| 23 | `void LibTab(TabEtu *T);` — free array. |
| 24 | `#endif`. |

**Size of `TabEtu`:** 16 bytes on x86-64 (8-byte pointer + two 4-byte ints).

**`Dichotomie` output contract:** on success returns the index of the found element, sets `*Debut` to the first index of the equal range and `*Fin` to the last. On failure returns `-1` and does not define the outputs.

---

### 7.7 `tableau.c`

**Purpose:** maintain a dynamic array sorted ascending by student average; provide binary search, duplicate-range expansion, deletion, top-k, interactive forms, and random generation.

**Includes:** `<stdio.h>` for I/O, `<stdlib.h>` for `malloc`/`realloc`/`free`/`exit`, `"tableau.h"` for the type and declarations.

### `void vider(void)` — lines 6–10

| Lines | Explanation |
|---|---|
| 6 | Signature. |
| 7 | `int c;`. |
| 8 | `while ((c = getchar()) != '\n')` — consume until end of line. |
| 9 | `if (c == EOF) exit(EXIT_FAILURE);` — abort on end of input. |
| 10 | Closing brace. |

**Purpose:** after `scanf`, remove leftover characters (including the newline) so the next prompt starts clean. Used throughout the classic menu and `tableau.c`.

**Defect:** with redirected input, reaching EOF unexpectedly terminates the whole program instead of returning. Test scripts must supply all newlines. The header comment says “just to clear the buffer if the user made an error.”

### `int InitTab(TabEtu *T, int capacite)` — lines 11–21

| Lines | Explanation |
|---|---|
| 11 | Signature. |
| 12 | If capacity < 1, force 1. |
| 13 | `T->E = malloc(capacite * sizeof *T->E)`. |
| 14–17 | On failure, print error and return 0. |
| 18 | `taille = 0`. |
| 19 | `capacite = capacite`. |
| 20 | Return 1. |
| 21 | Closing brace. |

**Complexity:** O(1). **Used by:** classic array menu (`CAPACITE_INITIALE = 10`), TUI `ecran_structure` (10), `graph.c` (`InitTab(&t, n)`, `copier_tableau`).

### `int InserTab(TabEtu *T, etudiant e)` — lines 23–39

| Lines | Explanation |
|---|---|
| 23 | Signature; returns 1 on success, 0 on allocation failure. |
| 24 | If `taille == capacite`: |
| 25 | `n = capacite > 0 ? capacite * 2 : 1` — double capacity, or 1 if empty. |
| 26 | `realloc` the array to `n` elements. |
| 27 | On failure, return 0. |
| 28–29 | Commit new pointer and capacity. |
| 30 | End growth block. |
| 31 | `j = taille - 1` — index of last existing element. |
| 32 | While `j >= 0` and new average < average at `j`: |
| 33 | Shift `E[j]` to `E[j+1]`. |
| 34 | Decrement `j`. |
| 35 | End while. |
| 36 | Place new student at `j+1`. |
| 37 | Increment `taille`. |
| 38 | Return success. |
| 39 | Closing brace. |

**Algorithm:** insertion sort step. Finds the first position where the new key is not less than the preceding element; elements equal to the new key stay to the left (new duplicates are inserted after existing equals), preserving stability. **Complexity:** O(n) shifts worst/average; O(1) if inserted at the end; growth amortized O(1). **Memory:** doubles capacity.

**Important:** `InserTab` assumes `taille <= capacite` and that `E[0..taille-1]` are valid students. Violating this (as `AleaTaB` does) causes corruption.

### `void AjoutTab(TabEtu *T)` — lines 40–78

Interactive full student form. It duplicates the classic menu’s `saisir_etudiant` logic instead of calling it (the menu helper is static).

| Lines | Explanation |
|---|---|
| 40–41 | Signature and blank. |
| 42 | Local `etudiant e`. |
| 43 | Print “Fournir les informations suivantes”. |
| 44–45 | Prompt and read last name with `scanf(" %49[^\n]")`; then flush. |
| 47–49 | Prompt and read first name; flush. |
| 50 | `int ok;` |
| 51 | Do-loop for age. |
| 52–53 | Prompt; `ok = scanf("%d") == 1 && age > 0`. |
| 54–55 | On failure print “Age invalide”. |
| 56 | Flush. |
| 57 | Repeat while invalid. |
| 58 | `char s;`. |
| 59 | Do-loop for sex. |
| 60–61 | Prompt; read one char; valid if `M` or `F`. |
| 62 | On failure print “Sexe invalide”. |
| 63 | Flush. |
| 64 | Repeat. |
| 65 | Store sex. |
| 66 | Loop over five grades. |
| 67 | `float x;`. |
| 68 | Do-loop. |
| 69–70 | Prompt; read float; valid 0..20. |
| 71 | On failure print. |
| 72 | Flush. |
| 73 | Repeat. |
| 74 | Store grade. |
| 75 | End grade loop. |
| 76 | Blank. |
| 77 | Insert; on failure print “Ajout impossible.” |
| 78 | Closing brace. |

**Validation differences:** age only `> 0` (no upper bound), unlike the TUI’s 1–120. Names limited to 49 bytes. Used by classic array menu option 1.

### `int Dichotomie(TabEtu *T, float moy, int *DebutMoy, int *FinMoy)` — lines 79–102

| Lines | Explanation |
|---|---|
| 79 | Signature. |
| 80 | `etudiant *Tab = T->E;`. |
| 81 | `debut = 0`. |
| 82 | `fin = T->taille - 1`. |
| 83 | While `debut <= fin`: |
| 84 | `milieu = (debut + fin) / 2`. |
| 85 | If `moy == moyenne_etudiant(&Tab[milieu])`: |
| 86 | `i = milieu`. |
| 87 | While `i + 1 >= 0` **and** `Tab[i+1]` average equals target, increment `i`. |
| 88 | End upper expansion. |
| 89 | `*FinMoy = i`. |
| 90 | `i = milieu`. |
| 91 | While `i - 1 >= 0` and `Tab[i-1]` average equals target, decrement `i`. |
| 92 | End lower expansion. |
| 93 | `*DebutMoy = i`. |
| 94 | Return `milieu`. |
| 95 | End match branch. |
| 96 | If target < middle average: |
| 97 | `fin = milieu - 1`. |
| 98 | Else: |
| 99 | `debut = milieu + 1`. |
| 100 | End while. |
| 101 | Return `-1` (not found). |
| 102 | Closing brace. |

**Defect (out-of-bounds read):** line 87’s first condition is `i + 1 >= 0`, which is always true for nonnegative `i`. It should be `i + 1 < T->taille`. If the last element equals the target, the loop reads `Tab[T->taille]` and beyond until an out-of-range value differs. This is undefined behavior and can produce a wrong `*FinMoy` or crash. The lower expansion at line 91 correctly checks `i - 1 >= 0`.

**Complexity:** O(log n + d), where d is the number of duplicates (because the expansion walks over the equal run). **Returns:** index of some matching element, not necessarily the first. The TUI uses `*DebutMoy` for deletion, which is the first duplicate.

### `void RechTab(TabEtu *T)` — lines 103–121

| Lines | Explanation |
|---|---|
| 103 | Signature. |
| 104 | `float cible;`. |
| 105 | Prompt. |
| 106 | `int ok;`. |
| 107 | Do-loop. |
| 108 | `ok = scanf("%f") == 1 && 0 <= cible <= 20`. |
| 109 | On failure print. |
| 110 | Flush. |
| 111 | Repeat. |
| 112 | Initialize `DebutMoy = 0`, `FinMoy = T->taille` (defaults). |
| 113 | `resultat = Dichotomie(...)`. |
| 114 | If found: |
| 115 | Loop from first to last duplicate. |
| 116 | Display each student. |
| 117 | Blank line. |
| 118 | End loop. |
| 119 | Print count `Fin - Debut + 1`. |
| 120 | Else print “Aucun etudiant trouver.” |
| 121 | Closing brace. |

**Complexity:** O(log n + d) search plus O(d) display. Used by classic array menu option 4.

### `void SuppTab(TabEtu *T)` — lines 123–157

| Lines | Explanation |
|---|---|
| 123 | Signature. |
| 125 | `float moyenne;`. |
| 126 | `int debut, fin, compteur = 0;`. |
| 127 | Prompt. |
| 128 | `int ok;`. |
| 129 | Do-loop validate average 0..20. |
| 130–132 | Read/validate; error message. |
| 133 | Repeat. |
| 134 | If `Dichotomie` finds: |
| 135 | `int cible, j = 0;`. |
| 136 | Print “Etudiant trouver”. |
| 137 | Loop first..last duplicate. |
| 138 | Print item number. |
| 139 | Display student. |
| 140 | Increment `compteur`. |
| 141 | Increment `j`. |
| 142 | End loop. |
| 143 | `int ok;` — shadows the outer `ok` (warning only with `-Wshadow`). |
| 144 | Do-loop asking which duplicate to delete. |
| 145–147 | Prompt; validate `1 <= cible <= compteur`; error. |
| 148 | Flush. |
| 149 | Repeat. |
| 150 | Shift elements left starting at `debut + cible - 1`. |
| 151 | Loop body copy. |
| 152 | End loop. |
| 153 | Decrement `taille`. |
| 154 | Else: |
| 155 | Print “Aucun etudiant trouver.” |
| 156 | End if. |
| 157 | Closing brace. |

**Behavior:** displays all students with the requested average, lets the user pick one by ordinal, then removes that element by left-shifting. **Complexity:** O(log n + d + n). **Note:** after deletion the array holes at the end are not cleared; `taille` hides them.

### `void AfchTabUp(TabEtu *T)` — lines 159–165

| Lines | Explanation |
|---|---|
| 159 | Signature. |
| 160 | Print heading. |
| 161 | Loop `0..taille-1`. |
| 162 | Display student. |
| 163 | Blank line. |
| 164 | End loop. |
| 165 | Closing brace. |

**Complexity:** O(n). Since the array is maintained sorted, no sorting is needed. Used by classic array menu option 3.

### `void TopkTab(TabEtu *T)` — lines 166–180

| Lines | Explanation |
|---|---|
| 166 | Signature. |
| 167 | `int k, ok;`. |
| 168 | Do-loop. |
| 169–172 | Prompt k; require `> 0`; error message. |
| 173 | Repeat. |
| 174 | Clamp `k` to `taille`. |
| 175 | Loop from the end downward for `k` elements. |
| 176 | Print rank `taille - i`. |
| 177 | Display student. |
| 178 | Blank line. |
| 179 | End loop. |
| 180 | Closing brace. |

**Complexity:** O(k). Because the array is ascending, the best students are at the end. Used by classic array menu option 5.

### `void AleaTaB(TabEtu *T)` — lines 182–201

| Lines | Explanation |
|---|---|
| 182 | Signature. |
| 183 | `int n;`. |
| 184 | Prompt. |
| 185 | `int ok;`. |
| 186 | Do-loop. |
| 187 | Validate `n > 0`. |
| 188 | Error message says “Numero invalide !” (copy/paste wording). |
| 189 | Flush. |
| 190 | Repeat. |
| 191 | **`T->capacite = n;`** |
| 192 | **`T->taille = n;`** |
| 193 | Loop `i = 0..n-1`. |
| 194 | Generate a student pointer. |
| 195 | If NULL or insertion fails, free and break. |
| 197 | Free temporary student. |
| 198 | End loop. |
| 199 | End function. |

**Major defect:** lines 191–192 set `taille = n` before any students are inserted and set `capacite = n` without reallocating. `E` still has its old allocation (typically 10) or, if `n` is larger, `InserTab` reallocates only when it notices `taille == capacite`. But then `InserTab` starts shifting from index `n-1`, which contains uninitialized memory. The result is a mix of garbage and generated students, and the final `taille` is larger than `n` (typically `2n` when the first insertion triggers growth). Verified behavior with `n = 3`: the display shows 6 rows, 3 of them uninitialized/blank entries (zero on a fresh page in the verification run). The TUI does **not** use this function; its `action_generer` calls `InserTab` directly, so the TUI path is unaffected. Classic array menu option 2 is affected.

**Intended behavior:** generate `n` students and insert each with `InserTab`, leaving `taille` to grow naturally. The two pre-assignments should be removed, and the array should be empty or grown via `InitTab` first.

### `void LibTab(TabEtu *T)` — lines 202–206

| Lines | Explanation |
|---|---|
| 202 | Signature. |
| 203 | `free(T->E)`. |
| 204 | Set pointer NULL. |
| 205 | Reset `taille` and `capacite` to 0. |
| 206 | Closing brace. |

**Complexity:** O(1). Does not free individual students because they are values. Used by classic menu exit, TUI exit, `graph.c` cleanup.

---

### 7.8 `arbre.h`

**Purpose:** BST node type and API.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `ARBRE_H`. |
| 3 | Blank. |
| 4 | `#include "etudiant.h"`. |
| 5 | `#include <stdio.h>`. |
| 6 | `#include <stdlib.h>`. |
| 7 | Blank. |
| 8–11 | Comments: “ABR indexed on general average. Key = sum of 5 notes (integer) = 5 × average. Exact comparison. Equal averages: duplicates go in the RIGHT subtree. Invariant: left < key <= right.” |
| 12–18 | Blank/whitespace lines. |
| 19–24 | `typedef struct NoeudABR { etudiant e; float cle; struct NoeudABR *gauche; struct NoeudABR *droit; } NoeudABR;` |
| 25 | Blank. |
| 26 | Comment “Insère un étudiant.” |
| 27 | `NoeudABR *inserer_abr(NoeudABR *a, etudiant e);` |
| 28–29 | Blank. |
| 30 | `int rechercher_abr(NoeudABR *a, float moyenne);` — comment says boolean 1/0. |
| 31 | Blank. |
| 32 | Comment “Number of students with exactly this average.” |
| 33 | `int compter_abr(NoeudABR *a, float moyenne);` |
| 34 | Blank. |
| 35 | Comment “Displays the k best students (descending traversal stopping after k).” |
| 36 | `void topk_abr(NoeudABR *a, int k);` |
| 37 | Blank. |
| 38 | `NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime);` |
| 39 | Blank. |
| 40 | Comment “ascending average (in-order traversal).” |
| 41 | `void afficher_croissant_abr(NoeudABR *a);` |
| 42 | Blank. |
| 43 | `//` (empty comment). |
| 44 | `int parcours_croissant_abr(NoeudABR *a, etudiant *tab);` |
| 45 | Blank. |
| 46 | Comment “Height (number of levels) and number of students.” |
| 47 | `int hauteur_abr(NoeudABR *a);` |
| 48 | `int taille_abr(NoeudABR *a);` |
| 49 | Blank. |
| 50 | Comment “free tree.” |
| 51 | `void detruit_arbre(NoeudABR *a);` |
| 52 | Blank. |
| 53 | `NoeudABR *construire_abr_equilibre(etudiant *tab, int n);` |
| 54 | Blank. |
| 55 | `#endif`. |

**Stale comment:** lines 8–11 say the key is the **sum** of five notes, an integer equal to five times the average. The implementation stores the **rounded average** in `cle` (`moyenne_etudiant`). The comment is wrong; the code and reports use the average. This is listed in `REPORT_EN.md` §14.1.

**Node size:** `etudiant` 128 bytes + `float` 4 + padding 4 + two pointers 16 = **152 bytes** on x86-64.

**Unused API:** `construire_abr_equilibre` is declared and implemented but never called by the menus, TUI, or graph module.

---

### 7.9 `arbre.c`

**Purpose:** implement the BST with right-side duplicates.

**Includes:** `"arbre.h"` only; the header brings `etudiant.h`, `<stdio.h>`, `<stdlib.h>`.

### `NoeudABR *nouveau_noeud(etudiant e)` — lines 6–18

| Lines | Explanation |
|---|---|
| 6–7 | Signature (non-static, but not declared in the header). |
| 8 | Allocate a node. |
| 9–12 | If allocation failed, print an error. |
| 13 | **Immediately dereference `n`** to copy the student. |
| 14 | Compute and cache `cle = moyenne_etudiant(&e)`. |
| 15 | `gauche = NULL`. |
| 16 | `droit = NULL`. |
| 17 | Return node. |
| 18 | Closing brace. |

**Defect:** on `malloc` failure the function prints and then dereferences NULL. It should `return NULL`; callers would also need to handle NULL. **Not static**, but only used inside `arbre.c`.

### `NoeudABR *inserer_abr(NoeudABR *a, etudiant e)` — lines 21–45

Iterative to avoid stack overflow on degenerate trees.

| Lines | Explanation |
|---|---|
| 21 | Signature; returns new root. |
| 23 | Create the new node. |
| 24 | `parent = NULL`. |
| 25 | `courant = a`. |
| 28 | While current node exists: |
| 29 | Remember current as parent. |
| 30 | If new key < current key: |
| 31 | go left. |
| 32 | Else: |
| 33 | go right (equal keys go right). |
| 34 | End while. |
| 36–37 | If parent is NULL (empty tree), return new node as root. |
| 40 | If new key < parent key: |
| 41 | attach left. |
| 42 | Else: |
| 43 | attach right. |
| 44 | Return original root. |
| 45 | Closing brace. |

**Complexity:** O(h), h = height. **Duplicates:** always right. **Memory:** one node per student. **Note:** no check for `nouveau == NULL`; a failed allocation crashes.

### `int rechercher_abr(NoeudABR *a, float moyenne)` — lines 49–62

| Lines | Explanation |
|---|---|
| 49 | Signature. |
| 51 | `cle = moyenne`. |
| 53 | While node exists. |
| 54 | If `cle == a->cle`, return 1. |
| 56 | If `cle < a->cle`, go left. |
| 58 | Else go right. |
| 60 | End while. |
| 61 | Return 0. |
| 62 | Closing brace. |

**Complexity:** O(h). **Returns:** 1 if at least one student has that average, 0 otherwise. Exact `float` equality.

### `int compter_abr(NoeudABR *a, float moyenne)` — lines 65–80

| Lines | Explanation |
|---|---|
| 65 | Signature. |
| 67 | `cle = moyenne`. |
| 68 | `nb = 0`. |
| 70 | While node exists. |
| 71 | If target < node key: |
| 72 | go left. |
| 73 | Else: |
| 74 | If target == node key: |
| 75 | increment count. |
| 76 | Always go right in this branch. |
| 78 | End while. |
| 79 | Return count. |
| 80 | Closing brace. |

**Correctness:** with duplicates stored on the right, the path that goes right on equality and left when the target is smaller visits every equal key. When the target is greater than a node key, it goes right; equal keys cannot be in that node’s left subtree because equal insertion would have gone right. **Complexity:** O(h + d) along the search path, not O(n). Used by classic tree menu and TUI count dialog.

### `NoeudABR *minimum_abr(NoeudABR *racine)` — lines 81–86

| Lines | Explanation |
|---|---|
| 81 | Signature. |
| 83 | While there is a left child, move left. |
| 85 | Return leftmost node. |
| 86 | Closing brace. |

**Assumes non-NULL.** Used by deletion to find the in-order successor.

### `static NoeudABR *supprimer_cle(NoeudABR *a, float cle, int *supprime)` — lines 88–121

| Lines | Explanation |
|---|---|
| 88 | Signature; recursive helper. |
| 90–91 | Empty subtree → NULL. |
| 93 | If target < node key: |
| 94 | recurse left and reattach. |
| 95 | Else if target > node key: |
| 96 | recurse right and reattach. |
| 97 | Else (found): |
| 98 | Set `*supprime = 1`. |
| 100 | Case 0: leaf. |
| 101 | free node. |
| 102 | return NULL. |
| 103 | End leaf case. |
| 104 | Case 1: no left child. |
| 105 | save right child. |
| 106 | free node. |
| 107 | return right child. |
| 108 | End case. |
| 109 | Case 2: no right child. |
| 110 | save left child. |
| 111 | free node. |
| 112 | return left child. |
| 113 | End case. |
| 114 | Two children: find successor = minimum of right subtree. |
| 115 | `inutile = 0` dummy flag for the recursive deletion. |
| 116 | Copy successor student into current node. |
| 117 | Copy successor key. |
| 118 | Recursively delete the successor from the right subtree. |
| 119 | End found branch. |
| 120 | Return current node. |
| 121 | Closing brace. |

**Behavior:** deletes exactly one node with the requested key. With two children it copies the successor’s payload into the current node and deletes the successor node. `*supprime` is set as soon as any equal node is found; the dummy flag prevents the nested call from affecting the caller’s flag. **Complexity:** O(h). **Recursion:** follows tree height.

### `NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime)` — lines 123–127

| Lines | Explanation |
|---|---|
| 123 | Signature. |
| 125 | Initialize `*supprime = 0`. |
| 126 | Delegate to recursive helper. |
| 127 | Closing brace. |

**Used by:** classic tree menu, TUI `action_supprimer`, `graph.c` deletion measurement.

### `void afficher_croissant_abr(NoeudABR *a)` — lines 130–137

| Lines | Explanation |
|---|---|
| 130 | Signature. |
| 132–133 | Empty → return. |
| 134 | Recurse left. |
| 135 | Print node student. |
| 136 | Recurse right. |
| 137 | Closing brace. |

In-order traversal; ascending. O(n). Used by classic tree menu.

### `int parcours_croissant_abr(NoeudABR *a, etudiant *tab)` — lines 139–150

| Lines | Explanation |
|---|---|
| 139 | Signature. |
| 141 | `int n;`. |
| 143–144 | Empty → 0. |
| 145 | `n =` count of left subtree. |
| 146 | Store current student at `tab[n]`. |
| 147 | `n++`. |
| 148 | Add right-subtree count, writing into `tab + n`. |
| 149 | Return total. |
| 150 | Closing brace. |

**Contract:** caller supplies an array of at least `taille_abr(a)` students. **Complexity:** O(n). Used by TUI `vue_construire` and `graph.c`? Only TUI view construction; the graph module does not use it.

### `static void topk_rec(NoeudABR *a, int k, int *compte)` — lines 153–163

| Lines | Explanation |
|---|---|
| 153 | Signature. |
| 155–156 | Stop if NULL or already `k` printed. |
| 157 | Recurse right first (larger keys). |
| 158 | If fewer than k printed: |
| 159 | print current student. |
| 160 | increment count. |
| 161 | End if. |
| 162 | Recurse left. |
| 163 | Closing brace. |

Reverse in-order traversal. **Complexity:** O(h + k) in the best case, but it may traverse part of the left side; the report states O(h + k) approximately. Stops after k students. **Recursion:** follows height.

### `void topk_abr(NoeudABR *a, int k)` — lines 165–170

| Lines | Explanation |
|---|---|
| 165 | Signature. |
| 167 | `compte = 0`. |
| 169 | Call recursive helper. |
| 170 | Closing brace. |

**Note:** there is no early return for `k <= 0`, but `topk_rec` checks `*compte >= k` only after entering; with `k = 0`, the first call still recurses right until it hits NULL, then prints nothing. The classic/TUI callers validate `k > 0`. **Complexity:** O(h + k).

### `int hauteur_abr(NoeudABR *a)` — lines 173–182

| Lines | Explanation |
|---|---|
| 173 | Signature. |
| 175 | `hg, hd`. |
| 177–178 | Empty → 0. |
| 179 | Left height. |
| 180 | Right height. |
| 181 | Return 1 + max(left, right). |
| 182 | Closing brace. |

**Levels:** empty 0, leaf 1. **Complexity:** O(n) because it visits every node (it computes both heights without memoization). **Recursion:** follows height.

### `int taille_abr(NoeudABR *a)` — lines 184–189

| Lines | Explanation |
|---|---|
| 184 | Signature. |
| 186–187 | Empty → 0. |
| 188 | Return 1 + left size + right size. |
| 189 | Closing brace. |

**Complexity:** O(n). **Recursion:** follows height. **Used by:** TUI header and stats, `vue_construire`, graph? Not graph. `total_etudiants` calls it every frame in the TUI.

### `void detruit_arbre(NoeudABR *a)` — lines 192–199

| Lines | Explanation |
|---|---|
| 192 | Signature. |
| 194–195 | Empty → return. |
| 196 | Destroy left. |
| 197 | Destroy right. |
| 198 | Free node. |
| 199 | Closing brace. |

Post-order free. O(n). **Recursion:** follows height; a degenerate tree can overflow.

### `NoeudABR *equilibre_rec(NoeudABR *racine, etudiant *tab, int debut, int fin)` — lines 202–213

| Lines | Explanation |
|---|---|
| 202 | Signature; recursive builder. |
| 204 | `milieu`. |
| 206–207 | If `debut > fin`, return current root. |
| 208 | `milieu = (debut + fin) / 2`. |
| 209 | Insert median student into the tree. |
| 210 | Recurse on left half. |
| 211 | Recurse on right half. |
| 212 | Return root. |
| 213 | Closing brace. |

**Intent:** build a balanced tree from a sorted `etudiant` array by repeatedly inserting the median. **Complexity:** O(n log n) because each insertion is O(log n) in the balanced construction; duplicates can still create chains. **Not used anywhere.**

### `NoeudABR *construire_abr_equilibre(etudiant *tab, int n)` — lines 215–218

| Lines | Explanation |
|---|---|
| 215 | Signature. |
| 217 | Call builder with range `0..n-1` and NULL root. |
| 218 | Closing brace. |

**Not used** by either interface or by `graph.c`; it is a public utility left for experimentation. `tab` must be sorted ascending by key for the result to be balanced.

---

### 7.10 `graph.h`

**Purpose:** declare the measurement entry point and the maximum dataset size.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `GRAPH_H`. |
| 3 | Blank. |
| 4 | Comment “Maximum size accepted for the graph dataset.” |
| 5 | `#define MAX_ETUDIANTS 1000000` |
| 6 | Blank. |
| 7–14 | Block comment describing `afficher_graphes`: measures insertion/search/deletion for the three structures over sampled sizes from 0 to n, prints a comparative summary, writes `mesures.dat` and `mesures.gp`, expects the user to run gnuplot. |
| 15 | `void afficher_graphes(int n);` |
| 16 | Blank. |
| 17 | `#endif`. |

**Contract:**

- `n` is the maximum number of students.
- Values `<= 0` produce “Taille invalide.”
- Values `> MAX_ETUDIANTS` are clamped to 1,000,000.
- Files are written in the current working directory.
- The function prints to stdout; the TUI redirects stdout while calling it.

---

### 7.11 `graph.c`

**Purpose:** benchmark the three structures on one shared dataset, print a terminal comparison, and export data + a gnuplot script.

### Includes and constants

| Lines | Explanation |
|---|---|
| 1–5 | `<stdio.h>`, `<stdlib.h>`, `<stdbool.h>`, `<string.h>`, `<time.h>` — I/O, allocation, bool, string, `clock()`. |
| 7–11 | Project headers: `etudiant.h`, `liste.h`, `tableau.h`, `arbre.h`, `graph.h`. |
| 13 | `#define NB_STRUCTURES 3` |
| 15–16 | Comment + `#define NB_POINTS 50` — number of sampled sizes when n is large. |
| 18–19 | Comment + `#define SEUIL_TOUS_LES_N 200` — below/equal this, measure every n. |
| 21 | `#define FICHIER_DONNEES "mesures.dat"` |
| 22 | `#define FICHIER_SCRIPT "mesures.gp"` |
| 23 | `#define FICHIER_IMAGE "comparaison.png"` |
| 25 | `static const char *NOMS_STRUCTURES[3] = {"Liste", "Tableau", "Arbre"};` |

### Types

| Lines | Explanation |
|---|---|
| 27–33 | `typedef struct { double insertion; double recherche; double suppression; double memoire; } Mesures;` — per-structure result at one n. Times are milliseconds per operation; memory is KiB. |
| 35–38 | `typedef struct { int n; Mesures m[3]; } PointMesure;` — one sampled row. |
| 40–44 | `typedef struct { etudiant *e; float moy; } RefEtu;` — pointer + cached average, used to sort the shared dataset without moving students. |

### Forward declarations — lines 46–64

All helpers are `static`. The prototypes list:

- `comparer_ref` — qsort comparator on `RefEtu.moy`.
- `generer_jeu` — allocate n random students.
- `melanger_indices` — Fisher-Yates permutation.
- `construire_tailles` — choose which n values to measure.
- `repetitions` — how many operations per timing point.
- `ecoule_ms` — CPU milliseconds since a `clock_t`.
- `construire_liste_rapide` — build a list in O(n) by head insertion (untimed setup).
- `construire_tableau_trie` — build a sorted array via qsort + inserts.
- `copier_tableau` — clone with extra capacity.
- `construire_arbre` — build a BST.
- `supprimer_tableau` — non-interactive deletion used for timing.
- `mesurer_point` — measure all three structures at one n.
- `afficher_barres` — horizontal ASCII bar chart.
- `afficher_resume` — terminal summary at the last point.
- `ecrire_donnees`, `ecrire_script`, `ecrire_fichiers_gnuplot` — output.

### `static int comparer_ref(const void *a, const void *b)` — lines 66–77

| Lines | Explanation |
|---|---|
| 66 | Signature for `qsort`. |
| 67–68 | Cast to `const RefEtu *`. |
| 70–72 | If `ra->moy < rb->moy`, return -1. |
| 73–75 | If greater, return 1. |
| 76 | Equal → 0. |
| 77 | Closing brace. |

Ascending by average. `qsort` is not stable, but only the averages matter for the subsequent insertion pass.

### `static etudiant *generer_jeu(int n)` — lines 80–101

| Lines | Explanation |
|---|---|
| 80 | Signature. |
| 81 | Output array. |
| 82 | Index. |
| 84–86 | `n <= 0` → NULL. |
| 87 | Allocate `n` students. |
| 88–90 | Allocation failure → NULL. |
| 91 | For each i: |
| 92 | Generate a random student. |
| 93–96 | On failure, free the array and return NULL. |
| 97 | Copy the student value into the array. |
| 98 | Free the temporary. |
| 99 | End loop. |
| 100 | Return array. |
| 101 | Closing brace. |

**Shared dataset:** every structure is measured with the same `jeu` array, which makes comparisons fair. O(n).

### `static int *melanger_indices(int n)` — lines 104–121

| Lines | Explanation |
|---|---|
| 104 | Signature. |
| 105 | Allocate permutation. |
| 106 | Index. |
| 108–110 | Allocation failure → NULL. |
| 111–113 | Initialize `ordre[i] = i`. |
| 114 | Loop from `n-1` down to 1. |
| 115 | Pick random `j` in `0..i`. |
| 116–118 | Swap `ordre[i]` and `ordre[j]`. |
| 119 | End loop. |
| 120 | Return permutation. |
| 121 | Closing brace. |

**Purpose:** search and delete requests use a random order instead of always hitting the same cache-friendly sequence. O(n).

### `static int *construire_tailles(int n_max, int *nb)` — lines 128–153

| Lines | Explanation |
|---|---|
| 128 | Signature; outputs count via `nb`. |
| 129 | Output array. |
| 130 | Index. |
| 132–142 | If `n_max <= 200`: set `*nb = n_max + 1`, allocate, fill `tailles[i] = i` for `0..n_max`, return. |
| 144 | Otherwise `*nb = 50`. |
| 145–148 | Allocate; on failure return NULL. |
| 149–151 | For `i = 0..49`: `tailles[i] = (int)((long long)i * n_max / 49)` — evenly spaced, includes 0 and n_max. |
| 152 | Return. |
| 153 | Closing brace. |

**Sampling policy:** exhaustive up to 200; 50 points above. This keeps runtime bounded for n up to one million. O(nb).

### `static int repetitions(int n)` — lines 156–170

| Lines | Explanation |
|---|---|
| 156 | Signature. |
| 157–159 | `n < 100` → 1000 repetitions. |
| 160–162 | `n < 1000` → 200. |
| 163–165 | `n < 10000` → 50. |
| 166–168 | `n < 100000` → 10. |
| 169 | Otherwise → 3. |
| 170 | Closing brace. |

**Why:** small datasets finish too quickly to time reliably; large datasets would take too long if repeated often. These are heuristics, not statistically rigorous.

### `static double ecoule_ms(clock_t debut)` — lines 173–175

| Lines | Explanation |
|---|---|
| 173 | Signature. |
| 174 | `return (double)(clock() - debut) * 1000.0 / CLOCKS_PER_SEC;` — CPU time in milliseconds. |
| 175 | Closing brace. |

**Note:** `clock()` measures CPU time, not wall-clock time. On POSIX it typically includes user+system CPU of the process; it is not a high-resolution timer.

### `static liste *construire_liste_rapide(etudiant *jeu, int n)` — lines 182–203

| Lines | Explanation |
|---|---|
| 182 | Signature. |
| 183 | `l = NULL`. |
| 184 | Index. |
| 186 | For each student: |
| 187 | Allocate a copy of the student. |
| 188 | Node pointer. |
| 190–192 | Copy allocation failure → break. |
| 193 | Copy the student value. |
| 194 | Create a node pointing to the copy. |
| 195–198 | Node allocation failure → free copy and break. |
| 199 | Prepend node: `noeud->suivant = l`. |
| 200 | Update head. |
| 201 | End loop. |
| 202 | Return list. |
| 203 | Closing brace. |

**Why not `ajouter_liste`:** tail insertion is O(n) per element, which would dominate setup. Head insertion is O(1), and insertion order is irrelevant for the measurements. This setup is **not timed**. The resulting list has the students in reverse order.

### `static TabEtu construire_tableau_trie(etudiant *jeu, int n)` — lines 206–233

| Lines | Explanation |
|---|---|
| 206 | Signature. |
| 207 | Initialize empty `TabEtu {NULL, 0, 0}`. |
| 208 | `RefEtu *refs`. |
| 209 | Index. |
| 211–213 | `n <= 0` → return empty. |
| 214 | Allocate n refs. |
| 215–217 | Failure → return empty. |
| 218–221 | For each student, store pointer and compute average. |
| 222 | `qsort` refs ascending by average. |
| 224 | `InitTab(&t, n)`. |
| 225–229 | Insert each sorted student with `InserTab`; since input is ascending, each insert lands at the end, so the total is O(n) shifts (plus potential growth if capacity exactly n, no growth needed). |
| 231 | Free refs. |
| 232 | Return table. |
| 233 | Closing brace. |

**Why qsort first:** inserting n random students one by one would be O(n²). Sorting refs first is O(n log n), then appending is O(n).

### `static TabEtu copier_tableau(const TabEtu *src, int extra)` — lines 236–251

| Lines | Explanation |
|---|---|
| 236 | Signature. |
| 237 | Empty result. |
| 238 | `capacite = src->taille + extra`. |
| 240–242 | At least 1. |
| 243–245 | `InitTab`; failure returns empty. |
| 246–248 | `memcpy` the valid elements. |
| 249 | Set `taille`. |
| 250 | Return copy. |
| 251 | Closing brace. |

**Used for:** insertion timing (extra = reps) and deletion timing (extra = 0), so the base table stays untouched across measurements.

### `static NoeudABR *construire_arbre(etudiant *jeu, int n)` — lines 254–262

| Lines | Explanation |
|---|---|
| 254 | Signature. |
| 255 | `a = NULL`. |
| 256 | Index. |
| 258–260 | Insert each student in the original `jeu` order. |
| 261 | Return root. |
| 262 | Closing brace. |

`jeu` is random, so the tree is a random BST over a small key space. Duplicate keys form right chains. O(n h).

### `static void supprimer_tableau(TabEtu *t, float moy)` — lines 265–278

| Lines | Explanation |
|---|---|
| 265 | Signature. |
| 266 | `debut = 0`. |
| 267 | `fin = 0`. |
| 268 | `idx = Dichotomie(...)`. |
| 269 | Index. |
| 271–273 | Not found → return. |
| 274 | Shift elements left from `idx`. |
| 275 | Loop body. |
| 276 | End loop. |
| 277 | Decrement `taille`. |
| 278 | Closing brace. |

**Non-interactive duplicate** of `SuppTab`’s deletion step because `SuppTab` prompts the user. It deletes the element at `idx` (the midpoint returned by binary search), not necessarily the first duplicate. Still valid: removing any one duplicate preserves sorted order. O(n) per deletion.

### `static void mesurer_point(etudiant *jeu, const int *ordre, int n, int n_max, Mesures res[NB_STRUCTURES])` — lines 284–447

This is the heart of the benchmark. It fills `res[0]` (list), `res[1]` (array), `res[2]` (tree).

**Initialization and parameters — lines 284–304**

| Lines | Explanation |
|---|---|
| 284–285 | Signature. |
| 286–290 | Local reps, del_reps, cand, i, r. |
| 292–297 | Zero all four metrics for all three structures. |
| 298–300 | `n <= 0` → return (all zeros). |
| 302 | `reps = repetitions(n)`. |
| 303 | `del_reps = min(reps, n)` — cannot delete more distinct elements than n. |
| 304 | `cand = (n < n_max) ? n : n - 1` — index used to pick insertion candidates from `jeu`; uses an unseen student when possible. |

**List insertion — lines 306–327**

| Lines | Explanation |
|---|---|
| 306 | Section comment. |
| 309–310 | Build a list of n students (untimed). |
| 312 | If successful: |
| 313 | Start clock. |
| 315–323 | For each repetition, allocate a copy of `jeu[(cand + r) % n_max]` and append it with `ajouter_liste`. |
| 324 | `res[0].insertion = elapsed / reps`. |
| 325 | Destroy the list. |
| 326–327 | Close blocks. |

Because `ajouter_liste` walks to the tail, each insertion is O(n). This intentionally measures the real list insertion cost. If a copy allocation fails, the loop breaks but the division still uses `reps` (underestimates time). `% n_max` keeps the index in range.

**List search and deletion — lines 329–350**

| Lines | Explanation |
|---|---|
| 330–331 | Build a fresh list of n. |
| 333 | If successful: |
| 334 | Start clock. |
| 336–339 | For each rep, pick `idx = ordre[r % n]`, compute that student’s average, call `etudiant_existe_l`. |
| 340 | Store average search time per rep. |
| 342 | Restart clock for deletion. |
| 343–346 | For each `del_reps`, pick an index from `ordre` and call `supprimer_etudiant`. Each deletes the first matching average (possibly a different student with the same key). |
| 347 | Store average deletion time per `del_reps`. |
| 348 | Destroy the list. |
| 349–350 | Close blocks. |

Search uses the shuffled order; deletion uses the same permutation but only the first `del_reps` entries. If a requested average was already deleted, `supprimer_etudiant` scans and returns unchanged; still a valid operation cost sample.

**Array — lines 352–401**

| Lines | Explanation |
|---|---|
| 354–355 | Build a sorted base table of n. |
| 357 | If allocation succeeded: |
| 358 | `TabEtu t`. |
| 360–361 | Copy base with `reps` extra slots. |
| 362 | If copy succeeded: |
| 363 | Start clock. |
| 365–367 | Insert `reps` new students (`jeu[(cand+r)%n_max]`). |
| 368 | Store insertion time. |
| 369 | Free the copy. |
| 372–384 | **Search:** start clock; for each rep, binary-search the average of `jeu[ordre[r % n]]`; store time. `Debut`/`fin` are reused. |
| 386–397 | **Deletion:** copy base with no extra capacity; for each `del_reps`, binary-search and shift-delete; store time; free. |
| 399 | Free base. |
| 400–401 | Close blocks. |

Note that `Dichotomie` has the out-of-bounds duplicate-expansion bug described earlier, so the array search benchmark includes that behavior (and possible UB).

**Tree insertion — lines 403–418**

| Lines | Explanation |
|---|---|
| 405–407 | Build a BST of n. |
| 409 | If non-empty: |
| 410 | Start clock. |
| 412–414 | Insert `reps` additional students. |
| 415 | Store insertion time. |
| 416 | Destroy tree. |
| 417–418 | Close blocks. |

**Tree search and deletion — lines 420–442**

| Lines | Explanation |
|---|---|
| 421–422 | Build a fresh tree. |
| 424 | If non-empty: |
| 425 | Start clock. |
| 426 | `supprime = 0`. |
| 428–431 | For each rep, search the average of a student selected by `ordre`. |
| 432 | Store search time. |
| 434 | Restart clock. |
| 435–438 | Delete `del_reps` selected averages; `supprime` reused. |
| 439 | Store deletion time. |
| 440 | Destroy tree. |
| 441–442 | Close blocks. |

**Memory estimates — lines 444–446**

```c
res[0].memoire = n * (sizeof(liste) + sizeof(etudiant)) / 1024.0;  /* list node + student */
res[1].memoire = n * sizeof(etudiant) / 1024.0;                    /* array values */
res[2].memoire = n * sizeof(NoeudABR) / 1024.0;                    /* tree nodes */
```

These are **theoretical** and ignore allocator overhead, array spare capacity (doubling), and the fact that the list also has a separate pointer per student. They are still useful for relative comparison. Units are KiB.

### `static void afficher_barres(const char *titre, const char *unite, const double valeurs[NB_STRUCTURES])` — lines 450–487

| Lines | Explanation |
|---|---|
| 450–451 | Signature. |
| 452 | `max = 0`. |
| 453–454 | Loop indices. |
| 456–460 | Find the largest value. |
| 462 | Print title. |
| 463 | Print separator. |
| 464 | For each structure: |
| 465 | `largeur = 0`. |
| 467–469 | If max > 0, scale to 40 columns with rounding. |
| 470–475 | Clamp to 0..40. |
| 477 | Print padded structure name. |
| 478–480 | Print `#` bar. |
| 481–483 | Pad remaining columns with spaces. |
| 484 | Print value with 6 decimals and unit. |
| 485 | End loop. |
| 486 | Print separator. |
| 487 | Closing brace. |

Used only by the terminal summary; the gnuplot curves are the “real” graph.

### `static void afficher_resume(int n_max, int nb, const PointMesure *pts)` — lines 490–518

| Lines | Explanation |
|---|---|
| 490–491 | Signature. |
| 491 | Last point pointer. |
| 492 | Temporary values array. |
| 493 | Index. |
| 495 | Print number of points and max n. |
| 496–497 | Print “average time per operation at the last point.” |
| 499–502 | Copy list/table/tree insertion at last point into `valeurs`, draw bar chart. |
| 504–507 | Same for search. |
| 509–512 | Same for deletion. |
| 514–517 | Same for memory. |
| 518 | Closing brace. |

**Note:** the terminal summary only shows the **last** measured point (largest n), not all 50 points. The full data is in `mesures.dat`.

### `static int ecrire_donnees(int n_max, const PointMesure *pts, int nb)` — lines 521–553

| Lines | Explanation |
|---|---|
| 521 | Signature; 1 on success. |
| 522 | Open `mesures.dat` for writing. |
| 523 | Index. |
| 525–527 | Failure → 0. |
| 528 | Comment header with max n. |
| 529–532 | Column-name header: n, list/table/tree insertion, search, deletion, memory. |
| 533–534 | Unit comment: ms per operation, KiB. |
| 535–551 | For each point, print 13 values: `%d` n, nine `%.9f` times, three `%.3f` memories. |
| 552 | Return `fclose(f) == 0`. |
| 553 | Closing brace. |

**Data format:** whitespace-separated; `#` comments; gnuplot reads it directly.

### `static int ecrire_script(int n_max)` — lines 556–600

| Lines | Explanation |
|---|---|
| 556 | Signature. |
| 557–560 | Titles for the four subplots. |
| 561 | Units: ms, ms, ms, KiB. |
| 562–567 | Column mapping: insertion 2/3/4, search 5/6/7, deletion 8/9/10, memory 11/12/13. |
| 568 | Colors: blue `#4e79a7`, orange `#f28e2b`, green `#59a14f`. |
| 569 | Open `mesures.gp`. |
| 570 | Index. |
| 572–574 | Failure → 0. |
| 575 | Comment. |
| 576 | PNG cairo terminal 1200×900, enhanced text. |
| 577 | Output file `comparaison.png`. |
| 578 | Whitespace separator. |
| 579 | Legend top left. |
| 580 | Grid. |
| 581 | X label. |
| 582–584 | `set multiplot layout 2,2` with title including max n. |
| 585 | For each of four subplots: |
| 586 | Set title. |
| 587 | Set y label/unit. |
| 588–590 | Plot `mesures.dat` column 1 vs first structure column, with lines, linewidth 2, color, title “Liste”, line continuation. |
| 591–593 | Second structure “Tableau”. |
| 594–596 | Third structure “Arbre”. |
| 597 | End loop. |
| 598 | `unset multiplot`. |
| 599 | Return close status. |
| 600 | Closing brace. |

The script uses `''` to mean “the previous data file” in gnuplot. `pngcairo` is assumed; if unavailable, gnuplot fails.

### `static int ecrire_fichiers_gnuplot(int n_max, const PointMesure *pts, int nb)` — lines 603–608

| Lines | Explanation |
|---|---|
| 603 | Signature. |
| 604–606 | Write data; if it fails, return 0 without writing the script. |
| 607 | Write script and return its status. |
| 608 | Closing brace. |

### `void afficher_graphes(int n)` — lines 610–686

| Lines | Explanation |
|---|---|
| 610 | Signature. |
| 611–616 | Local pointers/indices: dataset, permutation, sizes, count, points, i. |
| 618–621 | `n <= 0` → print invalid and return. |
| 622–624 | `n > MAX_ETUDIANTS` → clamp. |
| 626–630 | Generate shared dataset; failure → message and return. |
| 632–637 | Build permutation; failure → free dataset, message, return. |
| 639–645 | Build sample sizes; failure → clean up, message, return. |
| 647–654 | Allocate points array; failure → clean up, message, return. |
| 656–657 | Print progress line and flush. |
| 659–666 | For each sample: set `pts[i].n`; call `mesurer_point`; every 5th point (or the last) print a dot and flush. |
| 667 | Newline after progress. |
| 669 | Print terminal summary. |
| 671–676 | On successful file write, print paths and the gnuplot command. |
| 677–680 | Otherwise print failure message. |
| 682–685 | Free points, sizes, permutation, dataset. |
| 686 | Closing brace. |

**Runtime:** exhaustive points up to 200 plus O(n²) list operations can be slow, especially near 1,000,000. The classic menu warns above 100,000; the TUI also warns in its comparison panel. The TUI suppresses stdout during this function and then displays the last line of `mesures.dat`.

---

### 7.12 `menu.h`

**Purpose:** classic console menu API.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `MENU_H`. |
| 3 | Blank. |
| 4 | Comment: clears terminal and moves cursor to top-left. |
| 5 | `void clear_screen(void);` |
| 6 | Blank. |
| 7 | Comment: displays main menu and returns choice. |
| 8 | `int menu(void);` |
| 9 | Blank. |
| 10 | Comment: runs the main menu loop until quit. |
| 11 | `void lancer_menu(void);` |
| 12 | Blank. |
| 13 | `#endif`. |

Only three symbols are public. All submenu helpers and input helpers are `static` in `menu.c`.

---

### 7.13 `menu.c`

**Purpose:** the classic numbered console interface: one main menu, three structure submenus, a theoretical/measured comparison screen, and input helpers.

**Includes:**

| Lines | Header | Why |
|---|---|---|
| 1–4 | `<stdio.h>`, `<stdlib.h>`, `<stdbool.h>`, `<time.h>` | I/O, malloc, bool, `srand`/`time` |
| 6–9 | `etudiant.h`, `liste.h`, `tableau.h`, `arbre.h` | Data structures |
| 10–11 | `menu.h`, `graph.h` | Own API and measurements |

**Constant:** `#define CAPACITE_INITIALE 10` — initial array capacity for the classic array submenu.

**Static forward declarations — lines 21–28:** `lire_entier`, `lire_moyenne`, `attendre_entree`, `saisir_etudiant`, `menu_liste`, `menu_tableau`, `menu_arbre`, `comparer_approches`.

### `void clear_screen(void)` — lines 16–18

| Lines | Explanation |
|---|---|
| 16 | Signature. |
| 17 | Print `\033[2J\033[H` — erase display, home cursor. |
| 18 | Closing brace. |

**Note:** emits ANSI escapes even when stdout is redirected, so captured output contains control sequences. It does not flush explicitly, but `stdout` is line-buffered on terminals and fully buffered on pipes; the subsequent `printf`s will eventually flush.

### `static int lire_entier(const char *invite)` — lines 31–41

| Lines | Explanation |
|---|---|
| 31 | Signature. |
| 32 | `int valeur;`. |
| 34 | Print prompt. |
| 35 | While `scanf("%d")` fails: |
| 36 | Flush the bad line. |
| 37 | Print retry prompt. |
| 38 | End while. |
| 39 | Flush after successful read (removes rest of line). |
| 40 | Return value. |
| 41 | Closing brace. |

**Note:** `vider()` from `tableau.c` exits on EOF, so piped input must be complete.

### `static float lire_moyenne(const char *invite)` — lines 44–57

| Lines | Explanation |
|---|---|
| 44 | Signature. |
| 45 | `float valeur;`. |
| 46 | `int ok;`. |
| 48 | Do-loop. |
| 49 | Print prompt. |
| 50 | Read float and validate `0 <= valeur <= 20`. |
| 51–53 | On failure print “Moyenne invalide (0 a 20) !”. |
| 54 | Flush. |
| 55 | Repeat. |
| 56 | Return validated value. |
| 57 | Closing brace. |

### `static void attendre_entree(void)` — lines 60–68

| Lines | Explanation |
|---|---|
| 60 | Signature. |
| 61 | `int c;`. |
| 63 | Print pause prompt. |
| 64 | Flush stdout so the prompt appears. |
| 65–67 | Consume characters until newline or EOF. |
| 68 | Closing brace. |

**Purpose:** let the user read output before the screen is cleared. With redirected input, the next character in the stream is consumed as the “Enter” press; test scripts insert blank lines accordingly.

### `static void saisir_etudiant(etudiant *e)` — lines 71–115

Full manual student entry for the classic menu.

| Lines | Explanation |
|---|---|
| 71 | Signature. |
| 72 | `char s`. |
| 73 | `int ok`. |
| 74 | `int i`. |
| 76 | Print header. |
| 77–79 | Prompt/read last name (`%49[^\n]`), flush. |
| 81–83 | Prompt/read first name, flush. |
| 85–92 | Age loop: require `scanf("%d") == 1 && age > 0`; flush; retry. |
| 94–101 | Sex loop: read one char; require `M` or `F`; flush; retry. |
| 102 | Store sex. |
| 104–114 | Five grade loops: require float in `[0,20]`; flush; retry. |
| 115 | Closing brace. |

**Differences from TUI:** accepts any positive age (TUI 1–120); names limited to 49 bytes; no cross-field form validation. Duplicates are allowed.

### `int menu(void)` — lines 118–130

| Lines | Explanation |
|---|---|
| 118 | Signature. |
| 119 | Clear screen. |
| 120–122 | Print title banner. |
| 123–127 | Print five options. |
| 128 | Print separator. |
| 129 | Read integer choice and return it. |
| 130 | Closing brace. |

Options: 1 list, 2 sorted array, 3 BST, 4 compare, 5 quit.

### `static void menu_liste(void)` — lines 133–221

| Lines | Explanation |
|---|---|
| 133–135 | Signature; local `liste *l = NULL`, `int choix`. |
| 137 | Clear screen. |
| 138 | Do-loop. |
| 139–146 | Print 7 options. |
| 148 | Read choice. |
| 149 | Switch. |
| 150–160 | **Case 1:** allocate `etudiant`, on failure print; else `saisir_etudiant`, `ajouter_liste`, print success. |
| 161–170 | **Case 2:** read n; if > 0 call `generer_liste_etudiant` and print count; else invalid. |
| 171–177 | **Case 3:** if empty print message; else `afficher_liste_trie`. |
| 178–187 | **Case 4:** read average; `nombre_moyenne`; print count or none. |
| 188–196 | **Case 5:** read k; if > 0 `afficher_k_meilleur_etudiant`; else invalid. |
| 197–206 | **Case 6:** read average; if count 0 print none; else `supprimer_etudiant` and print success. |
| 207–208 | **Case 7:** break out of switch (return to main menu). |
| 209–211 | Default: invalid choice. |
| 214–217 | If not exiting, pause and clear screen. |
| 218 | Repeat while choice != 7. |
| 220 | Destroy the list (frees students and nodes). |
| 221 | Closing brace. |

**Important:** case 6 only checks that at least one student has the average; `supprimer_etudiant` removes the first one. `afficher_k_meilleur_etudiant` permutes the list descending. Generation is O(n²).

### `static void menu_tableau(void)` — lines 224–277

| Lines | Explanation |
|---|---|
| 224–227 | Signature; local `TabEtu t`, `choix`. |
| 228–230 | `InitTab(&t, 10)`; on failure return. |
| 232 | Clear screen. |
| 233 | Do-loop. |
| 234–242 | Print 7 options. |
| 243 | Read choice. |
| 244 | Switch. |
| 245–247 | 1 → `AjoutTab` (interactive). |
| 248–250 | 2 → `AleaTaB` (**defective**, see below). |
| 251–253 | 3 → `AfchTabUp`. |
| 254–256 | 4 → `RechTab`. |
| 257–259 | 5 → `TopkTab`. |
| 260–262 | 6 → `SuppTab`. |
| 263–264 | 7 → exit. |
| 265–268 | Default invalid. |
| 270–273 | Pause/clear unless exiting. |
| 274 | Repeat. |
| 276 | `LibTab`. |
| 277 | Closing brace. |

**Defect:** option 2 calls `AleaTaB`, which corrupts `taille`/`capacite` as described in §7.7. This is the only caller of `AleaTaB` in the repository.

### `static void menu_arbre(void)` — lines 280–384

| Lines | Explanation |
|---|---|
| 280–283 | Signature; local root `a = NULL`, choice. |
| 284 | Clear screen. |
| 285 | Do-loop. |
| 286–295 | Print 9 options. |
| 297 | Read choice. |
| 298 | Switch. |
| 299–305 | 1 → read student value, `inserer_abr`, print success. |
| 306–324 | 2 → read n; loop generate/insert; stops on allocation failure; prints actual count `i`. |
| 325–331 | 3 → if empty message; else in-order display. |
| 332–340 | 4 → read average; `rechercher_abr`; print presence. |
| 341–345 | 5 → read average; `compter_abr`; print count. |
| 346–354 | 6 → read k; if > 0 `topk_abr`; else invalid. |
| 355–365 | 7 → read average; `supprimer_abr` with flag; print deleted/not found. |
| 366–369 | 8 → print height and size. |
| 370–371 | 9 → exit. |
| 372–374 | Default invalid. |
| 377–380 | Pause/clear unless exiting. |
| 381 | Repeat. |
| 383 | Destroy tree. |
| 384 | Closing brace. |

**Note:** case 2 does not use `generer_liste_etudiant`; it inserts generated values directly, freeing the temporary pointer after each insert. The tree owns a copy of the student value.

### `static void comparer_approches(void)` — lines 387–431

| Lines | Explanation |
|---|---|
| 387–388 | Signature; local n. |
| 390 | Clear screen. |
| 391–401 | Print theoretical complexity table. |
| 402–408 | Print explanatory notes. |
| 409 | Wait for Enter. |
| 411 | Clear screen. |
| 412–419 | Build prompt with `snprintf` using `MAX_ETUDIANTS`; read n. |
| 420–424 | Validate `1 <= n <= MAX_ETUDIANTS`; on failure message, wait, return. |
| 425–427 | Warn if n > 100,000. |
| 429 | `afficher_graphes(n)`. |
| 430 | Wait for Enter. |
| 431 | Closing brace. |

The theoretical table matches the one in the TUI comparison screen.

### `void lancer_menu(void)` — lines 434–462

| Lines | Explanation |
|---|---|
| 434 | Signature. |
| 435 | `int choix`. |
| 437 | Seed `rand` with current time. |
| 439 | Do-loop. |
| 440 | `choix = menu()`. |
| 441 | Switch. |
| 442–444 | 1 → `menu_liste`. |
| 445–447 | 2 → `menu_tableau`. |
| 448–450 | 3 → `menu_arbre`. |
| 451–453 | 4 → `comparer_approches`. |
| 454–456 | 5 → print goodbye. |
| 457–459 | Default invalid. |
| 460 | End switch. |
| 461 | Repeat while choice != 5. |
| 462 | Closing brace. |

**Seeding:** `srand((unsigned)time(NULL))` means the classic and TUI modes each seed once per process. `generer_etudiant` uses the global stream.

---

### 7.14 `ui.h`

**Purpose:** public interface of the custom terminal UI engine: 24-bit cell attributes, key types, drawing primitives, text fields.

### Attribute encoding

`UiAttr` is `uint64_t`. Bits:

| Bits | Meaning |
|---|---|
| 0–3 | Flags: `UI_GRAS` (1), `UI_FAIBLE` (2), `UI_SOULIGNE` (4), `UI_INVERSE` (8) |
| 4 | Foreground present flag |
| 5–28 | Foreground RGB (24 bits) |
| 29 | Background present flag |
| 30–53 | Background RGB (24 bits) |
| 54–63 | Unused |

`UI_COULEUR_DEFAUT` is `(-1)`, meaning “leave the terminal default.” `UI_RGB(r,g,b)` packs a color. `UI_ATTR(fg,bg,flags)` calls `ui_attr`. `UI_VIDE` is a default/default cell.

**Why 64 bits:** attributes can be compared with `!=` directly and copied cheaply; the renderer emits an SGR sequence only when the attribute changes.

### Key types

`TypeTouche` enumerates: none, up, down, left, right, enter, escape, tab, backspace, delete, home, end, page up, page down, character. `Touche` contains `type` and `code` (Unicode codepoint for character keys).

### Drawing API

| Function | Meaning |
|---|---|
| `ui_init` / `ui_close` | Enter/leave raw alternate-screen mode; `ui_close` is idempotent and registered with `atexit`. |
| `ui_begin` | Clear the logical canvas with the default background attribute. |
| `ui_end` | Serialize the entire canvas and write it in one buffered `fwrite`. |
| `ui_largeur` / `ui_hauteur` | Current terminal dimensions. |
| `ui_attribut_defaut` / `ui_attribut_titre` | Set background and box-title attributes (called by the theme layer). |
| `ui_box` | Draw a UTF-8 box with optional centered title. |
| `ui_text` | Draw a string, one cell per Unicode codepoint, no width bound. |
| `ui_textn` | Draw at most `w` cells and stop at `\n`. |
| `ui_textf` | `printf`-style formatting into a stack buffer, then `ui_text`. |
| `ui_fill` | Fill a rectangle with a codepoint and attribute. |
| `ui_key` | Blocking key read, decoding arrows/UTF-8. |

### Text field API

`Champ` holds `buf[80]`, `len`, `pos`, `max`, `numerique`.

| Function | Meaning |
|---|---|
| `champ_init` | Zero, clamp max to 79, copy initial value, cursor at end. |
| `champ_key` | Apply one key; returns true on Enter. |
| `champ_draw` | Draw field, with horizontal scrolling and cursor cell. |
| `champ_entier` | Strict parse to int with bounds. |
| `champ_reel` | Strict parse to double, accepting comma as decimal separator. |

---

### 7.15 `ui.c`

**Purpose:** the full terminal engine: grid, buffered ANSI output, truecolor/256/8-color fallback, UTF-8, raw keyboard input, text editing, and the theme implementation/config persistence.

### Includes and portability layer

| Lines | Explanation |
|---|---|
| 1–8 | Header comment: no external dependency, Linux termios/ioctl and Windows console API, one-write rendering to avoid flicker. |
| 10–17 | Standard headers: ctype, locale, stdarg, stdbool, stdint, stdio, stdlib, string. |
| 19–37 | Platform block: Windows includes `windows.h`, `conio.h`, `io.h`, `direct.h`, defines `MKDIR_PORTABLE(p) _mkdir(p)`; POSIX includes `sys/ioctl.h`, `sys/select.h`, `sys/stat.h`, `sys/time.h`, `sys/types.h`, `termios.h`, `unistd.h`, defines `MKDIR_PORTABLE(p) mkdir((p), 0700)`. |
| 39–40 | `ui.h`, `themes.h`. |

### Static state

| Lines | Explanation |
|---|---|
| 42–45 | `Cellule { unsigned cp; UiAttr attr; }` — one screen cell; `cp = 0` means blank. |
| 47–49 | `attr_defaut`, `attr_titre` — global styles for blank cells and box titles. |
| 51–53 | `grille`, `largeur`, `hauteur` — logical canvas. |
| 55–57 | `sortie`, `sortie_len`, `sortie_cap` — dynamic output buffer. |
| 59–71 | Platform state: Windows handles, original console modes, original code pages, active flags; POSIX original `termios` and active flag. |
| 73 | `ferme` — idempotence guard for `ui_close`. |
| 75 | Forward declaration of `redimensionner`. |

### Output buffer — lines 79–113

**`reserver(size_t besoin)` — 79–90**

- If capacity already covers `besoin + 1`, return.
- Start at 4096 bytes if empty.
- Double until enough.
- `realloc`; on failure return silently (the subsequent write is dropped/truncated rather than crashing).

**`ajouter(const char *s, size_t n)` — 92–99**

- Overflow guard: if `n > SIZE_MAX - sortie_len - 1`, return.
- Reserve.
- If still insufficient, return.
- `memcpy`, advance length, NUL-terminate.

**`ajouter_chaine` — 101–103:** wrapper for `strlen` + `ajouter`.

**`ajouter_formate` — 105–113:** format into a 512-byte stack buffer with `vsnprintf`, then append. Longer pieces are truncated at 511 bytes.

### Attributes and colors — lines 115–219

**`UiAttr ui_attr(int fg, int bg, unsigned drapeaux)` — 117–123**

- Low 4 bits = flags.
- If `fg >= 0`: set bit 4 and pack 24-bit RGB into bits 5–28.
- If `bg >= 0`: set bit 29 and pack RGB into bits 30–53.
- `-1` leaves default color.

**`ui_attribut_defaut` / `ui_attribut_titre` — 125–126:** setters.

**`capacite_couleur` — 129–150**

- Cached static (`-1` initially).
- Default capability 1 (8 colors).
- `COLORTERM` containing `truecolor`/`24bit`, or `TERM` containing `24bit`, `truecolor`, `kitty`, `wezterm`, `ghostty`, `alacritty` → capability 3.
- Else `TERM` containing `256color` → capability 2.
- On Windows, if console mode is active, assume truecolor (Windows 10 build 1709+).
- Caches and returns.

**`vers_256(unsigned rgb)` — 153–169**

- 6 levels per channel: `{0, 95, 135, 175, 215, 255}`.
- Exhaustively tests all 216 cube combinations, computes squared RGB distance, keeps the best.
- Returns ANSI 256 index `16 + 36*r + 6*g + b`.
- Does **not** consider the 24-step grayscale ramp (232–255), so grays map to cube approximations.

**`vers_8(unsigned rgb)` — 172–190**

- Palette of 8 approximations: black, red, green, yellow, blue, magenta, cyan, white.
- Nearest by squared distance; returns 0–7.

**`ajouter_couleur(UiAttr attr, int fond)` — 192–208**

- Extract RGB from fg bits (shift 5) or bg bits (shift 30).
- Capability 3: `38;2;r;g;b` / `48;2;r;g;b` (truecolor).
- Capability 2: `38;5;n` / `48;5;n`.
- Capability 1: `30+n` / `40+n`.
- `ajouter_formate` appends without the CSI prefix.

**`ajouter_sgr(UiAttr attr)` — 210–219**

- Emit `ESC[0`.
- Append `;1` bold, `;2` faint, `;4` underline, `;7` inverse as set.
- If foreground present, `;` + color; if background present, `;` + color.
- Terminate with `m`.
- Always starts from reset, so attributes do not leak between cells.

### UTF-8 — lines 221–264

**`utf8_lire(const char **p)` — 223–243**

- Reads first byte.
- ASCII (`<0x80`): advance 1, return byte.
- 2-byte (`110xxxxx`): combine 5+6 bits, advance 2.
- 3-byte (`1110xxxx`): combine 4+6+6 bits, advance 3.
- 4-byte (`11110xxx`): combine 3+6+6+6 bits, advance 4.
- Invalid/truncated: advance 1 and return the raw byte (replacement behavior).
- Does not validate overlong encodings or surrogate ranges.

**`utf8_ecrire(char **p, unsigned cp)` — 245–264**

- 1 byte for `<0x80`, 2 for `<0x800`, 3 for `<0x10000`, 4 otherwise.
- Writes big-endian UTF-8 bytes and advances the pointer.
- Caller must provide enough space (max 4 bytes).

### Lifecycle — lines 266–369

**`ui_init` — 268–310**

| Lines | Explanation |
|---|---|
| 269 | `setlocale(LC_ALL, "")` so UTF-8 strings behave locale-aware. |
| 271–292 | Windows: get stdin/stdout handles; save code pages; set UTF-8 code pages; save console modes; disable line input and echo; enable virtual-terminal input; enable virtual-terminal processing and disable newline auto-return on output; mark active. |
| 293–304 | POSIX: `tcgetattr`; copy; disable `ICANON`, `ECHO`, `ISIG`; disable `IXON`, `ICRNL`, `INLCR`, `IGNCR`; `VMIN=1`, `VTIME=0`; apply with `TCSAFLUSH`; mark active if successful. |
| 306 | `atexit(ui_close)` — restore terminal on normal exit. |
| 307 | Enter alternate screen `ESC[?1049h`, hide cursor `ESC[?25l`, clear `ESC[2J`, set window title `ESC]0;Projet-Algo - TUI BEL`. |
| 308 | Flush. |
| 309 | `redimensionner()`. |

**`ui_close` — 312–334**

- If already closed, return.
- Set `ferme = true`.
- Emit reset attributes, show cursor, leave alternate screen.
- Flush.
- Windows: restore console modes and code pages.
- POSIX: restore original `termios` if active.
- The `atexit` registration ensures cleanup even on `exit`, but raw `abort`/signals may leave the terminal in raw mode.

**Dimension getters — 336–337:** return cached width/height.

**`redimensionner` — 339–369**

- Default 80×24.
- Windows: `GetConsoleScreenBufferInfo`, use window width/height.
- POSIX: `ioctl(TIOCGWINSZ)`, use `ws_col`/`ws_row` if positive.
- If width < 20 → set 80; if height < 10 → set 24.
- If dimensions unchanged, return (preserve existing grid).
- Free old grid; `calloc` new cells; on failure set dimensions to 0 and return.
- Commit dimensions.

**Note:** resizing during a frame reallocates and clears the grid; the next `ui_begin` refills it. `ui_end` uses the current dimensions.

**`ui_begin` — 371–381**

- Resize.
- If grid exists, fill every cell with `cp = 0` and `attr = attr_defaut`.
- This makes the theme background cover the entire screen.

**`ui_end` — 383–409**

- If no grid, return.
- Reset output length.
- For each row:
  - Append cursor-position `ESC[y;1H` and erase-to-end-of-line `ESC[K`.
  - For each column:
    - If attribute differs from the last emitted one, emit SGR and remember it.
    - Encode `cp` if it is a printable codepoint (`>= 32`), else a space.
    - Append bytes.
- Append `ESC[0m` reset.
- If anything was produced, `fwrite` the whole buffer to stdout; flush.
- One write per frame minimizes flicker and syscall overhead.

### Drawing primitives — lines 411–481

**`poser(x,y,cp,attr)` — 413–417**

- Bounds check; ignore out-of-canvas writes.
- Store cell at `y * largeur + x`.

**`ui_fill` — 419–425:** nested loops calling `poser`. Does not clip beforehand, but `poser` clips.

**`ui_text` — 427–436**

- Iterate UTF-8 codepoints until NUL or `col >= largeur`.
- Each codepoint occupies exactly one cell. Combining marks and wide East Asian characters are not width-aware.

**`ui_textn` — 438–447**

- Same, but stops at `\n` and at `x + w` or screen width.
- Negative width does nothing.

**`ui_textf` — 449–457**

- Format into 1024-byte buffer; `vsnprintf` truncates.
- Call `ui_text`.

**`ui_box` — 459–481**

- Requires `w >= 2 && h >= 2`.
- Fills the whole box with `attr` and blank cells (this also paints the interior; callers draw text over it).
- Places UTF-8 corners: `┌` U+250C, `┐` U+2510, `└` U+2514, `┘` U+2518.
- Draws horizontal `─` U+2500 on top/bottom and vertical `│` U+2502 on sides.
- If title non-empty and `w > 4`, formats `" title "` into a 160-byte buffer and draws it at `x+2` on the top border using the global `attr_titre`.
- Title is drawn with the theme title style, not the border style; this gives colored titles.

### Keyboard input — lines 483–625

**`octet_disponible(int ms)` — 485–509**

- Windows: loop for up to `ms`; if stdin is a console, `_kbhit`; else `PeekNamedPipe` on the handle; sleep 2 ms between checks.
- POSIX: `select` on stdin with `tv_usec = ms * 1000`.
- Returns true if at least one byte can be read.

**`touche(type, code)` — 511–516:** small constructor.

**`lire_octet` — 518–535**

- Windows console: `_getch` (unbuffered, no echo).
- Windows pipe/file: `ReadFile` one byte.
- POSIX: `read(STDIN_FILENO, &c, 1)`.
- Returns EOF on failure.

**`ui_key` — 537–625**

| Lines | Explanation |
|---|---|
| 540 | Read one byte. |
| 541 | EOF → `TOUCHE_ECHAP` (lets the UI exit if stdin closes). |
| 543–560 | Windows extended keys: byte 0 or 0xE0 followed by a scan code; map 72/80/75/77 arrows, 71 home, 79 end, 73 page up, 81 page down, 83 delete; unknown → none. |
| 562 | If byte is ESC (27): |
| 565–566 | Wait 60 ms for another byte; if none, it is a plain Escape. |
| 567 | If next is `[` (CSI) or `O` (SS3): |
| 568–569 | Wait/read final byte. |
| 570–592 | Map `A/B/C/D` arrows, `H/F` home/end, `1~`/`7~` home, `4~` end, `3~` delete, `5~`/`6~` page up/down. If a `~` is expected but missing, return Escape. Unknown → Escape. |
| 594 | If the byte after ESC is printable ASCII, return it as a character (Alt-key style); this consumes it as a plain character, not a modifier. |
| 595 | Otherwise Escape. |
| 598–603 | Control keys: `\n`/`\r` → Enter; `\t` → Tab; 127/8 → Backspace. |
| 605–622 | UTF-8 lead byte `>= 0xC0`: compute expected continuation count (1/2/3), read continuations while available; combine; return character codepoint. |
| 624 | Plain ASCII → character. |
| 625 | Closing brace. |

**Escape ambiguity:** a lone ESC waits 60 ms. This is standard for terminal apps and makes Escape slightly laggy but allows sequences.

**Ctrl-C:** raw mode disables `ISIG`, so Ctrl-C arrives as byte 3; the TUI treats code 3 as quit in most screens.

### Text fields — lines 627–734

**`champ_init` — 629–639**

- Zero the whole struct.
- Clamp `max` to `sizeof(buf)-1` (79).
- Store `numerique`.
- If initial value non-NULL, `snprintf` into buffer, set `len`, cursor at end.

**`champ_key` — 641–691**

| Key | Action |
|---|---|
| Enter | Return true immediately. |
| Left | Move cursor left if possible. |
| Right | Move cursor right if before end. |
| Home | Cursor to 0. |
| End | Cursor to len. |
| Backspace | If pos > 0, shift left the tail including NUL, decrement pos and len. |
| Delete | If pos < len, shift left the following characters, decrement len. |
| Character | Ignore code < 32 or > 126. If numeric mode, allow only digits, `.`, `,`, `-`, `+`. Ignore if at max length. Otherwise make room with `memmove`, insert, advance pos, increment len. |
| Other | Ignore. |

Returns false for everything except Enter. The field stores **bytes**, not Unicode; accented input is rejected (code > 126), so names typed in the TUI are ASCII-only (generated names are ASCII too). This avoids cursor/byte mismatch.

**`champ_draw` — 693–707**

- If `w < 2`, return.
- If cursor position is beyond the visible area (`pos >= w-1`), scroll so the cursor is at the right edge: `debut = pos - (w-2)`.
- Fill the field row with the active or inactive background.
- For each of `w-1` visible columns:
  - Attribute = cursor style if this column is the cursor and focused, else field background.
  - Codepoint = buffer byte at `debut+i` if in range, else space.
- This draws one cell per byte, consistent with `champ_key`’s byte-based editing.

**`champ_entier` — 709–718**

- Reject empty.
- `strtol` base 10.
- Accept only if the entire string was consumed (`*fin == '\0'`) and value in `[min,max]`.
- Write to `out`, return true.

**`champ_reel` — 720–734**

- Reject empty.
- Copy to local buffer.
- Convert `,` to `.` for French decimal input.
- `strtod`; require full consumption and range.
- Write to `out`, return true.

### Theme implementation — lines 736–985

The theme API is declared in `themes.h` but physically implemented here so the project links even if `themes.c` is omitted.

**`THEMES[]` — lines 740–787**

`#define D UI_COULEUR_DEFAUT` then nine `Theme` initializers. Fields in order: name, identifier, description, background, text, dim, accent, selection background, selection text, error, ok, yellow. See §11 for the full palette table.

**Basic accessors — lines 789–810**

- `NB_THEMES` computed from array size.
- `theme_courant_idx = 0`.
- `themes_nombre()`.
- `themes_lire(index)`: invalid index falls back to 0.
- `theme_courant()`: pointer to current.
- `theme_courant_index()`.
- `theme_index_par_id(const char*)`: linear search by identifier; NULL or unknown → 0.

**`theme_appliquer(int index)` — 812–819**

- Normalize index.
- Set current index.
- `ui_attribut_defaut(ui_attr(t->texte, t->fond, 0))` — screen background.
- `ui_attribut_titre(ui_attr(t->jaune, t->fond, UI_GRAS))` — box titles.
- Called at startup, on live preview, on Escape restore, and on Enter apply.

**Semantic attribute factories — lines 821–873**

| Function | Foreground | Background | Flags |
|---|---|---|---|
| `at_bord` | accent | theme bg | 0 |
| `at_titre` | accent | theme bg | bold |
| `at_texte` | text | theme bg | 0 |
| `at_dim` | dim | theme bg | faint |
| `at_selection` | selection text | selection bg | bold |
| `at_ok` | ok | theme bg | 0 |
| `at_erreur` | error | theme bg | bold |
| `at_jaune` | yellow | theme bg | bold |
| `at_bande_ok` | selection text | ok | bold |
| `at_bande_erreur` | selection text | error | bold |
| `at_champ_actif` | alias of selection | | |
| `at_champ_inactif` | alias of text | | |
| `at_champ_curseur` | alias of selection | | |

**Config paths — lines 875–929**

`chemin_config(dst, cap)`:

- Windows: `%APPDATA%/projet-algo/theme`, else `%USERPROFILE%/.config/projet-algo/theme`.
- POSIX: `$XDG_CONFIG_HOME/projet-algo/theme`, else `$HOME/.config/projet-algo/theme`.
- Returns false if no base or truncation.

`dossier_config(dst, cap)`: same without the `/theme` suffix; used for directory creation.

**`theme_charger_config` — 931–959**

- If `PROJET_ALGO_THEME` is set and non-empty, apply `theme_index_par_id(env)` and return. This overrides the file.
- Else compute path; if unavailable, apply theme 0.
- Open file; if missing, apply 0.
- Read one line; if present, trim trailing `\n`, `\r`, spaces, tabs; apply identifier.
- If empty file, apply 0.
- Close.

**`theme_sauver_config` — 961–985**

- Compute file path; failure → false.
- Compute directory path; if available, copy it and walk from the second character, temporarily replacing each separator with NUL to `mkdir` each prefix, restoring the separator, then `mkdir` the full directory. This is a portable recursive directory creation; separators `/` and `\` both handled.
- Open file for writing; failure → false.
- Write identifier + newline.
- Return close status.
- `mkdir` errors are ignored; the subsequent `fopen` is the real test.

---

### 7.16 `themes.h`

**Purpose:** declare the theme model, theme functions, and semantic attribute helpers.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `THEMES_H`. |
| 3 | Blank. |
| 4 | `#include "ui.h"` — needs `UiAttr` and `bool`. |
| 5 | Blank. |
| 6–7 | Comment: a theme is a semantic palette; colors are `0xRRGGBB`, `-1` (`UI_COULEUR_DEFAUT`) keeps the terminal background. |
| 8–21 | `typedef struct { const char *nom; const char *identifiant; const char *description; int fond; int texte; int dim; int accent; int selection_fond; int selection_texte; int erreur; int ok; int jaune; } Theme;` |
| 22 | Blank. |
| 23 | `int themes_nombre(void);` |
| 24 | `const Theme *themes_lire(int index);` |
| 25 | `const Theme *theme_courant(void);` |
| 26 | `int theme_courant_index(void);` |
| 27 | `void theme_appliquer(int index);` |
| 28 | `int theme_index_par_id(const char *identifiant);` |
| 29 | Blank. |
| 30–32 | Comment: loads saved choice (`~/.config/projet-algo/theme`), otherwise default; `PROJET_ALGO_THEME` has priority. |
| 32 | `void theme_charger_config(void);` |
| 33 | Comment: saves current theme. |
| 34 | `bool theme_sauver_config(void);` |
| 35 | Blank. |
| 36 | Comment: semantic attributes derived from current theme. |
| 37–49 | `UiAttr` factories. |
| 50 | Blank. |
| 51 | `#endif`. |

**Palette fields:**

| Field | Use |
|---|---|
| `nom` | Human-readable name in the selector |
| `identifiant` | Stable key stored in config / env |
| `description` | One-line French description under the selector |
| `fond` | Screen background |
| `texte` | Normal text |
| `dim` | Secondary text |
| `accent` | Borders and titles |
| `selection_fond` | Selected row background |
| `selection_texte` | Selected row text |
| `erreur` | Error color |
| `ok` | Success color |
| `jaune` | Highlight/yellow accent; also used for box titles |

---

### 7.17 `themes.c`

**Purpose:** compatibility placeholder.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–5 | Comment: implementations are grouped in `ui.c`; this file is kept so scripts/users that explicitly add it to the gcc command still work. |
| 7 | `#include "themes.h"`. |
| 9 | Comment: private dummy symbol to avoid an empty object file. |
| 10 | `static const int _themes_c_dummy __attribute__((unused)) = 0;` |

**Why it exists:** the Makefile lists `themes.c`, but all real theme functions are compiled from `ui.c`. The dummy symbol makes the object non-empty without exporting anything. `__attribute__((unused))` is GCC/Clang-specific; MinGW GCC accepts it. A pure MSVC build would need a different annotation. Because the function definitions are not in this file, omitting it from the link is safe.

---

### 7.18 `tui.h`

**Purpose:** declare the full-screen interface entry point.

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–2 | Include guard `TUI_H`. |
| 3 | Blank. |
| 4 | Comment: launches the full-screen text interface (arrows, forms, windows). |
| 5 | `void lancer_tui(void);` |
| 6 | Blank. |
| 7 | `#endif`. |

`tui.c` contains everything else; the rest of the TUI is static.

---

### 7.19 `tui.c`

**Purpose:** the application-level full-screen interface: home screen, per-structure workspaces, forms, dialogs, comparison screen, theme selector, and the main loop.

**Includes:**

| Lines | Explanation |
|---|---|
| 1–12 | Header comment describing the layering: `ui.c` provides canvas/keyboard/fields; `tui.c` provides screens/modals and adapts operations to the data structures. Historical stdout-printing functions are not called. |
| 14–21 | `<ctype.h>`, `<fcntl.h>`, `<stdarg.h>`, `<stdbool.h>`, `<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<time.h>`. |
| 23–39 | Platform aliases: Windows `NUL`, `_dup`, `_dup2`, `_open`, `_close`, `_fileno`; POSIX `/dev/null`, `dup`, `dup2`, `open`, `close`, `fileno`. These are used for stdout redirection during measurements. |
| 41–49 | Project headers: `tui.h`, `themes.h`, `ui.h`, `arbre.h`, `etudiant.h`, `graph.h`, `liste.h`, `tableau.h`. |

**Palette macros — lines 53–60**

```c
#define C_BORD    at_bord()
#define C_TITRE   at_titre()
#define C_TEXTE   at_texte()
#define C_DIM     at_dim()
#define C_SELECT  at_selection()
#define C_OK      at_ok()
#define C_ERREUR  at_erreur()
#define C_JAUNE   at_jaune()
```

These expand to function calls evaluated at draw time, so live theme changes take effect on the next frame.

### Core types and shared state — lines 62–96

| Lines | Explanation |
|---|---|
| 62 | `typedef void (*Peintre)(void *);` — callback that paints a background screen. |
| 64 | Section comment. |
| 66 | `typedef enum { STR_LISTE, STR_TABLEAU, STR_ABR } Structure;` |
| 68–72 | `typedef struct { etudiant *donnees; int n; char titre[100]; } Vue;` — independent display copy. |
| 74–88 | `EtatStructure`: type, union-by-convention of `liste *l`, `TabEtu t`, `NoeudABR *a`, `bool tableau_initialise`, `Vue vue`, `int choix_menu`, `int ligne`, `int debut`, `bool panneau_donnees`, `char message[180]`, `bool erreur`. |
| 90–96 | `EtatComparaison`: `int n`, `int dernier_n`, `bool resultat`, `double valeur[12]`, `char message[180]`. |

`EtatStructure` uses all three representation fields simultaneously (not a union), but only the field matching `type` is used. `tableau_initialise` records whether `InitTab` succeeded.

**Data views:**

- `Vue.donnees` is a heap array of student **copies**.
- `vue.n` is the count.
- `vue.titre` is a 100-byte display title.
- `ligne` is the selected row in the data panel.
- `debut` is the first visible row.
- `panneau_donnees` is true when keyboard focus is in the data panel rather than the operations menu.
- `message`/`erreur` drive the bottom status band.

### Static text tables — lines 98–156

**`total_etudiants` — 98–107**

- List: walks nodes with a counter.
- Array: returns `taille`.
- Tree: calls `taille_abr`.
- O(n) for list and tree; O(1) for array. Called every frame in the structure header.

**`MENU_PRINCIPAL[6]` — 109–116:** six home-menu labels (list, array, BST, compare, theme, quit).

**`MENU_STRUCT[9]` — 118–128:** nine operation labels (add, generate, display, search, count, top-k, delete, stats, back).

**`ITEMS_COURTS[7]` — 130:** mapping for list/array menus that do not expose count/stats: `{0,1,2,3,5,6,8}`. So visible indices 0..6 map to actions add, generate, display, search, top-k, delete, back.

**`NOM_STRUCT[3]` — 132–136:** display names.

**`DESCRIPTION[6]` — 138–156:** multi-line French descriptions for the home-screen “À propos” panel. Each is a string literal with embedded `\n`.

**Text quirk:** the list description says “Le tri complet coutte O(n^2)” (typo for “coûte”), but it is only display text.

### Utility functions — lines 158–193

**`borner_utf8(src, dst, cap, max_cp)` — 159–174**

| Lines | Explanation |
|---|---|
| 159 | Signature. |
| 160 | Byte indices `i` (source), `j` (destination). |
| 161 | Codepoint count. |
| 163 | While source not ended, fewer than `max_cp` codepoints copied, and room for NUL. |
| 164 | Read lead byte. |
| 165 | Determine sequence length: 4 if `>= 0xF0`, 3 if `>= 0xE0`, 2 if `>= 0xC0`, else 1. |
| 167–168 | If the whole sequence would not fit, stop. |
| 169–171 | Copy bytes, advance, increment codepoint count. |
| 173 | NUL-terminate. |
| 174 | Closing brace. |

Used to truncate names to 14/10/18 codepoints for the data panel and confirmation dialog. It assumes valid UTF-8; invalid lead bytes may cause over-copying.

**`assez_grand` — 176–178:** true iff width ≥ 62 and height ≥ 18.

**`avertir_taille` — 180–184:** draws an error line with current size and a hint to enlarge and press Escape.

**`message(EtatStructure *st, bool erreur, const char *fmt, ...)` — 186–193:** formats into `st->message` with `vsnprintf`, sets `st->erreur`.

### Generic modal windows — lines 195–335

**`modal_box(w,h,titre,&x,&y)` — 197–207**

- Clamp width to screen width minus 2, height to screen height minus 2.
- Minimum 10×5.
- Center: `x = (W-w)/2`, `y = (H-h)/2`.
- Draw `ui_box` with border style and title.
- Outputs top-left coordinates.

**`peindre_base(ctx, fond)` — 209–213**

- `ui_begin()`.
- If a background painter is provided, call it (e.g. `peindre_structure`); otherwise show “terminal too small.”
- This is how modals keep the underlying screen visible.

**`dialogue_entier(...)` — 215–241**

| Lines | Explanation |
|---|---|
| 215–216 | Signature: context, background painter, title, label, min, max, output pointer. |
| 217 | `Champ c`. |
| 218 | `char msg[128] = ""`. |
| 219 | `int x, y`. |
| 221 | Initialize numeric field, max 16, empty. |
| 222 | Infinite loop. |
| 223 | Paint background. |
| 224 | Draw centered modal 54×8. |
| 225 | Draw label at `(x+2,y+2)`. |
| 226–227 | Draw field at `(x+2,y+4)`, width 50, focused. |
| 228–229 | Show error message in red, or the key hint. |
| 230 | Present frame. |
| 233 | Read key. |
| 234 | Escape → cancel. |
| 235 | `champ_key` returns true on Enter. |
| 236 | If the text parses in range, output and return true. |
| 237 | Else set error message. |
| 239–240 | Close blocks/loop. |

**`dialogue_reel` — 243–269:** identical structure with a `double` field and `champ_reel`, error message formatting with two decimals.

**`dialogue_message` — 271–297**

- Clamp line count to 10.
- Compute width from the longest line + 4, capped at 80.
- Height = n + 5.
- Loop: paint, modal, draw lines (first line yellow, rest normal), draw “Enter/Escape: close”, present, read key.
- Enter, Escape, `q`, or Ctrl-C closes.
- Used for tree stats and count results.

**`dialogue_confirm` — 299–335**

- Clamp lines to 8.
- Width from longest line + 4 (max 80), height = n + 8.
- `oui = 0` means “No” is initially selected.
- Loop: paint, modal, draw lines, draw “Oui (supprimer)” and “Non (annuler)” with selection styling based on `oui`, draw key hint.
- Left selects No (`oui=0`), Right selects Yes (`oui=1`), Enter returns `oui == 1`, Escape returns false.
- Used only by deletion.

### Student views — lines 337–435

**`comparer_moyennes(const void*, const void*)` — 339–348**

- Casts to `etudiant*`, computes averages, returns -1/0/1.
- Used by `qsort` in `vue_construire` for the list and as an independent check for the array/tree (though those are already sorted).

**`vue_libérer(Vue *v)` — 350–354:** free `donnees`, null it, set n=0.

**`vue_copier(Vue *v, const etudiant *src, int n, const char *titre)` — 356–365**

- Free previous.
- If `n > 0`, allocate n students; on failure set n=0.
- Else copy with `memcpy`.
- Set n and title (`snprintf` into 100 bytes).
- Note: `src` may be NULL when n=0; memcpy is skipped.

**`vue_construire(EtatStructure *st, int mode, double param)` — 368–435**

Builds an independent `Vue` in one of three modes:

- mode 0: all students ascending;
- mode 1: top-k descending;
- mode 2: exact average filter.

| Lines | Explanation |
|---|---|
| 368–371 | Signature; locals base, n, i, k, title. |
| 373–381 | **List:** count nodes; allocate base; copy every student value; `qsort` by average. On allocation failure n=0. |
| 382–386 | **Array:** n = taille; allocate; memcpy. |
| 387–392 | **Tree:** n = taille; allocate; in-order fill with `parcours_croissant_abr`; if allocation fails n=0. |
| 394–396 | **Mode 0:** title “Moyenne croissante — n étudiant(s)”; copy base. |
| 397–412 | **Mode 1:** `k = param`; clamp to n; allocate k; copy from the end backward (`base[n-1-i]`) to produce descending order; title “Top-k — moyenne décroissante”; copy; free temp. On allocation failure, empty view with “aucun étudiant.” |
| 413–430 | **Mode 2:** count exact matches; allocate; collect; title “Moyenne = x.xx — n étudiant(s)”; copy; free. On allocation failure, empty view. |
| 431 | Free base. |
| 433–434 | Reset selection and scroll. |
| 435 | Closing brace. |

**Important:** for the list, `qsort` is used rather than the list’s own bubble sort, so the underlying list order is not changed by viewing. For the array and tree, the base is already sorted ascending. For top-k, the view is a reversed slice of the ascending base. For search, equality is exact float equality against `(float)param`, where param came from a validated decimal dialog.

**Allocation-failure behavior:** the function silently produces an empty view; no error message is propagated. `base` is freed at the end.

### Home screen — `peindre_accueil(void *p)` — lines 439–486

`p` points to the selected menu index.

| Lines | Explanation |
|---|---|
| 439–442 | Signature; sel, W, H, lw, i, y. |
| 444 | If terminal too small, warn and return. |
| 445 | Menu width 44. |
| 446 | Clamp to W-4. |
| 448 | Header box `(1,0,W-2,4)` titled “Projet-Algo”. |
| 449 | Title text. |
| 450 | Subtitle. |
| 451 | Current theme name at right. |
| 453 | Menu box `(1,5,lw,H-9)` titled “Menu principal”. |
| 454 | Loop over six items. |
| 455 | Buffer for a line. |
| 456 | Row `7 + i*2`. |
| 457 | Stop if it would overlap the footer. |
| 458–459 | Format `▶` marker or two spaces, number, label. |
| 460 | Highlight selected row background. |
| 461 | Draw the line. |
| 464 | About box to the right. |
| 465 | Selected menu label in yellow. |
| 466–475 | Take the description string and split at up to three `\n`; each displayed line points into the original string. |
| 476–477 | Draw description lines. |
| 479–482 | Draw key/invariant notes: key is average rounded to 2 decimals; data is in memory only. |
| 484–485 | Footer with navigation keys. |
| 486 | Closing brace. |

**Layout note:** `lw = 44` unless the terminal is narrower. The right panel starts at `lw+2` and spans the remaining width. At the minimum 62 columns, the right panel is 16 columns wide; text is clipped by `ui_textn`.

### Structure screen — `peindre_structure(void *p)` — lines 490–588

`p` is `EtatStructure*`.

| Lines | Explanation |
|---|---|
| 490–495 | Signature; W/H; menu/data rectangle coordinates; nb, i, y, visible. |
| 496 | Too-small guard. |
| 497 | Menu box: x=1, y=4, width 34, height H-9. |
| 498 | Data panel: x=36, y=4, width W-37, height H-9. |
| 499 | `nb = 9` for ABR, 7 for list/array. |
| 501 | Header box `(1,0,W-2,3)` titled “Annuaire”. |
| 502 | Structure name. |
| 503 | Student count at right. |
| 505 | Operations box. |
| 507 | Menu line spacing: 2 if enough room, else 1. |
| 508 | Loop over visible operations. |
| 509 | Map to full action index: ABR uses `i`, others use `ITEMS_COURTS[i]`. |
| 510 | Line buffer. |
| 511 | Row. |
| 512 | Stop if below box. |
| 513–514 | Format `▶` marker + operation label. |
| 515 | Highlight selected row. |
| 516–517 | Draw line. |
| 521 | Data box titled “Données”. |
| 522 | View title in yellow. |
| 523–525 | Hint: panel active → scroll keys; inactive → Tab to activate. |
| 527 | Visible rows = `(ph-6)/2`, each student uses two lines. |
| 528 | At least 1. |
| 529–533 | Clamp `ligne` and `debut` so the selection stays visible. |
| 535–540 | If view empty, draw “Aucun étudiant à afficher.” centered-ish. |
| 541–579 | Else loop over visible rows: |
| 543 | Current student copy. |
| 544–546 | Attributes: selected only when data panel is active; second line uses dim unless selected. |
| 547 | Buffers for two lines and truncated names. |
| 548 | Row y for the first line. |
| 549 | Sex character. |
| 551–561 | Wide format (`pw >= 62`): index, 14-char names, age, sex, average; second line with all five grades. |
| 562–573 | Compact format for narrow panels: 10-char names, abbreviated age/sex/average; second line `N :` grades. |
| 574–575 | Draw both lines if they fit above the box bottom. |
| 577–578 | If scrollable, draw `current/total` at bottom right. |
| 581–585 | If message set, fill a full-width band at `H-4` with ok/error style and draw message. |
| 586–587 | Footer with navigation hints. |
| 588 | Closing brace. |

**Data rows:** two lines per student. `visible = (ph-6)/2`; the panel reserves six lines for title, hint, footer, etc. If the terminal is barely tall enough, at least one row is shown.

**Every-frame cost:** `total_etudiants` is O(n) for list/tree. With 100,000 students, each keypress on the structure screen traverses the entire structure just to print the header count. This can be sluggish.

### Student form — lines 590–690

**`LIBELLES_FORM[9]` — 592–595:** labels for name, first name, age, sex, five grades.

**`valider_formulaire(Champ *ch, char *msg, size_t taille, etudiant *e)` — 597–625**

| Lines | Explanation |
|---|---|
| 597 | Signature; `ch` is 9 fields. |
| 598 | `age`, `i`. |
| 599 | `note`. |
| 601–604 | Name and first name must be non-empty. |
| 605–608 | Age must parse as 1..120. |
| 609–612 | Sex field must be exactly one character `M` or `F`. |
| 613 | Loop over five grades. |
| 614–617 | Each must parse as 0..20; on failure message names the grade. |
| 618 | Store grade. |
| 619 | End loop. |
| 620 | Copy name (max 49 chars) into `e->nom`. |
| 621 | Copy first name. |
| 622 | Store age. |
| 623 | Store sex. |
| 624 | Return true. |
| 625 | Closing brace. |

The use of `snprintf("%.49s")` prevents overflow even though the field itself is capped at 49 bytes.

**`formulaire_etudiant(void *ctx, Peintre fond, etudiant *e)` — 627–690**

| Lines | Explanation |
|---|---|
| 627–630 | Signature; 9 fields; message; sel, i, x, y, width 64. |
| 632–633 | Name/first name fields max 49, non-numeric. |
| 634 | Age field max 4, numeric. |
| 635 | Sex field initialized to `"M"`, max 1, non-numeric. |
| 636 | Five grade fields max 6, numeric. |
| 638 | Infinite loop. |
| 640–641 | Paint background; modal 64×16 titled “Nouvel étudiant”. |
| 642 | Loop over 9 fields. |
| 643 | Field row. |
| 644 | Label. |
| 645–648 | Sex is special: draw current character in a small highlighted box and a hint “(← → pour changer)”. |
| 649–651 | Other fields: draw with focus flag. |
| 654–656 | Error message or hint. |
| 657 | Present. |
| 659 | Read key. |
| 660 | Escape cancels. |
| 661–664 | Tab or Down: next field (wrap). |
| 665–668 | Up: previous field (wrap). |
| 669–680 | If sex field: Left/Right, Space, `m/M/f/F` toggle M/F; Enter advances to note 1 (sex is validated with the whole form). |
| 681–688 | Other fields: `champ_key`; Enter on fields 0..7 advances; Enter on last field validates; success returns true. |
| 690 | Closing brace. |

**Sex toggling:** `ch[3].buf[0] = (buf[0]=='M') ? 'F' : 'M'`. The form does not allow typing arbitrary sex text; it is a toggle.

**Focus order:** name → first name → age → sex → note 1 → … → note 5. The sex field consumes Enter to advance, so it cannot be “submitted” directly; the last grade submits the form.

### Structure actions — lines 692–886

**`action_ajouter(EtatStructure *st)` — 694–718**

- Zero a local `etudiant e`.
- Open the form; cancel returns.
- List: allocate a copy; on failure message; else append.
- Array: `InserTab`; on failure message.
- Tree: `inserer_abr`.
- Rebuild view in ascending mode.
- Success message.
- Does not check tree allocation failure (the node helper can crash).

**`action_generer(EtatStructure *st)` — 720–747**

- Ask n in 1..100000 with `dialogue_entier`.
- List: `generer_liste_etudiant`.
- Array: loop `n` times: generate, `InserTab`, free temp; break on failure.
- Tree: loop `n` times: generate, insert, free temp; break on failure.
- Rebuild view; message says n generated even if the loop broke early.
- For the list, `generer_liste_etudiant` has the NULL-check defect.

**`action_afficher(EtatStructure *st)` — 749–753**

- Build mode 0 (ascending).
- Activate data panel.
- Message with count.

**`action_rechercher(EtatStructure *st)` — 755–764**

- Ask average 0..20.
- Build mode 2 (filter).
- Activate data panel.
- Message with count and requested average.

**`action_compter(EtatStructure *st)` — 766–776**

- Only reachable from the ABR menu (action 4 is excluded from `ITEMS_COURTS` for list/array).
- Ask average.
- Build two lines: average and `compter_abr(st->a, m)`.
- Show in a message dialog.

**`action_topk(EtatStructure *st)` — 778–787**

- Ask k in 1..100000.
- Build mode 1.
- Activate data panel; message with actual count.

**`action_supprimer(EtatStructure *st)` — 789–862**

This is the most involved action.

| Lines | Explanation |
|---|---|
| 789–796 | Locals: average, target copy, found flag, binary-search bounds, six line buffers, line pointer array, i, ok. |
| 798–800 | Ask average 0..20; cancel returns. |
| 802–810 | **List:** scan for first exact match; copy `*p->e` into `cible`; set found; break. |
| 811–815 | **Array:** `Dichotomie`; if found, copy `E[debut]` (first duplicate) and set found. |
| 816–823 | **Tree:** iterate by key; less → left, equal → copy node’s student, found, break, greater → right. |
| 824–827 | Not found → error message and return. |
| 829–834 | Format “Étudiant trouvé : name firstname” with names truncated to 18 codepoints. |
| 835–836 | Format age, sex, average. |
| 837–839 | Format five grades. |
| 840 | Blank line. |
| 841 | Note that the first matching student will be deleted. |
| 842 | Fill `lignes[0..4]`. |
| 843–847 | Confirmation dialog; cancel → message and return. |
| 849–850 | **List:** `supprimer_etudiant` (frees the student). |
| 851–853 | **Array:** shift left from `debut` to remove the first duplicate; decrement `taille`. |
| 854–859 | **Tree:** `supprimer_abr` with flag; `ok` assigned but only cast to void (dead variable). |
| 860 | Rebuild view ascending. |
| 861 | Success message. |
| 862 | Closing brace. |

**Target copy safety:** the displayed `cible` is a value copy, so freeing the original during deletion does not invalidate the dialog data (the dialog is already closed, but the copy is also used in messages).

**Duplicate policy:** one student per action. The first matching element is deleted. In the array, `Dichotomie`’s `debut` is the first duplicate. In the list, the first node. In the tree, the first key encountered (which may be the root-most equal node).

**`action_stats(EtatStructure *st)` — 864–872**

- Three lines: height, size, complexity note.
- Height and size are O(n) recursive traversals.
- Message dialog titled “Statistiques de l'arbre”.
- Only reachable from ABR action 7.

**`executer_action(EtatStructure *st, int action)` — 874–886**

Dispatch 0..7 to the actions; 8 is “back” and is handled by the caller; default does nothing.

### Structure workspace loop — `ecran_structure(Structure type)` — lines 888–952

| Lines | Explanation |
|---|---|
| 888–890 | Signature; local state, nb. |
| 892 | Zero state. |
| 893 | Set type. |
| 894–897 | Array: `InitTab(&st.t, 10)`; on failure return. |
| 898 | Initial view ascending (empty). |
| 899 | Welcome message. |
| 900 | `nb = 9` for ABR, 7 for others. |
| 902 | Infinite loop. |
| 904–906 | Begin frame, paint structure, present. |
| 907 | Read key. |
| 909–910 | Escape, `q`, or Ctrl-C exits the workspace. |
| 911–917 | Up: if data panel active and non-empty, move selection up; else move menu selection up (wrap) and deactivate panel. |
| 918–924 | Down: analogous, move selection down or menu down. |
| 925–926 | Page Up: move data selection up by 8, clamp. |
| 927–928 | Page Down: down by 8, clamp. |
| 929–931 | Tab/Left/Right: toggle focus between menu and data panel. |
| 932–936 | Enter: map menu index to action; if action 8 (back), break; else execute. |
| 937–945 | Digit 1..9: if within nb, map (ABR direct, others via `ITEMS_COURTS`), set selection, execute; action 8 exits. |
| 947 | End loop. |
| 948 | Free view. |
| 949–951 | Free structure: list, array, or tree. |
| 952 | Closing brace. |

**Input model details:**

- When the data panel is active, Up/Down scroll students; the menu selection does not change.
- When the data panel is inactive, Up/Down cycle the operation menu.
- Tab/Left/Right toggle panel focus.
- Page keys always scroll the data list.
- Enter always executes the currently selected menu item, even if the data panel is active.
- Digits execute actions directly.
- The footer says “Échap : retour”; Escape leaves the entire structure workspace, not just the panel.

**Empty view:** if `vue.n == 0`, Up/Down in the data panel fall through to menu navigation because of the `st.vue.n` checks.

### Comparison screen — lines 954–1110

**`peindre_comparaison(void *p)` — 956–1028**

`p` is `EtatComparaison*`.

| Lines | Explanation |
|---|---|
| 956–962 | Signature; W/H, lw, i, etroit, operation names, headers. |
| 964 | Too-small guard. |
| 965 | `etroit = W < 100` — adjust column widths. |
| 966 | Left width 38 if narrow, 50 otherwise. |
| 967 | Clamp to W-4. |
| 969 | Header box. |
| 970 | Title. |
| 971 | Subtitle. |
| 973 | Left “Complexités” box. |
| 976–982 | Static 5×4 complexity table. |
| 983–984 | Format string chosen by width. |
| 985–986 | Print header row. |
| 987 | Draw in yellow. |
| 988–991 | Print five rows. |
| 992 | End block. |
| 994–995 | Note about h. |
| 997 | Right “Mesures” box. |
| 998 | If a result is loaded: |
| 999–1001 | Coordinates and buffer. |
| 1002 | “Dernier point : n = …”. |
| 1003–1005 | Table format strings. |
| 1006–1007 | Column headers. |
| 1008–1012 | Four rows: insertion, search, deletion, memory; three values each. |
| 1013 | Unit note. |
| 1014 | “mesures.dat et mesures.gp écrits.” |
| 1015 | gnuplot command hint. |
| 1016–1023 | Else: instructions: Enter to measure, n range, sampling policy, warning about minutes. |
| 1024 | Error message if any. |
| 1026–1027 | Footer. |
| 1028 | Closing brace. |

**Complexity table content:**

| Operation | List | Array | BST |
|---|---|---|---|
| Insertion | O(n) | O(n) | O(h) |
| Search | O(n) | O(log n) | O(h) |
| Deletion | O(n) | O(n) | O(h) |
| Sorted traversal | O(n²) | O(n) | O(n) |
| Top-k | O(n²) | O(k) | O(h+k) |

**`lire_resultat(EtatComparaison *ec)` — 1030–1053**

- Open `mesures.dat`.
- Failure → message “introuvable”, return.
- Read lines; skip `#`.
- `sscanf` exactly 13 fields (n + 12 doubles).
- On success, remember n, copy 12 values, set `resultat = true`.
- Continue to the end, so the **last** valid row wins.
- Close.
- If no row parsed, message.

**`lancer_mesures(EtatComparaison *ec)` — 1055–1084**

| Lines | Explanation |
|---|---|
| 1055 | Signature. |
| 1056 | Coordinates, saved fd, devnull fd. |
| 1058–1059 | Draw current screen. |
| 1060 | Draw a 56×7 modal “Mesures en cours”. |
| 1061–1062 | Show number of points: 50 if n > 200, else n+1. |
| 1063 | Warning that it can take minutes. |
| 1064 | Present. |
| 1067 | Get stdout fd. |
| 1068 | Duplicate it. |
| 1069 | Open null device. |
| 1070 | Flush pending output. |
| 1071 | If both fds are valid: |
| 1072 | Redirect stdout to null. |
| 1073 | Call `afficher_graphes(ec->n)` (its prints go to null). |
| 1074 | Flush. |
| 1075 | Restore stdout. |
| 1076–1077 | Close saved/null fds. |
| 1078–1080 | Else call it without redirection (output may overwrite the TUI until next frame). |
| 1081 | Read `mesures.dat` into `ec`. |
| 1082–1083 | If no error message was set, set “Mesures terminées avec succès.” |
| 1084 | Closing brace. |

**Caveats:**

- `afficher_graphes` returns `void`; failures are detected only by reading the file.
- If `mesures.dat` already existed and the new run failed to write, `lire_resultat` may display stale data and report success.
- On Windows, `OPEN(DEVNULL, O_WRONLY)` maps to `_open("NUL", ...)`.
- The TUI redraws after the function returns, so any stray output is overwritten on the next frame.

**`ecran_comparaison(void)` — 1086–1110**

- Zero state; default `ec.n = 1000`.
- Loop: draw, read key.
- Escape/`q`/Ctrl-C exits.
- Enter: integer dialog for max n (1..`MAX_ETUDIANTS`); on success store n, clear message, run measurements.
- Measurements stay displayed until the screen is left.

### Theme selector — `ecran_themes(int *menu_sel)` — lines 1112–1174

| Lines | Explanation |
|---|---|
| 1114–1115 | Comment: live preview; navigating applies the hovered theme to the whole screen; Enter saves; Escape restores. |
| 1116 | Signature; `menu_sel` is only used to paint the underlying home screen. |
| 1117 | Save current theme index. |
| 1118 | Selection starts at saved theme. |
| 1119 | Number of themes. |
| 1121 | Infinite loop. |
| 1123 | Modal dimensions 62 × (nb+7). |
| 1125–1127 | Draw home screen as background, then modal “Thème”. |
| 1129–1146 | For each theme: |
| 1130 | Theme pointer. |
| 1131 | Row. |
| 1132 | Swatch x. |
| 1133–1134 | Row background = selection style if hovered, else theme’s own text/bg. |
| 1136 | Fill selected row. |
| 1137–1138 | If this is the saved theme, draw a `●` marker (selection style if also hovered, else ok style). |
| 1139–1143 | Four 2-column swatches for accent, ok, error, yellow. |
| 1144–1145 | Theme name. |
| 1148–1149 | Description of the hovered theme in yellow. |
| 1150–1151 | Key hint. |
| 1152 | Present. |
| 1154 | Read key. |
| 1155–1159 | Escape/`q`/Ctrl-C: restore saved theme, return. |
| 1160 | Up: previous theme (wrap). |
| 1161 | Down: next theme (wrap). |
| 1162–1164 | Digits 1..9: jump to theme if in range. |
| 1165–1168 | Enter: apply selection, save config, return. |
| 1169–1171 | Other keys: skip preview. |
| 1172 | Apply hovered theme for immediate preview. |
| 1174 | Closing brace. |

**Note:** the selector’s own modal border/title uses the theme applied on the previous iteration; `theme_appliquer` changes the global default and title attributes, so the next frame reflects the hovered palette everywhere, including the background of the home screen behind the modal.

**Config save failure:** ignored; the selector still closes and the theme remains active for the session.

### Main entry — `lancer_tui(void)` — lines 1178–1207

| Lines | Explanation |
|---|---|
| 1178 | Signature. |
| 1179 | `sel = 0`. |
| 1181 | `ui_init()` — alt screen, raw mode, grid. |
| 1182 | `theme_charger_config()` — env or file. |
| 1183 | `srand(time(NULL))`. |
| 1185 | Infinite loop. |
| 1186 | Key variable. |
| 1188–1190 | Draw home frame. |
| 1191 | Read key. |
| 1193–1194 | Escape, `q`, Ctrl-C → quit. |
| 1195 | Up: previous item (wrap 6). |
| 1196 | Down: next item (wrap 6). |
| 1197–1204 | Enter or digit 1..6: |
| 1198 | Digit sets selection. |
| 1200 | Selection 5 = quit. |
| 1201 | Selection 4 = theme selector. |
| 1202 | Selection 3 = comparison. |
| 1203 | Selection 0/1/2 = structure workspace cast from enum. |
| 1205 | End loop. |
| 1206 | `ui_close()` — restore terminal. |

**Selection mapping:** 0 list, 1 array, 2 BST, 3 comparison, 4 themes, 5 quit. The cast `(Structure)sel` is valid only for 0..2, which is exactly the branch taken.

**Cleanup:** `ui_close` is also registered with `atexit`; calling it explicitly is harmless because of the `ferme` guard. Data structures are freed inside `ecran_structure` on exit.

---

### 7.20 `Makefile`

### Line-by-line

| Lines | Explanation |
|---|---|
| 1–10 | Comments: targets, overridable variables, example `make CFLAGS=...`. |
| 12 | `CC ?= cc` — use `cc` unless overridden. |
| 13 | `CFLAGS ?= -Wall -Wextra -std=c11` — strict warnings and C11 (see the `fileno` caveat). |
| 14 | `LDFLAGS ?=` — empty by default. |
| 15 | `LDLIBS ?= -lm` — math library after objects. |
| 17 | `SRCS := main.c menu.c tui.c ui.c themes.c graph.c etudiant.c liste.c tableau.c arbre.c` |
| 18 | `OBJS := $(SRCS:.c=.o)` |
| 19 | `DEPS := $(OBJS:.o=.d)` |
| 21–26 | Windows detection: if `OS=Windows_NT`, `EXEEXT=.exe`, else empty. |
| 27 | `TARGET := main$(EXEEXT)` |
| 29–30 | `GENERATED := mesures.dat mesures.gp comparaison.png comparaison.svg` |
| 32 | `.PHONY: all run clean distclean` |
| 34 | `all: $(TARGET)` — default target. |
| 36–38 | Link target: `$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)` — `-lm` at the end. |
| 40–42 | Pattern rule: `%.o: %.c` compiles with `-MMD -MP` to generate `.d` dependency files and phony targets. |
| 44–45 | `run: $(TARGET)` then `./$(TARGET)` — works in POSIX shells/MSYS, not directly in `cmd.exe`. |
| 47–48 | `clean`: remove objects, dependency files, executable. |
| 50–51 | `distclean: clean` then remove generated graph outputs. |
| 54 | `-include $(DEPS)` — include auto-generated dependencies if present; the `-` suppresses errors on the first build. |

**Build features:**

- Header changes trigger recompilation through the `.d` files.
- `?=` allows `make CFLAGS="..."` overrides.
- The Makefile does not add `-D_POSIX_C_SOURCE`, which is why the default build fails on strict C11 with glibc.
- `GENERATED` includes `comparaison.svg` even though the generated gnuplot script produces PNG by default.

---

### 7.21 Documentation and repository metadata

### `README.md` — 211 lines

User-facing documentation:

| Lines | Content |
|---|---|
| 1–28 | Title, feature list, three structures, rounded-average key, in-memory note. |
| 30–63 | Prerequisites: C compiler, libm, make, optional gnuplot; install examples. |
| 65–110 | Compilation: `make`, manual command (stale, missing TUI files), Windows command, `-lm` ordering, run, useful make targets. |
| 112–150 | TUI usage: screen layout, key table, theme selector, per-structure actions, comparison, ANSI-only note. |
| 152–168 | Classic console mode and its numbered main menu. |
| 170–191 | Graphs: `mesures.dat`, `mesures.gp`, sampling policy, gnuplot command, four curves. |
| 193–206 | Project organization table. |
| 208–211 | Authors: MOUSSAOUI Juba, MEDJEDOUB Chihab, BELLIL Rayane, MESSAOUDI Oussama. |

**Stale parts:** the manual gcc command omits `tui.c`, `ui.c`, `themes.c`; there is no mention of the strict-C11 `fileno` build issue; the README says “aucune bibliothèque supplémentaire” which is true for the TUI engine itself but still requires libm.

### `REPARTITION.md` — 95 lines

Proposed work split:

| Section | Content |
|---|---|
| Student A (MOUSSAOUI Juba) | `etudiant.*`, unsorted list, quicksort claim, top-k, report intro/S1, reviews B |
| Student B (MEDJEDOUB Chihab) | Sorted array, insertion, binary search, counting, deletion, top-k, `main.c` menu, S2, reviews C |
| Student C (BELLIL Rayane) | BST, duplicates, three-case deletion, traversals, freeing, S3, reviews D |
| Student D (MESSAOUDI Oussama) | Timing with `clock()`, best/worst datasets, export, gnuplot, protocol/curves, reviews A |
| Common work | Analysis/conclusion, complexities, best/worst cases |
| Day-one decisions | Common `.h` interfaces, integer key in hundredths, BST duplicate policy, array memory layout, S1 comparison |
| Planning | Three weeks: interfaces/module, deletion/top-k/tests, final measurements/report |
| Git rules | Branch per task, PR review, no direct pushes after skeleton, must compile with `-Wall -Wextra`, never force-push |

**Discrepancy:** the document mentions “tri rapide” (quicksort) for the list, but the implementation uses bubble sort (`trier_liste`). It also proposes an integer key in hundredths, while the implementation uses rounded `float` keys.

### `REPORT_EN.md` — 1231 lines

Full English academic report. Section map:

1. Overview
2. Building and running
3. Project tree
4. Data model (student, average, random generation, ownership)
5. Architecture and execution flow
6. Linked list (representation, API, algorithms, notes)
7. Sorted array (representation, API, insertion, binary search, deletion, top-k, `vider`)
8. BST (representation, invariant, API, insertion, search/count, deletion, traversals/top-k, balanced construction, notes)
9. Comparing structures (theoretical complexities, memory, sample measurements)
10. User interface (`main.c`, menus, input/validation, main loop)
11. Measurements and gnuplot (role, single dataset, shuffled order, what is measured, data format, script, limits)
12. Portability and build details
13. Example session
14. Known bugs and limitations
15. Possible improvements
16. Tests and checks
17. Division of work
18. Glossary
19. FAQ

### `REPORT_FR.md` — 1248 lines

French counterpart with the same 19-section structure. It is the authoritative French write-up; section 14 lists known bugs, section 15 improvements, section 16 tests, section 18 glossary, section 19 FAQ.

The reports are consistent with the code except where noted in §13 (stale header comment, missing includes, allocation checks, float equality, `vider` EOF, one-duplicate deletion, list order mutation, BST recursion, indicative measurements, interface inconsistencies).

### `.gitignore` — 12 lines

| Lines | Ignored |
|---|---|
| 1 | `*.exe` |
| 2 | `*.o` |
| 3 | `*.d` |
| 4 | `main` |
| 5 | `testTableau.c` |
| 6 | `.vscode/` |
| 8–12 | `mesures.dat`, `mesures.gp`, `comparaison.png`, `comparaison.svg` |

`codebase.md` is not ignored and will be tracked if committed.

---

## 8. Public API catalog

This section lists every externally visible function and macro. Static helpers are covered in the module sections above.

### 8.1 Student API (`etudiant.h` / `etudiant.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Average | `float moyenne_etudiant(etudiant *e);` | Rounded average | O(1) | Canonical key; 5 additions + `lroundf`; no null check |
| Display | `void afficher_etudiant(etudiant *e);` | — | O(1) | Console output; not used by TUI |
| Sex prompt | `Sexe saisir_sexe();` | `M` or `F` | O(1) expected | Recurses on invalid input; unused by current menus |
| Random name | `void generernom(char mot[]);` | — | O(L), L≤49 | Uppercase letters; caller must provide 50 bytes |
| Random student | `etudiant *generer_etudiant();` | Heap student or NULL | O(1) | Age 18–37, grades multiples of 0.25 |

### 8.2 Linked-list API (`liste.h` / `liste.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Create node | `liste *creeNoeud(etudiant *e);` | Node or NULL | O(1) | Stores pointer, not copy |
| Append | `liste *ajouter_liste(liste *l, etudiant *e);` | New head | O(1) empty, O(n) otherwise | Tail insertion |
| Exists | `bool etudiant_existe_l(liste *l, float val);` | true/false | O(n), O(1) best | Exact average equality |
| Count | `int nombre_moyenne(liste *l, float val);` | Count | O(n) | Scans all nodes |
| Delete | `liste *supprimer_etudiant(liste *l, float val);` | New head | O(n), O(1) head | Frees student + node; first match only |
| Sort ascending | `void trier_liste(liste *l);` | — | O(n) best, O(n²) avg/worst | Bubble sort, swaps pointers |
| Display sorted | `void afficher_liste_trie(liste *l);` | — | O(n² + n) | Sorts in place |
| Sort descending | `void trier_liste_decroissant(liste *l);` | — | O(n) best, O(n²) avg/worst | Bubble sort |
| Top-k | `void afficher_k_meilleur_etudiant(liste *l, int k);` | — | O(n² + k) | Sorts descending in place |
| Destroy | `void detruire_liste(liste **l);` | — | O(n) | Frees students and nodes; nulls head |
| Generate | `liste *generer_liste_etudiant(liste *l, int n);` | Head | O(n²) | No NULL check on generated student |

### 8.3 Sorted-array API (`tableau.h` / `tableau.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Flush line | `void vider();` | — | O(line length) | Exits on EOF |
| Init | `int InitTab(TabEtu *T, int capacite);` | 1/0 | O(1) | Forces capacity ≥ 1 |
| Sorted insert | `int InserTab(TabEtu *T, etudiant e);` | 1/0 | O(n) | Doubles capacity; shifts |
| Interactive add | `void AjoutTab(TabEtu *T);` | — | O(n) | Full form + insert |
| Binary search | `int Dichotomie(TabEtu *T, float moy, int *Debut, int *Fin);` | Index or -1 | O(log n + d) | Upper-bound OOB defect; sets duplicate range |
| Interactive search | `void RechTab(TabEtu *T);` | — | O(log n + d) | Prints all matches |
| Interactive delete | `void SuppTab(TabEtu *T);` | — | O(log n + d + n) | Lets user choose duplicate |
| Display | `void AfchTabUp(TabEtu *T);` | — | O(n) | Ascending |
| Top-k | `void TopkTab(TabEtu *T);` | — | O(k) | Reads from end |
| Random fill | `void AleaTaB(TabEtu *T);` | — | intended O(n²) | **Defective**; corrupts size/contents |
| Free | `void LibTab(TabEtu *T);` | — | O(1) | Frees array only |

### 8.4 BST API (`arbre.h` / `arbre.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Insert | `NoeudABR *inserer_abr(NoeudABR *a, etudiant e);` | New root | O(h) | Iterative; duplicates right |
| Search | `int rechercher_abr(NoeudABR *a, float moyenne);` | 1/0 | O(h) | Exact key |
| Count | `int compter_abr(NoeudABR *a, float moyenne);` | Count | O(h) along equal path | Counts all right-side duplicates |
| Top-k | `void topk_abr(NoeudABR *a, int k);` | — | O(h + k) | Reverse in-order |
| Delete | `NoeudABR *supprimer_abr(NoeudABR *a, float moyenne, int *supprime);` | New root | O(h) | Deletes one; sets flag |
| Ascending display | `void afficher_croissant_abr(NoeudABR *a);` | — | O(n) | In-order |
| Ascending fill | `int parcours_croissant_abr(NoeudABR *a, etudiant *tab);` | Count | O(n) | Caller supplies array |
| Height | `int hauteur_abr(NoeudABR *a);` | Levels | O(n) | Empty = 0 |
| Size | `int taille_abr(NoeudABR *a);` | Count | O(n) | Recursive |
| Destroy | `void detruit_arbre(NoeudABR *a);` | — | O(n) | Post-order |
| Balanced build | `NoeudABR *construire_abr_equilibre(etudiant *tab, int n);` | Root | O(n log n) | Unused; expects sorted tab |

Internal helpers: `nouveau_noeud`, `minimum_abr`, `supprimer_cle`, `topk_rec`, `equilibre_rec`. `nouveau_noeud` is non-static but undeclared in the header.

### 8.5 Measurement API (`graph.h` / `graph.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Run comparison | `void afficher_graphes(int n);` | — | Dominated by O(n²) list and O(n h) tree work across samples | Clamps n, writes files, prints summary |

Constant: `MAX_ETUDIANTS = 1000000`.

### 8.6 Classic menu API (`menu.h` / `menu.c`)

| API | Signature | Returns | Complexity | Notes |
|---|---|---|---|---|
| Clear screen | `void clear_screen(void);` | — | O(1) | ANSI `2J H` |
| Main menu | `int menu(void);` | Choice | O(1) | Prints 5 options |
| Run loop | `void lancer_menu(void);` | — | interactive | Seeds RNG, dispatches |

### 8.7 UI engine API (`ui.h` / `ui.c`)

| API | Signature | Returns | Notes |
|---|---|---|---|
| Attribute | `UiAttr ui_attr(int fg, int bg, unsigned drapeaux);` | Packed attr | `-1` = terminal default |
| Init | `void ui_init(void);` | — | Raw mode, alt screen, grid |
| Close | `void ui_close(void);` | — | Idempotent restore |
| Begin frame | `void ui_begin(void);` | — | Clears canvas |
| End frame | `void ui_end(void);` | — | Serializes and writes |
| Width | `int ui_largeur(void);` | Columns | Cached |
| Height | `int ui_hauteur(void);` | Rows | Cached |
| Default attr | `void ui_attribut_defaut(UiAttr a);` | — | Background |
| Title attr | `void ui_attribut_titre(UiAttr a);` | — | Box titles |
| Box | `void ui_box(int x, int y, int w, int h, UiAttr attr, const char *titre);` | — | UTF-8 frame |
| Text | `void ui_text(int x, int y, UiAttr attr, const char *s);` | — | Unbounded |
| Bounded text | `void ui_textn(int x, int y, int w, UiAttr attr, const char *s);` | — | Stops at width/newline |
| Formatted text | `void ui_textf(int x, int y, UiAttr attr, const char *fmt, ...);` | — | 1024-byte buffer |
| Fill | `void ui_fill(int x, int y, int w, int h, UiAttr attr, unsigned cp);` | — | Clipped per cell |
| Key | `Touche ui_key(void);` | Key struct | Blocking; Escape timeout |
| Field init | `void champ_init(Champ *c, const char *valeur, int max, bool numerique);` | — | Max 79 |
| Field key | `bool champ_key(Champ *c, Touche t);` | true on Enter | Byte-based editing |
| Field draw | `void champ_draw(int x, int y, int w, UiAttr inactif, UiAttr actif, UiAttr curseur, const Champ *c, bool focus);` | — | Scrolls horizontally |
| Parse int | `bool champ_entier(const Champ *c, int min, int max, int *out);` | true/false | Strict |
| Parse real | `bool champ_reel(const Champ *c, double min, double max, double *out);` | true/false | Accepts comma |

Macros: `UI_GRAS`, `UI_FAIBLE`, `UI_SOULIGNE`, `UI_INVERSE`, `UI_COULEUR_DEFAUT`, `UI_RGB`, `UI_ATTR`, `UI_VIDE`.

Types: `UiAttr` (`uint64_t`), `TypeTouche`, `Touche`, `Champ`.

### 8.8 Theme API (`themes.h` / implemented in `ui.c`)

| API | Signature | Returns | Notes |
|---|---|---|---|
| Count | `int themes_nombre(void);` | 9 | Number of palettes |
| Read | `const Theme *themes_lire(int index);` | Theme or 0 | Bounds-safe |
| Current | `const Theme *theme_courant(void);` | Theme | Current palette |
| Current index | `int theme_courant_index(void);` | 0..8 | — |
| Apply | `void theme_appliquer(int index);` | — | Sets current + global UI attrs |
| Find by id | `int theme_index_par_id(const char *identifiant);` | 0..8 | Unknown → 0 |
| Load | `void theme_charger_config(void);` | — | Env then file then default |
| Save | `bool theme_sauver_config(void);` | true/false | Creates directories |
| Border attr | `UiAttr at_bord(void);` | Attr | Accent |
| Title attr | `UiAttr at_titre(void);` | Attr | Accent bold |
| Text attr | `UiAttr at_texte(void);` | Attr | Text |
| Dim attr | `UiAttr at_dim(void);` | Attr | Faint |
| Selection attr | `UiAttr at_selection(void);` | Attr | Bold selection |
| OK attr | `UiAttr at_ok(void);` | Attr | Success |
| Error attr | `UiAttr at_erreur(void);` | Attr | Bold error |
| Yellow attr | `UiAttr at_jaune(void);` | Attr | Bold highlighter |
| OK band | `UiAttr at_bande_ok(void);` | Attr | Success band |
| Error band | `UiAttr at_bande_erreur(void);` | Attr | Error band |
| Active field | `UiAttr at_champ_actif(void);` | Alias selection | — |
| Inactive field | `UiAttr at_champ_inactif(void);` | Alias text | — |
| Cursor | `UiAttr at_champ_curseur(void);` | Alias selection | — |

### 8.9 TUI API (`tui.h`)

| API | Signature | Returns | Notes |
|---|---|---|---|
| Launch | `void lancer_tui(void);` | — | Runs until quit; restores terminal |

---

## 9. Algorithm and complexity reference

### 9.1 Key calculation

- 5 additions, 1 division, 1 multiplication, `lroundf`, 1 division.
- O(1), no allocation, exact same result for the same grades.
- Floats are compared with `==` throughout.

### 9.2 Linked list

| Operation | Best | Average | Worst | Space |
|---|---|---|---|---|
| Create node | O(1) | O(1) | O(1) | O(1) |
| Append | O(1) | O(n) | O(n) | O(1) |
| Search | O(1) | O(n) | O(n) | O(1) |
| Count | O(n) | O(n) | O(n) | O(1) |
| Delete | O(1) | O(n) | O(n) | O(1) |
| Bubble sort | O(n) | O(n²) | O(n²) | O(1) |
| Display sorted | O(n) | O(n²) | O(n²) | O(1) |
| Top-k | O(n²) | O(n²) | O(n²) | O(1) |
| Generate n | O(n²) | O(n²) | O(n²) | O(n) |
| Destroy | O(n) | O(n) | O(n) | O(1) |

**Why generation is O(n²):** each `ajouter_liste` walks to the tail. **Why top-k is O(n²):** full descending bubble sort, then k prints. **Why memory per student is 144 bytes:** 128-byte `etudiant` + 16-byte node, plus allocator metadata.

**Ordering:** unsorted until a sort/display/top-k call. `trier_liste` and `trier_liste_decroissant` swap only `etudiant*` values, so node identities remain stable but data moves.

### 9.3 Sorted dynamic array

| Operation | Best | Average | Worst | Space |
|---|---|---|---|---|
| Init | O(1) | O(1) | O(1) | O(capacity) |
| Insert | O(1) at end | O(n) | O(n) | O(1) amortized growth |
| Binary search | O(1) | O(log n + d) | O(log n + d) | O(1) |
| Delete | O(1) last | O(n) | O(n) | O(1) |
| Display | O(n) | O(n) | O(n) | O(1) |
| Top-k | O(k) | O(k) | O(k) | O(1) |
| Random fill | O(n²) intended | O(n²) | O(n²) | O(n) |
| Free | O(1) | O(1) | O(1) | O(1) |

**Insertion detail:** find the position by scanning from the end, shift elements right, write. Equal keys are inserted after existing equals. Growth doubles capacity, giving amortized O(1) allocation per insert.

**Search detail:** standard binary search finds some equal element, then expands both directions over the duplicate run. The expansion is O(d). The upper expansion has the OOB bug.

**Deletion detail:** shift all elements after the removed index one slot left, decrement `taille`. No per-student free (values).

**Memory:** `sizeof(etudiant)` per slot × capacity; capacity can be up to almost 2× `taille` after growth. The graph memory estimate uses `taille`, not capacity.

### 9.4 Binary search tree

| Operation | Best (balanced) | Average | Worst (degenerate) | Space |
|---|---|---|---|---|
| Insert | O(log n) | O(log n) | O(n) | O(1) |
| Search | O(1) root | O(log n) | O(n) | O(1) |
| Count | O(log n) | O(log n) | O(n) | O(1) |
| Delete | O(log n) | O(log n) | O(n) | O(1) |
| In-order traversal | O(n) | O(n) | O(n) | O(h) stack |
| Top-k | O(h + k) | O(h + k) | O(n) | O(h) stack |
| Height | O(n) | O(n) | O(n) | O(h) stack |
| Size | O(n) | O(n) | O(n) | O(h) stack |
| Destroy | O(n) | O(n) | O(n) | O(h) stack |
| Balanced build | — | O(n log n) | O(n log n) | O(n) |

**Height:** insertion is iterative and cannot overflow the stack; traversals/deletion are recursive. A degenerate tree of n nodes needs O(n) stack for those.

**Duplicate chains:** generated averages take only 401 values, so with n ≫ 401 there are long right chains of equal keys. Even though the tree over 401 distinct keys is shallow, the equal-key chains make the height large. For n = 1,000,000, a chain of a few thousand equal keys is possible, enough to stress recursion.

**Deletion cases:**

1. Leaf: free, return NULL.
2. One child: return the child.
3. Two children: find minimum of right subtree (in-order successor), copy student and key into current node, recursively delete the successor.

The flag `*supprime` is set on the first equal node found. The nested successor deletion uses a dummy flag so it does not reset the caller’s result.

### 9.5 Measurement workload

For a given maximum n:

1. Generate n random students once (`generer_jeu`).
2. Build a random permutation of indices (`melanger_indices`).
3. Choose sample sizes:
   - all 0..n if n ≤ 200;
   - 50 evenly spaced sizes if n > 200.
4. For each sample size m:
   - list: build m nodes by head insertion (untimed), time `reps` appends, free; rebuild, time `reps` searches, then `min(reps,m)` deletions, free.
   - array: build sorted base in O(m log m + m), clone and time `reps` inserts, time `reps` binary searches, clone and time `min(reps,m)` deletions.
   - tree: build by inserting m random students, time `reps` inserts, rebuild, time `reps` searches and `min(reps,m)` deletions.
5. Record milliseconds per operation and theoretical memory.
6. Print summary and write files.

`reps` decreases with m: 1000, 200, 50, 10, 3 for the tiers. This is a heuristic to keep each point measurable but not too slow.

### 9.6 Master call graph

```text
main
├── lancer_tui
│   ├── ui_init / ui_close
│   ├── theme_charger_config -> theme_appliquer -> ui_attribut_*
│   ├── peindre_accueil -> ui_* primitives
│   ├── ecran_structure
│   │   ├── InitTab / LibTab, detruire_liste, detruit_arbre
│   │   ├── vue_construire -> qsort / parcours_croissant_abr
│   │   ├── action_ajouter -> formulaire_etudiant -> ajouter_liste / InserTab / inserer_abr
│   │   ├── action_generer -> generer_etudiant + insert
│   │   ├── action_rechercher -> dialogue_reel + vue_construire
│   │   ├── action_compter -> compter_abr
│   │   ├── action_topk -> vue_construire
│   │   ├── action_supprimer -> dialogue_confirm + supprimer_* / Dichotomie
│   │   └── action_stats -> hauteur_abr / taille_abr
│   ├── ecran_comparaison
│   │   └── lancer_mesures -> afficher_graphes -> all structures
│   └── ecran_themes -> theme_appliquer / theme_sauver_config
└── lancer_menu
    ├── menu_liste -> liste API
    ├── menu_tableau -> tableau API
    ├── menu_arbre -> arbre API
    └── comparer_approches -> afficher_graphes
```

---

## 10. TUI reference

### 10.1 Screen layout

Home screen:

```text
┌ Projet-Algo ──────────────────────────────────────────────┐
│ Gestionnaire d'annuaire d'étudiants                       │
│ Trois structures, un même jeu de données       Thème: ... │
└───────────────────────────────────────────────────────────┘
┌ Menu principal ─────────────┐ ┌ À propos ─────────────────┐
│ ▶ 1. Utiliser la liste ...  │ │ Selected description      │
│   2. Utiliser le tableau... │ │ ...                       │
│   3. Utiliser l'arbre...    │ │ ...                       │
│   4. Comparer...            │ │ Key/invariant notes       │
│   5. Choisir un thème       │ │                           │
│   6. Quitter l'application  │ │                           │
└─────────────────────────────┘ └───────────────────────────┘
↑ ↓ : naviguer    Entrée / 1-6 : ouvrir    Échap / q : quitter
```

Structure workspace:

```text
┌ Annuaire ─────────────────────────────────────────────────┐
│ Liste chaînée                          42 étudiant(s)     │
└───────────────────────────────────────────────────────────┘
┌ Operations ────────┐ ┌ Données ──────────────────────────┐
│ ▶ Ajouter ...      │ │ Moyenne croissante — 42 étudiant(s)│
│   Générer ...      │ │ Tab : activer ce panneau         │
│   Afficher ...     │ │  1. NOM      PRENOM   20 ans M ...│
│   Rechercher ...   │ │     Notes : ...                   │
│   Top-k ...        │ │  2. ...                           │
│   Supprimer ...    │ │ ...                               │
│   Retour ...       │ │                        1/42       │
└────────────────────┘ └───────────────────────────────────┘
[status band]
↑ ↓ : naviguer   Tab : panneau   Entrée : action   Échap : retour
```

Comparison screen: complexity table on the left, measured table/instructions on the right; Enter opens the size dialog.

Theme selector: centered modal listing nine themes, each with four color swatches, a `●` marker for the saved theme, a description line, and key hints.

### 10.2 Key bindings by context

**Home**

| Key | Action |
|---|---|
| Up/Down | Move selection (wrap 6) |
| Enter | Open selected item |
| 1–6 | Open item directly |
| Esc / q / Ctrl-C | Quit |

**Structure workspace, menu focused**

| Key | Action |
|---|---|
| Up/Down | Move operation selection (wrap 7 or 9) |
| Enter | Execute selected operation |
| 1–7 (list/array) or 1–9 (ABR) | Execute operation directly |
| Tab / Left / Right | Focus data panel |
| PageUp/PageDown | Scroll data list by 8 |
| Esc / q / Ctrl-C | Leave workspace |

**Structure workspace, data panel focused**

| Key | Action |
|---|---|
| Up/Down | Move selected student |
| PageUp/PageDown | Move by 8 |
| Tab / Left / Right | Focus operation menu |
| Enter | Execute selected operation |
| Esc / q / Ctrl-C | Leave workspace |

**Modal text/number dialog**

| Key | Action |
|---|---|
| Printable ASCII | Edit field |
| Left/Right/Home/End | Move cursor |
| Backspace/Delete | Edit |
| Enter | Validate; invalid input shows an inline error and stays |
| Esc | Cancel |

**Student form**

| Key | Action |
|---|---|
| Tab / Down | Next field |
| Up | Previous field |
| Left/Right on sex | Toggle M/F |
| Space / m / M / f / F on sex | Toggle |
| Enter | Next field; on last grade, validate and submit |
| Esc | Cancel |

**Confirmation dialog**

| Key | Action |
|---|---|
| Left | Select “Non” |
| Right | Select “Oui” |
| Enter | Confirm current choice |
| Esc | Cancel |

**Theme selector**

| Key | Action |
|---|---|
| Up/Down | Move hover; theme previews live |
| 1–9 | Jump to theme |
| Enter | Apply and save |
| Esc / q / Ctrl-C | Restore saved theme and return |

**Comparison screen**

| Key | Action |
|---|---|
| Enter | Open max-size dialog, then run measurements |
| Esc / q / Ctrl-C | Return to home |

**Message dialog:** Enter, Esc, `q`, or Ctrl-C closes.

### 10.3 Action mapping

| Visible index | List/array action | ABR action |
|---:|---|---|
| 0 | Add student | Add student |
| 1 | Generate random | Generate random |
| 2 | Display sorted | Display sorted |
| 3 | Search by average | Search by average |
| 4 | Top-k | Count by average |
| 5 | Delete by average | Top-k |
| 6 | Back | Delete by average |
| 7 | — | Height/size stats |
| 8 | — | Back |

List/array use `ITEMS_COURTS = {0,1,2,3,5,6,8}` to skip the count and stats actions. The ABR uses indices directly.

### 10.4 Dialog sizes and layout

| Dialog | Size | Contents |
|---|---|---|
| Integer/reals | 54×8 | Label, 50-column field, error/hint |
| Message | max 80 wide, n+5 high | Up to 10 lines, first yellow |
| Confirmation | max 80 wide, n+8 high | Up to 8 lines, Yes/No buttons |
| Student form | 64×16 | 9 labeled fields, error/hint |
| Theme selector | 62×(9+7)=62×16 | 9 rows, swatches, description, hint |
| Measurement progress | 56×7 | Point count, warning |

All dialogs are centered and clamped to the terminal.

### 10.5 TUI state machine

`EtatStructure` fields and transitions:

- `type`: fixed at workspace creation.
- `l`, `t`, `a`: only the active one is used.
- `vue`: rebuilt after every mutation and after display/search/top-k.
- `choix_menu`: 0..6 or 0..8; changed by menu navigation/digits.
- `ligne`: selected view row; clamped at draw time.
- `debut`: first visible row; adjusted at draw time.
- `panneau_donnees`: toggled by Tab/Left/Right; determines whether Up/Down scrolls rows or menu.
- `message`, `erreur`: set by actions; displayed as a full-width band.

`EtatComparaison`:

- `n`: requested maximum, default 1000.
- `dernier_n`: last row read from `mesures.dat`.
- `resultat`: whether at least one row parsed.
- `valeur[12]`: three values for each of insertion/search/deletion/memory.
- `message`: error/success text.

### 10.6 TUI minimum size and clipping

- Minimum 62×18; below that, every screen calls `avertir_taille()` and draws only the warning.
- `ui_textn` clips to both the requested width and the screen width.
- The structure data panel uses a wide format when `pw >= 62` and a compact format otherwise.
- Names are truncated by codepoint count with `borner_utf8`.
- Long messages are clipped to the band width.

---

## 11. Theme system and configuration

### 11.1 Built-in themes

Colors are `0xRRGGBB`; `D` means `UI_COULEUR_DEFAUT` (-1, terminal default).

| # | Name | ID | Background | Text | Dim | Accent | Sel bg | Sel text | Error | OK | Yellow |
|---:|---|---|---|---|---|---|---|---|---|---|---|
| 0 | Défaut | `defaut` | D | E5E5E5 | E5E5E5 | 00CDCD | 00CDCD | 000000 | CD0000 | 00CD00 | E5E500 |
| 1 | Catppuccin Mocha | `catppuccin-mocha` | 1E1E2E | CDD6F4 | A6ADC8 | CBA6F7 | CBA6F7 | 1E1E2E | F38BA8 | A6E3A1 | F9E2AF |
| 2 | Catppuccin Latte | `catppuccin-latte` | EFF1F5 | 4C4F69 | 6C6F85 | 8839EF | 8839EF | EFF1F5 | D20F39 | 40A02B | DF8E1D |
| 3 | Tokyo Night | `tokyo-night` | 1A1B26 | C0CAF5 | 565F89 | 7AA2F7 | 7AA2F7 | 1A1B26 | F7768E | 9ECE6A | E0AF68 |
| 4 | Argonaut | `argonaut` | 0E141B | D6DEEB | 63707E | 7FDBCA | 7FDBCA | 0E141B | F07178 | ADDB67 | FFDB60 |
| 5 | Dracula | `dracula` | 282A36 | F8F8F2 | 6272A4 | BD93F9 | BD93F9 | 282A36 | FF5555 | 50FA7B | F1FA8C |
| 6 | Rosé Pine | `rose-pine` | 191724 | E0DEF4 | 6E6A86 | C4A7E7 | C4A7E7 | 191724 | EB6F92 | EBBCBA | F6C177 |
| 7 | Gruvbox Dark | `gruvbox-dark` | 282828 | EBDBB2 | 928374 | FABD2F | FABD2F | 282828 | FB4934 | B8BB26 | FABD2F |
| 8 | Solarized Dark | `solarized-dark` | 002B36 | 839496 | 586E75 | 268BD2 | 268BD2 | FDF6E3 | DC322F | 859900 | B58900 |

Descriptions (French):

| # | Description |
|---:|---|
| 0 | “Schème d'origine, fond du terminal.” |
| 1 | “Pastel sombre et velouté, le plus populaire.” |
| 2 | “Version claire et douce de Catppuccin.” |
| 3 | “Bleu nuit profond, accents néon doux.” |
| 4 | “Sombre et marin, turquoise caractéristique.” |
| 5 | “Contraste fort, violet et rose électrique.” |
| 6 | “Élégant et feutré, mauve poudré.” |
| 7 | “Chaleureux et rétro, jaunes orangés.” |
| 8 | “Le classique à faible contraste scientifiquement fondé.” |

### 11.2 Semantic mapping

| Semantic attribute | Field(s) used | Style |
|---|---|---|
| `at_bord` | accent on theme background | normal |
| `at_titre` | accent on theme background | bold |
| `at_texte` | text on theme background | normal |
| `at_dim` | dim on theme background | faint |
| `at_selection` | selection text on selection background | bold |
| `at_ok` | ok on theme background | normal |
| `at_erreur` | error on theme background | bold |
| `at_jaune` | yellow on theme background | bold |
| `at_bande_ok` | selection text on ok background | bold |
| `at_bande_erreur` | selection text on error background | bold |
| `at_champ_actif` | selection | bold |
| `at_champ_inactif` | text | normal |
| `at_champ_curseur` | selection | bold |

`theme_appliquer` additionally sets the global canvas background to `text/fond` and the box title attribute to `jaune/fond` bold.

### 11.3 Configuration file

**Location:**

- POSIX: `$XDG_CONFIG_HOME/projet-algo/theme`, else `$HOME/.config/projet-algo/theme`.
- Windows: `%APPDATA%/projet-algo/theme`, else `%USERPROFILE%/.config/projet-algo/theme`.

**Format:** one line containing the theme identifier, e.g.:

```text
catppuccin-mocha
```

**Load precedence:**

1. `PROJET_ALGO_THEME` environment variable (identifier).
2. Config file.
3. Theme 0 (`defaut`) if neither is available or the identifier is unknown.

**Save:** `theme_sauver_config` recursively creates the directory, writes the current identifier + newline. It is called only when the user presses Enter in the theme selector. Escape restores the previously saved theme without writing.

**Live preview:** moving the selection calls `theme_appliquer(sel)` on every key, which changes the global default and title attrs; the next frame redraws everything, including the home background behind the modal. Enter saves; Escape re-applies the saved index.

### 11.4 Color fallback

The UI engine emits truecolor (24-bit) when it detects support, otherwise 256-color, otherwise 8-color. Detection is heuristic (`COLORTERM`, `TERM`, Windows console mode). Themes remain readable in fallback because the renderer maps each RGB to the nearest available palette entry. Grayscale in 256-color mode maps to the color cube, not the grayscale ramp.

---

## 12. Measurement pipeline and output formats

### 12.1 How to run

- TUI: home → “Comparer les trois approches” → Enter → enter max n (1..1,000,000). The screen shows the last measured point.
- Classic: main menu → 4 → read theory → Enter → enter max n → measurements → back.
- Direct C call: `afficher_graphes(n)`.

### 12.2 Sampling

| Condition | Measured sizes |
|---|---|
| n ≤ 200 | Every integer 0, 1, …, n (n+1 points) |
| n > 200 | 50 points: `floor(i*n/49)` for i=0..49; includes 0 and n |

### 12.3 Repetitions

| n | reps |
|---|---|
| < 100 | 1000 |
| < 1000 | 200 |
| < 10000 | 50 |
| < 100000 | 10 |
| ≥ 100000 | 3 |

Deletion repetitions = `min(reps, n)`.

### 12.4 `mesures.dat`

Whitespace-separated, `#` comments. Columns:

| Column | Meaning | Unit |
|---:|---|---|
| 1 | n (number of students in the base dataset) | count |
| 2 | List insertion time per operation | ms |
| 3 | Array insertion time per operation | ms |
| 4 | Tree insertion time per operation | ms |
| 5 | List search time per operation | ms |
| 6 | Array search time per operation | ms |
| 7 | Tree search time per operation | ms |
| 8 | List deletion time per operation | ms |
| 9 | Array deletion time per operation | ms |
| 10 | Tree deletion time per operation | ms |
| 11 | List theoretical memory | KiB |
| 12 | Array theoretical memory | KiB |
| 13 | Tree theoretical memory | KiB |

Header example:

```text
# Croissance des operations pour n = 0 a 1000
# n liste_ins tableau_ins arbre_ins liste_rech tableau_rech arbre_rech liste_sup tableau_sup arbre_sup liste_mem tableau_mem arbre_mem
# temps moyens par operation en millisecondes (ms), memoire en Ko
0 0.000000000 ...
```

One line per sampled size.

### 12.5 `mesures.gp`

Generated script:

- `set terminal pngcairo size 1200,900 enhanced`
- `set output 'comparaison.png'`
- whitespace data separator
- legend top left, grid, x label
- `set multiplot layout 2,2` with a title including max n
- four subplots:
  1. insertion: columns 2,3,4
  2. search: columns 5,6,7
  3. deletion: columns 8,9,10
  4. memory: columns 11,12,13
- three line series per subplot: Liste (blue), Tableau (orange), Arbre (green), linewidth 2
- `unset multiplot`

Run:

```sh
gnuplot mesures.gp
# produces comparaison.png
```

### 12.6 Measurement caveats

- `clock()` is CPU time; results are educational, not scientific.
- No compiler optimization is forced (`-O0` by default); relative trends still show.
- One run per point; no median, standard deviation, or warm-up.
- Setup time is excluded, operation time included.
- The list append measurement includes the O(n) tail walk each time.
- The array binary search includes duplicate expansion and the upper-bound bug.
- Tree shape depends on random insertion order and duplicate chains.
- Memory is theoretical; it ignores allocator overhead and array spare capacity.
- The TUI suppresses graph stdout via `/dev/null`/`NUL`; errors are detected only by reading `mesures.dat`.
- If a previous `mesures.dat` exists and the new write fails, the TUI may show stale results.

---

## 13. Known bugs, limitations, and inconsistencies

### 13.1 Correctness defects

**B1 — `AleaTaB` corrupts the sorted array (classic array menu option 2).**

Location: `tableau.c:182–201`, specifically lines 191–192. It sets `T->taille = n` and `T->capacite = n` before inserting anything. `InserTab` then starts at index `n-1`, which is uninitialized, and inserts on top of garbage. The final size is typically `2n` and the array contains uninitialized/blank entries. Verified with n=3: six rows displayed, three empty on a fresh page. The TUI path does not use this function and is safe.

**B2 — `Dichotomie` reads past the end of the array.**

Location: `tableau.c:87`. The loop condition `i + 1 >= 0` is always true for nonnegative `i`; it should be `i + 1 < T->taille`. Searching for the maximum average can read `Tab[T->taille]` and beyond. Affects classic search/delete and graph search/deletion timings. The lower bound at line 91 is correct.

**B3 — `nouveau_noeud` dereferences NULL after a failed allocation.**

Location: `arbre.c:6–18`, lines 8–13. It prints an error but continues to `n->e = e`. Should return NULL and callers should handle it. Any tree insertion can crash under memory exhaustion.

**B4 — `generer_liste_etudiant` does not check `generer_etudiant()`.**

Location: `liste.c:210–216`, line 212. A NULL student would be stored in a node and later dereferenced. Rare (OOM) but real.

**B5 — Exact `float` equality.**

Locations: `liste.c:46/65/82/90`, `tableau.c:85/87/91/96`, `arbre.c:54/71/74`, `tui.c:417/422/805/820`, etc. All keys are rounded by the same function, so it works for consistent data, but comparing floats with `==` is fragile. The reports recommend an integer key in hundredths. External float input or future changes to `moyenne_etudiant` could break equality.

**B6 — `vider()` exits the program on EOF.**

Location: `tableau.c:6–10`, line 9. With redirected input, an unexpected EOF terminates the process with `EXIT_FAILURE` instead of returning an error to the caller. Test scripts must supply every newline.

**B7 — `saisir_sexe` unbounded recursion.**

Location: `etudiant.c:32–43`, line 42. Every invalid character recurses. A long invalid stream can overflow the stack; EOF is not handled. Not used by current menus.

**B8 — `generernom` has no destination capacity.**

Location: `etudiant.c:45–51`. It writes up to 50 bytes. All current callers pass `char[50]`, but the API cannot validate a caller’s buffer.

**B9 — Only one duplicate is deleted per call.**

Locations: all three deletion APIs. This is documented as a design choice, but users may expect all students with the average to be removed. The array classic delete lets the user choose one duplicate; the list and tree delete the first one found.

**B10 — Tree recursion depth.**

Locations: `supprimer_cle`, `topk_rec`, `hauteur_abr`, `taille_abr`, `parcours_croissant_abr`, `detruit_arbre`, `equilibre_rec`. A degenerate tree (long duplicate chain or sorted insertion) can overflow the call stack. Insertion and search are iterative.

**B11 — Tiny BST key space amplifies duplicates.**

Generated grades are multiples of 0.25, so averages are multiples of 0.05: only 401 distinct generated keys. With n much larger than 401, equal-key right chains dominate height, making the tree effectively a set of chains. This is why duplicate handling is central and why tree height can grow far beyond log₂(401).

**B12 — `Dichotomie` returns an arbitrary equal element, not the first.**

Location: `tableau.c:94` returns `milieu`. Callers that need the first duplicate must use `*DebutMoy`; the TUI does, but the graph’s `supprimer_tableau` deletes `idx`. Removing any duplicate still preserves order, so this is not incorrect, but it is an inconsistent contract.

**B13 — `action_generer` reports n generated even if it stopped early.**

Location: `tui.c:720–747`. If allocation fails inside the loop, the final message still says `%d étudiant(s) généré(s)` with the original n. The classic tree menu correctly prints the actual count `i`.

**B14 — `action_supprimer` dead variable.**

Location: `tui.c:857–858`: `ok = supprime; (void)ok;` has no effect. Harmless.

**B15 — `AleaTaB` error text is copy/pasted.**

Location: `tableau.c:188`: “Numero invalide !” is printed for an invalid count, not a number.

### 13.2 Build, portability, and environment

**B16 — Default `make` fails with strict C11 on glibc.**

Location: `Makefile:13` (`-std=c11`) and `tui.c:38/1067` (`fileno`). Verified. Use `-std=gnu11` or `-D_POSIX_C_SOURCE=200809L`. The README does not mention this.

**B17 — README manual build omits TUI sources.**

Location: `README.md:78–87`. The command excludes `tui.c`, `ui.c`, `themes.c`, so linking fails on `lancer_tui`. The Makefile is correct.

**B18 — `liste.h` is not self-contained.**

Location: `liste.h:4–19`. Uses `etudiant` and `bool` without including `"etudiant.h"` or `<stdbool.h>`. Current translation units include them first. A new file that includes `liste.h` first fails.

**B19 — `themes.c` uses a GCC-specific attribute.**

Location: `themes.c:10` (`__attribute__((unused))`). Fine with GCC/Clang/MinGW, not portable to MSVC. Omit the file or use a portable annotation.

**B20 — Terminal assumption.**

`ui_init` does not verify that stdin is a TTY. If stdin is a pipe/file, `tcgetattr` fails and the TUI may still enter the alternate screen and then misbehave. `ui_key` returns Escape on EOF, which tends to quit.

**B21 — No signal cleanup.**

`ui_close` is registered with `atexit`, so normal exits restore the terminal. `SIGINT` is disabled in raw mode and delivered as a byte, but `SIGTERM`, `SIGSEGV`, etc. can leave the terminal in raw mode/alternate screen. A signal handler or `stty sane` recovery would help.

**B22 — Windows code paths were not verified in this environment.**

`ui.c` and `tui.c` contain `_WIN32` branches (console modes, code pages, `_getch`, `_dup`, `NUL`). This checkout was built and tested on Linux only.

**B23 — `ui.c` silently ignores output-buffer allocation failure.**

`reserver` returns without resizing; `ajouter` drops the write. A frame may be truncated rather than crashing. Acceptable for a TUI but not ideal.

**B24 — `ui_init` uses a 60 ms Escape timeout.**

A lone Escape takes up to 60 ms to register. This is standard but noticeable.

**B25 — UTF-8 width is one cell per codepoint.**

`ui_text`/`champ_draw` assume each codepoint occupies one terminal cell. Combining marks and wide East Asian characters will misalign. The project’s generated data and French accents are single-width in typical terminals.

**B26 — Text fields are ASCII-only.**

`champ_key` rejects codepoints outside 32..126, and `champ_draw` indexes bytes. This avoids byte/cursor mismatch but prevents typing accented names in the TUI.

**B27 — Classic `clear_screen` emits ANSI even when redirected.**

Captured classic output contains `ESC[2JESC[H`. Scripts must strip escapes or use a terminal.

**B28 — No persistence.**

All student data is lost on exit. Only the theme is saved.

### 13.3 Design and documentation inconsistencies

**B29 — Stale `arbre.h` comment.**

Lines 8–11 say the key is the sum of grades (integer = 5 × average), but `cle` stores the rounded average. The report flags this.

**B30 — `REPARTITION.md` says quicksort, code uses bubble sort.**

`trier_liste`/`trier_liste_decroissant` are bubble sort, not quicksort.

**B31 — `REPARTITION.md` proposes integer hundredths, code uses float.**

The key is a rounded `float`, with the equality caveats above.

**B32 — `construire_abr_equilibre` is dead code.**

Declared and implemented, never called. It also depends on a sorted input array for balance.

**B33 — `nouveau_noeud` is non-static but not in the header.**

It has external linkage but no public declaration. A `-Wmissing-prototypes` build would warn.

**B34 — Array interactive form duplicates menu form code.**

`AjoutTab` and `menu.c:saisir_etudiant` implement nearly identical prompts/validation. A shared input function would avoid divergence (e.g. age upper bound).

**B35 — Graph has a private non-interactive array delete.**

`graph.c:supprimer_tableau` duplicates `SuppTab`’s shift logic because `SuppTab` is interactive. A public `SuppTabMoyenne(TabEtu*, float)` would be cleaner.

**B36 — TUI display title says “triés” but action is ascending.**

`MENU_STRUCT[2]` is “Afficher les étudiants (triés)”; the view title says “Moyenne croissante.” Fine, but slightly inconsistent.

**B37 — `total_etudiants` is O(n) for list/tree on every frame.**

At very large n, merely opening/navigating the structure screen becomes expensive. Caching the count would help. `taille_abr` is itself recursive and can stress the stack.

**B38 — Theme save failures are ignored.**

`ecran_themes` ignores the boolean returned by `theme_sauver_config`; the user sees no error if the config directory is not writable.

**B39 — Measurement output may be stale.**

If `afficher_graphes` fails to write but an old `mesures.dat` exists, the TUI reads the old file and may print a success message. `afficher_graphes` has no return status.

**B40 — `ui_end` does not clear the last screen row explicitly beyond writing every cell.**

It positions and erases each row it draws, which covers the full terminal height from the cached grid. If the terminal shrinks between `ui_begin` and `ui_end`, old rows may remain until the next resize/redraw. Minor.

**B41 — The graph memory estimate for the array ignores capacity.**

It uses `taille`, not `capacite`; after doubling, actual allocated memory can be nearly twice the reported value. The list estimate also ignores allocator metadata.

**B42 — The list memory estimate assumes one allocation per student plus one node.**

Actual `malloc` overhead and alignment can add tens of percent. The numbers are comparative, not exact.

**B43 — `mesurer_point` divides by `reps` even if the insertion loop broke early.**

If `malloc` fails mid-loop, the average is computed over fewer operations than `reps`; the result underestimates. OOM during benchmarking is rare but possible at n=1,000,000.

**B44 — `clock()` resolution and CPU-time semantics.**

Short operations at small n may be below the clock granularity even with 1000 repetitions; results at n=0..10 can be noisy/zero.

**B45 — No `-O2` in default CFLAGS.**

Measurements reflect unoptimized code. The report lists building with `-O2` as a possible improvement.

**B46 — The TUI comparison default n=1000.**

Entering the screen and pressing Enter immediately accepts the default n=1000, i.e. 50 sample points, which can still take a while; the size dialog is the actual confirmation, so this is intentional.

**B47 — `main` silently ignores unknown arguments.**

Only `--classic` and `-c` are recognized. Anything else starts the TUI; there is no `--help`/`--version`.

**B48 — README claims compile with `gcc -Wall -Wextra -std=c11` without warnings.**

The current strict build fails on `fileno`; the claim is stale with respect to the TUI commit.

---

## 14. Testing and verification

### 14.1 Build

```sh
make clean
make CFLAGS="-Wall -Wextra -std=gnu11"
```

Expected: ten object files, `main` linked with `-lm`. Optionally:

```sh
make clean
make CFLAGS="-Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L"
```

Default `make` currently fails (see B16).

### 14.2 Classic smoke test

From the README, adapted:

```sh
printf '1\n2\n3\n\n3\n\n7\n2\n2\n3\n\n3\n\n7\n3\n2\n3\n\n3\n\n9\n5\n' | ./main --classic
```

This opens each submenu, generates three students, displays them, returns, and quits. Blank lines satisfy `attendre_entree`.

**Warning:** the array submenu’s option 2 (`AleaTaB`) is defective; the smoke test will display extra garbage rows. Use the TUI for a clean array generation test, or fix `AleaTaB`.

### 14.3 TUI manual checklist

- Launch `./main` in a terminal at least 62×18.
- Navigate home with arrows, open each structure.
- Add a student via the form; verify name/age/sex/notes validation.
- Generate 10–100 students; verify count and display.
- Search an existing average and an absent average.
- Top-k with k < n, k = n, k > n.
- Delete an existing average (confirm No, then Yes) and an absent one.
- BST: count duplicates, show height/size, delete a duplicate.
- Comparison: run n=100 or n=500; verify `mesures.dat` and `mesures.gp`.
- Themes: hover all nine, press Escape (restore), reopen and press Enter (save), restart to verify persistence.
- Resize the terminal below 62×18 and verify the warning.
- Quit with Escape, `q`, and Ctrl-C; verify terminal restoration.

### 14.4 Sanitizers

```sh
gcc -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -std=gnu11 -o main_asan \
    main.c menu.c tui.c ui.c themes.c graph.c \
    etudiant.c liste.c tableau.c arbre.c -lm
```

Suggested runs:

- Classic list/array/tree add/search/delete.
- Generate in each structure and display.
- Comparison with n=500 or n=1000.
- Specifically test `Dichotomie` for the maximum present average to expose B2.

ASan may report the `Dichotomie` OOB read; that is a real defect, not a sanitizer false positive.

### 14.5 Graph test

```sh
printf '4\n\n500\n\n5\n' | ./main --classic
ls -l mesures.dat mesures.gp
gnuplot mesures.gp
file comparaison.png
```

Expected:

- 50 points above 200, 201 points at n=500? No: n=500 > 200, so exactly 50 rows plus comments.
- `mesures.dat` has 13 columns.
- `mesures.gp` is a 2×2 multiplot.
- `comparaison.png` is 1200×900 if gnuplot and pngcairo are installed.

### 14.6 Edge cases

| Case | Expected |
|---|---|
| n=1 comparison | Two sample sizes (0 and 1); no divide by zero |
| Empty structure display | “empty” message / empty view |
| Search absent average | Not found message, no crash |
| Delete absent average | Not found message, no mutation |
| Top-k k > n | Clamped to n |
| Top-k k ≤ 0 | Rejected by dialogs/classic validation |
| Duplicate averages | All display; count works; one deleted per action |
| n=1,000,000 | Clamped/allowed; may take minutes and lots of RAM |
| Empty name in TUI form | Validation error |
| Age 0/121 in TUI | Validation error |
| Note outside 0..20 | Validation error |
| Comma decimal in TUI | Accepted (`champ_reel`) |
| Escape in modal | Cancels without mutation |
| Raw mode exit | Terminal restored |

### 14.7 Theme persistence test

```sh
PROJET_ALGO_THEME=dracula ./main
# verify Dracula is active; Esc/q to quit
./main
# if you saved a theme in the selector, it is restored
```

Config file:

```sh
cat "${XDG_CONFIG_HOME:-$HOME/.config}/projet-algo/theme"
```

### 14.8 Non-regression after changes

- Compile with `-Wall -Wextra` and fix warnings.
- Run classic smoke test and TUI checklist.
- Run the graph with n=500 and compare row count/columns.
- Check for leaks with ASan/Valgrind on normal exits.
- Verify `liste.h` still compiles in a standalone translation unit if you add includes.

---

## 15. Glossary

| Term | Meaning |
|---|---|
| **ABR** | *Arbre binaire de recherche* — binary search tree. |
| **Average/key** | Rounded mean of the five grades, the comparison key everywhere. |
| **Cell** | One screen position: a Unicode codepoint + `UiAttr`. |
| **Classic mode** | The numbered stdout/stdin menu (`--classic`/`-c`). |
| **Duplicate range** | Contiguous run of equal averages in the sorted array. |
| **`etudiant`** | Student record (name, first name, age, sex, five grades). |
| **Gnuplot** | External plotting program used to turn `mesures.gp` into an image. |
| **`h`** | Height of the BST in levels (empty = 0). |
| **Le rendu** | The one-write serialization of the logical canvas in `ui_end`. |
| **Liste chaînée** | Singly linked list, unsorted, append at tail. |
| **`mesures.dat`** | Whitespace-separated benchmark data, 13 columns. |
| **`mesures.gp`** | Generated gnuplot script for a 2×2 multiplot. |
| **Modal** | Centered dialog drawn over the current screen. |
| **`NoeudABR`** | BST node containing a student value, cached key, left/right pointers. |
| **`TabEtu`** | Dynamic array with `E`, `taille`, `capacite`. |
| **TUI** | Text user interface — full-screen ANSI keyboard-driven interface. |
| **`UiAttr`** | 64-bit packed foreground/background/flags attribute. |
| **`Vue`** | TUI display copy of students, independent of the data structure. |
| **Worst case** | For the list: reverse-sorted or absent element; for the array: insert/delete at front; for the BST: degenerate height. |

---

## Appendix A — Quick file-to-symbol index

| File | Main symbols |
|---|---|
| `main.c` | `main` |
| `etudiant.h` | `Sexe`, `etudiant`, `moyenne_etudiant`, `afficher_etudiant`, `saisir_sexe`, `generernom`, `generer_etudiant` |
| `etudiant.c` | Same functions |
| `liste.h` | `liste`, list API |
| `liste.c` | `creeNoeud`, `ajouter_liste`, `etudiant_existe_l`, `nombre_moyenne`, `supprimer_etudiant`, `trier_liste`, `afficher_liste_trie`, `trier_liste_decroissant`, `afficher_k_meilleur_etudiant`, `detruire_liste`, `generer_liste_etudiant` |
| `tableau.h` | `TabEtu`, array API |
| `tableau.c` | `vider`, `InitTab`, `InserTab`, `AjoutTab`, `Dichotomie`, `RechTab`, `SuppTab`, `AfchTabUp`, `TopkTab`, `AleaTaB`, `LibTab` |
| `arbre.h` | `NoeudABR`, BST API |
| `arbre.c` | `nouveau_noeud`, `inserer_abr`, `rechercher_abr`, `compter_abr`, `minimum_abr`, `supprimer_cle`, `supprimer_abr`, `afficher_croissant_abr`, `parcours_croissant_abr`, `topk_rec`, `topk_abr`, `hauteur_abr`, `taille_abr`, `detruit_arbre`, `equilibre_rec`, `construire_abr_equilibre` |
| `graph.h` | `MAX_ETUDIANTS`, `afficher_graphes` |
| `graph.c` | `comparer_ref`, `generer_jeu`, `melanger_indices`, `construire_tailles`, `repetitions`, `ecoule_ms`, `construire_liste_rapide`, `construire_tableau_trie`, `copier_tableau`, `construire_arbre`, `supprimer_tableau`, `mesurer_point`, `afficher_barres`, `afficher_resume`, `ecrire_donnees`, `ecrire_script`, `ecrire_fichiers_gnuplot`, `afficher_graphes` |
| `menu.h` | `clear_screen`, `menu`, `lancer_menu` |
| `menu.c` | Same + static submenus/helpers |
| `ui.h` | `UiAttr`, flags, `TypeTouche`, `Touche`, `Champ`, UI API |
| `ui.c` | Canvas, colors, UTF-8, keys, fields, theme implementation, config |
| `themes.h` | `Theme`, theme API, semantic attrs |
| `themes.c` | Dummy symbol only |
| `tui.h` | `lancer_tui` |
| `tui.c` | `EtatStructure`, `Vue`, `EtatComparaison`, menus, dialogs, actions, screens |
| `Makefile` | Build targets |
| `README.md` | User guide |
| `REPARTITION.md` | Work split proposal |
| `REPORT_EN.md` | English report |
| `REPORT_FR.md` | French report |
| `.gitignore` | Ignored build/generated files |

---

## Appendix B — One-page execution summary

1. `main` reads arguments; `--classic`/`-c` selects `lancer_menu`, otherwise `lancer_tui`.
2. The TUI initializes raw terminal mode, loads the theme, seeds `rand`, and enters the six-item home loop.
3. A structure workspace owns one of `liste`, `TabEtu`, or `NoeudABR`; every action mutates it and rebuilds a sorted `Vue` for display.
4. The classic menu owns one structure at a time inside each submenu and uses the interactive helpers in `tableau.c` for the array.
5. The average is computed by `moyenne_etudiant`, rounded with `lroundf`, and used as the key for sorting, searching, deleting, and BST ordering.
6. The list appends at the tail, searches linearly, sorts with bubble sort, and top-ks by sorting descending.
7. The array stays sorted ascending, inserts by shifting, searches by binary search + duplicate expansion, deletes by shifting, and top-ks from the end.
8. The BST keeps smaller keys left and greater-or-equal keys right; it searches iteratively, traverses in-order, top-ks in reverse in-order, and deletes with the three standard cases.
9. The comparison screen calls `afficher_graphes`, which builds one random dataset, samples sizes (all 0..n up to 200, otherwise 50 points), times representative operations, prints a terminal summary, and writes `mesures.dat` + `mesures.gp`.
10. Gnuplot is external: the user runs `gnuplot mesures.gp` to produce `comparaison.png`.
11. The theme selector previews palettes live; Enter saves the identifier to `~/.config/projet-algo/theme` (or `%APPDATA%`), Escape restores.
12. All student data is in memory only; `LibTab`, `detruire_liste`, and `detruit_arbre` release it on exit.

---

*End of codebase.md.*

