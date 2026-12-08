/*
 * tui.c — interface plein ecran du gestionnaire d'annuaire.
 *
 * Couches :
 *   - ui.c     : canevas, clavier, champs de saisie ;
 *   - tui.c    : ecrans, fenetres modales et adaptation des operations
 *                aux structures de donnees du projet.
 *
 * Les fonctions historiques (menu.c, tableau.c, ...) qui ecrivent sur stdout
 * ne sont pas modifiees : les ecrans construisent leurs propres vues a partir
 * des API non interactives des structures.
 */

#include <ctype.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
  #include <io.h>
  #define DEVNULL "NUL"
  #define DUP _dup
  #define DUP2 _dup2
  #define OPEN _open
  #define CLOSE _close
  #define FILENO _fileno
#else
  #include <unistd.h>
  #define DEVNULL "/dev/null"
  #define DUP dup
  #define DUP2 dup2
  #define OPEN open
  #define CLOSE close
  #define FILENO fileno
#endif

#include "tui.h"
#include "themes.h"
#include "ui.h"

#include "arbre.h"
#include "etudiant.h"
#include "graph.h"
#include "liste.h"
#include "tableau.h"

/* ---------- palette semantique (theme courant, voir themes.c) ---------- */

#define C_BORD    at_bord()
#define C_TITRE   at_titre()
#define C_TEXTE   at_texte()
#define C_DIM     at_dim()
#define C_SELECT  at_selection()
#define C_OK      at_ok()
#define C_ERREUR  at_erreur()
#define C_JAUNE   at_jaune()

typedef void (*Peintre)(void *);

/* ---------- donnees partagees ---------- */

typedef enum { STR_LISTE, STR_TABLEAU, STR_ABR } Structure;

typedef struct {
    etudiant *donnees;
    int n;
    char titre[100];
} Vue;

typedef struct {
    Structure type;
    liste *l;
    TabEtu t;
    NoeudABR *a;
    bool tableau_initialise;

    Vue vue;
    int choix_menu;
    int ligne;
    int debut;
    bool panneau_donnees;
    char message[180];
    bool erreur;
} EtatStructure;

typedef struct {
    int n;
    int dernier_n;
    bool resultat;
    double valeur[12];
    char message[180];
} EtatComparaison;

static int total_etudiants(const EtatStructure *st) {
    if (st->type == STR_LISTE) {
        int n = 0;
        liste *p;
        for (p = st->l; p; p = p->suivant) n++;
        return n;
    }
    if (st->type == STR_TABLEAU) return st->t.taille;
    return taille_abr(st->a);
}

static const char *MENU_PRINCIPAL[6] = {
    "Utiliser la liste chaînée",
    "Utiliser le tableau trié",
    "Utiliser l'arbre binaire de recherche (ABR)",
    "Comparer les trois approches",
    "Choisir un thème",
    "Quitter l'application"
};

static const char *MENU_STRUCT[9] = {
    "Ajouter un étudiant",
    "Générer des étudiants aléatoires",
    "Afficher les étudiants (triés)",
    "Rechercher par moyenne",
    "Compter les étudiants d'une moyenne",
    "Afficher les k meilleurs étudiants",
    "Supprimer par moyenne",
    "Hauteur et taille de l'arbre",
    "Retour au menu principal"
};

static const int ITEMS_COURTS[7] = {0, 1, 2, 3, 5, 6, 8};

static const char *NOM_STRUCT[3] = {
    "Liste chaînée",
    "Tableau trié",
    "Arbre binaire de recherche (ABR)"
};

static const char *DESCRIPTION[6] = {
    "Liste simplement chaînée, non triée.\n"
    "Insertion en queue O(n), recherche O(n).\n"
    "Le tri complet coutte O(n^2).",
    "Tableau maintenu trié par moyenne.\n"
    "Insertion O(n) avec decalage,\n"
    "recherche dichotomique O(log n).",
    "Arbre binaire de recherche indexe sur\n"
    "la moyenne. Hauteur h : O(log n) si\n"
    "equilibre, O(n) dans le pire cas.",
    "Mesures reelles des trois structures\n"
    "sur un meme jeu de donnees, puis\n"
    "export des courbes pour gnuplot.",
    "Aperçu en direct des palettes\n"
    "intégrées : Catppuccin, Tokyo Night,\n"
    "Argonaut, Dracula, Gruvbox...",
    "Termine l'application et restaure\n"
    "le terminal dans son etat initial."
};

/* Copie au plus max_cp caracteres (UTF-8) dans dst. */
static void borner_utf8(const char *src, char *dst, size_t cap, int max_cp) {
    size_t i = 0, j = 0;
    int cp = 0;

    while (src[i] && cp < max_cp && j + 1 < cap) {
        unsigned char c = (unsigned char)src[i];
        size_t n = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;

        if (j + n >= cap) break;
        memcpy(dst + j, src + i, n);
        j += n;
        i += n;
        cp++;
    }
    dst[j] = '\0';
}

static bool assez_grand(void) {
    return ui_largeur() >= 62 && ui_hauteur() >= 18;
}

static void avertir_taille(void) {
    ui_textf(2, 1, C_ERREUR, "Terminal trop petit : %d x %d (minimum 62 x 18).",
             ui_largeur(), ui_hauteur());
    ui_text(2, 2, C_DIM, "Agrandissez la fenetre, puis appuyez sur Echap pour quitter.");
}

static void message(EtatStructure *st, bool erreur, const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(st->message, sizeof st->message, fmt, ap);
    va_end(ap);
    st->erreur = erreur;
}

/* ---------- fenetres modales generiques ---------- */

static void modal_box(int w, int h, const char *titre, int *x, int *y) {
    int W = ui_largeur(), H = ui_hauteur();

    if (w > W - 2) w = W - 2;
    if (h > H - 2) h = H - 2;
    if (w < 10) w = 10;
    if (h < 5) h = 5;
    *x = (W - w) / 2;
    *y = (H - h) / 2;
    ui_box(*x, *y, w, h, C_BORD, titre);
}

static void peindre_base(void *ctx, Peintre fond) {
    ui_begin();
    if (fond) fond(ctx);
    else avertir_taille();
}

static bool dialogue_entier(void *ctx, Peintre fond, const char *titre,
                            const char *label, int min, int max, int *out) {
    Champ c;
    char msg[128] = "";
    int x, y;

    champ_init(&c, "", 16, true);
    for (;;) {
        peindre_base(ctx, fond);
        modal_box(54, 8, titre, &x, &y);
        ui_text(x + 2, y + 2, C_TEXTE, label);
        champ_draw(x + 2, y + 4, 50, at_champ_inactif(), at_champ_actif(),
                   at_champ_curseur(), &c, true);
        if (*msg) ui_textn(x + 2, y + 6, 50, C_ERREUR, msg);
        else ui_textn(x + 2, y + 6, 50, C_DIM, "Entrée : valider    Échap : annuler");
        ui_end();

        {
            Touche k = ui_key();
            if (k.type == TOUCHE_ECHAP) return false;
            if (champ_key(&c, k)) {
                if (champ_entier(&c, min, max, out)) return true;
                snprintf(msg, sizeof msg, "Entrez un nombre entre %d et %d.", min, max);
            }
        }
    }
}

static bool dialogue_reel(void *ctx, Peintre fond, const char *titre,
                          const char *label, double min, double max, double *out) {
    Champ c;
    char msg[128] = "";
    int x, y;

    champ_init(&c, "", 16, true);
    for (;;) {
        peindre_base(ctx, fond);
        modal_box(54, 8, titre, &x, &y);
        ui_text(x + 2, y + 2, C_TEXTE, label);
        champ_draw(x + 2, y + 4, 50, at_champ_inactif(), at_champ_actif(),
                   at_champ_curseur(), &c, true);
        if (*msg) ui_textn(x + 2, y + 6, 50, C_ERREUR, msg);
        else ui_textn(x + 2, y + 6, 50, C_DIM, "Entrée : valider    Échap : annuler");
        ui_end();

        {
            Touche k = ui_key();
            if (k.type == TOUCHE_ECHAP) return false;
            if (champ_key(&c, k)) {
                if (champ_reel(&c, min, max, out)) return true;
                snprintf(msg, sizeof msg, "Entrez une valeur entre %.2f et %.2f.", min, max);
            }
        }
    }
}

static void dialogue_message(void *ctx, Peintre fond, const char *titre,
                             const char * const *lignes, int n) {
    int x, y, w = 20, h, i;

    if (n > 10) n = 10;
    for (i = 0; i < n; i++) {
        int l = (int)strlen(lignes[i]);
        if (l > w) w = l;
    }
    w += 4;
    if (w > 80) w = 80;
    h = n + 5;

    for (;;) {
        Touche k;
        peindre_base(ctx, fond);
        modal_box(w, h, titre, &x, &y);
        for (i = 0; i < n; i++)
            ui_textn(x + 3, y + 2 + i, w - 6, (i == 0) ? C_JAUNE : C_TEXTE, lignes[i]);
        ui_textn(x + 3, y + h - 2, w - 6, C_DIM, "Entrée / Échap : fermer");
        ui_end();

        k = ui_key();
        if (k.type == TOUCHE_ENTREE || k.type == TOUCHE_ECHAP ||
            (k.type == TOUCHE_CARACTERE && (k.code == 'q' || k.code == 3))) return;
    }
}

static bool dialogue_confirm(void *ctx, Peintre fond, const char *titre,
                             const char * const *lignes, int n) {
    int x, y, w = 20, h, i, oui = 0;

    if (n > 8) n = 8;
    for (i = 0; i < n; i++) {
        int l = (int)strlen(lignes[i]);
        if (l > w) w = l;
    }
    w += 4;
    if (w > 80) w = 80;
    h = n + 8;

    for (;;) {
        Touche k;
        peindre_base(ctx, fond);
        modal_box(w, h, titre, &x, &y);
        for (i = 0; i < n; i++)
            ui_textn(x + 3, y + 2 + i, w - 6, C_TEXTE, lignes[i]);
        {
            int by = y + h - 5;
            if (oui) ui_textf(x + 3, by, C_SELECT, "  Oui (supprimer)  ");
            else ui_textf(x + 3, by, C_TEXTE, "  Oui (supprimer)  ");
            if (!oui) ui_textf(x + w - 22, by, C_SELECT, "  Non (annuler)  ");
            else ui_textf(x + w - 22, by, C_TEXTE, "  Non (annuler)  ");
        }
        ui_textn(x + 3, y + h - 3, w - 6, C_DIM,
                 "← → : choisir    Entrée : confirmer    Échap : annuler");
        ui_end();

        k = ui_key();
        if (k.type == TOUCHE_ECHAP) return false;
        if (k.type == TOUCHE_GAUCHE) oui = 0;
        if (k.type == TOUCHE_DROITE) oui = 1;
        if (k.type == TOUCHE_ENTREE) return oui == 1;
    }
}

/* ---------- vue des etudiants ---------- */

static int comparer_moyennes(const void *a, const void *b) {
    const etudiant *ea = a;
    const etudiant *eb = b;
    float ma = moyenne_etudiant((etudiant *)ea);
    float mb = moyenne_etudiant((etudiant *)eb);

    if (ma < mb) return -1;
    if (ma > mb) return 1;
    return 0;
}

static void vue_libérer(Vue *v) {
    free(v->donnees);
    v->donnees = NULL;
    v->n = 0;
}

static void vue_copier(Vue *v, const etudiant *src, int n, const char *titre) {
    vue_libérer(v);
    if (n > 0) {
        v->donnees = malloc((size_t)n * sizeof *v->donnees);
        if (v->donnees == NULL) n = 0;
        else memcpy(v->donnees, src, (size_t)n * sizeof *src);
    }
    v->n = n;
    snprintf(v->titre, sizeof v->titre, "%s", titre);
}

/* Construit une vue independante : 0 = triee, 1 = top-k, 2 = recherche. */
static void vue_construire(EtatStructure *st, int mode, double param) {
    etudiant *base = NULL;
    int n = 0, i, k = 0;
    char titre[100];

    if (st->type == STR_LISTE) {
        liste *p;
        for (p = st->l; p; p = p->suivant) n++;
        if (n > 0) base = malloc((size_t)n * sizeof *base);
        if (base) {
            i = 0;
            for (p = st->l; p && i < n; p = p->suivant) base[i++] = *p->e;
            qsort(base, (size_t)n, sizeof *base, comparer_moyennes);
        } else n = 0;
    } else if (st->type == STR_TABLEAU) {
        n = st->t.taille;
        if (n > 0) base = malloc((size_t)n * sizeof *base);
        if (base) memcpy(base, st->t.E, (size_t)n * sizeof *base);
        else n = 0;
    } else {
        n = taille_abr(st->a);
        if (n > 0) base = malloc((size_t)n * sizeof *base);
        if (base) n = parcours_croissant_abr(st->a, base);
        else n = 0;
    }

    if (mode == 0) {
        snprintf(titre, sizeof titre, "Moyenne croissante — %d étudiant(s)", n);
        vue_copier(&st->vue, base, n, titre);
    } else if (mode == 1) {
        k = (int)param;
        if (k > n) k = n;
        {
            etudiant *tmp = NULL;
            if (k > 0) tmp = malloc((size_t)k * sizeof *tmp);
            if (tmp) {
                for (i = 0; i < k; i++) tmp[i] = base[n - 1 - i];
                snprintf(titre, sizeof titre, "Top-%d — moyenne décroissante", k);
                vue_copier(&st->vue, tmp, k, titre);
                free(tmp);
            } else {
                snprintf(titre, sizeof titre, "Top-k — aucun étudiant");
                vue_copier(&st->vue, NULL, 0, titre);
            }
        }
    } else {
        etudiant *tmp = NULL;
        int count = 0;
        for (i = 0; i < n; i++)
            if (moyenne_etudiant(&base[i]) == (float)param) count++;
        if (count > 0) tmp = malloc((size_t)count * sizeof *tmp);
        if (tmp) {
            int j = 0;
            for (i = 0; i < n; i++)
                if (moyenne_etudiant(&base[i]) == (float)param) tmp[j++] = base[i];
            snprintf(titre, sizeof titre, "Moyenne = %.2f — %d étudiant(s)", param, count);
            vue_copier(&st->vue, tmp, count, titre);
            free(tmp);
        } else {
            snprintf(titre, sizeof titre, "Moyenne = %.2f — aucun étudiant", param);
            vue_copier(&st->vue, NULL, 0, titre);
        }
    }
    free(base);

    st->ligne = 0;
    st->debut = 0;
}

/* ---------- ecran principal ---------- */

static void peindre_accueil(void *p) {
    int sel = *(int *)p;
    int W = ui_largeur(), H = ui_hauteur();
    int lw, i, y;

    if (!assez_grand()) { avertir_taille(); return; }
    lw = 44;
    if (lw > W - 4) lw = W - 4;

    ui_box(1, 0, W - 2, 4, C_BORD, " Projet-Algo ");
    ui_textn(3, 1, W - 6, C_TITRE, "Gestionnaire d'annuaire d'étudiants");
    ui_text(3, 2, C_DIM, "Trois structures, un même jeu de données");
    ui_textf(W - 26, 2, C_DIM, "Thème : %s", theme_courant()->nom);

    ui_box(1, 5, lw, H - 9, C_BORD, " Menu principal ");
    for (i = 0; i < 6; i++) {
        char ligne[96];
        y = 7 + i * 2;
        if (y >= H - 6) break;
        snprintf(ligne, sizeof ligne, "%s%d. %s", i == sel ? "▶ " : "  ",
                 i + 1, MENU_PRINCIPAL[i]);
        if (i == sel) ui_fill(2, y, lw - 2, 1, C_SELECT, ' ');
        ui_textn(2, y, lw - 2, i == sel ? C_SELECT : C_TEXTE, ligne);
    }

    ui_box(lw + 2, 5, W - lw - 3, H - 9, C_BORD, " À propos ");
    ui_textn(lw + 4, 7, W - lw - 6, C_JAUNE, MENU_PRINCIPAL[sel]);
    {
        const char *lignes[3];
        int n = 0, j;
        const char *p2 = DESCRIPTION[sel];
        while (*p2 && n < 3) {
            lignes[n++] = p2;
            p2 = strchr(p2, '\n');
            if (!p2) break;
            p2++;
        }
        for (j = 0; j < n; j++)
            ui_textn(lw + 4, 9 + j, W - lw - 6, C_TEXTE, lignes[j]);
    }
    ui_textn(lw + 4, 14, W - lw - 6, C_DIM,
             "Clé : moyenne arrondie à 2 décimales.");
    ui_textn(lw + 4, 15, W - lw - 6, C_DIM,
             "Données en mémoire : rien n'est sauvegardé.");

    ui_textn(2, H - 2, W - 4, C_DIM,
             "↑ ↓ : naviguer    Entrée / 1-6 : ouvrir    Échap / q : quitter");
}

/* ---------- ecran d'une structure ---------- */

static void peindre_structure(void *p) {
    EtatStructure *st = p;
    int W = ui_largeur(), H = ui_hauteur();
    int mx, my, mw, mh, px, py, pw, ph;
    int nb, i, y, visible;

    if (!assez_grand()) { avertir_taille(); return; }
    mx = 1; my = 4; mw = 34; mh = H - 9;
    px = mw + 2; py = 4; pw = W - mw - 3; ph = H - 9;
    nb = (st->type == STR_ABR) ? 9 : 7;

    ui_box(1, 0, W - 2, 3, C_BORD, " Annuaire ");
    ui_textn(3, 1, W / 2, C_TITRE, NOM_STRUCT[st->type]);
    ui_textf(W - 24, 1, C_DIM, "%d étudiant(s)", total_etudiants(st));

    ui_box(mx, my, mw, mh, C_BORD, " Operations ");
    {
        int pas = (mh - 3 >= nb * 2) ? 2 : 1;
        for (i = 0; i < nb; i++) {
            int action = (st->type == STR_ABR) ? i : ITEMS_COURTS[i];
            char ligne[96];
            y = my + 2 + i * pas;
            if (y > my + mh - 2) break;
            snprintf(ligne, sizeof ligne, "%s%s", i == st->choix_menu ? "▶ " : "  ",
                     MENU_STRUCT[action]);
            if (i == st->choix_menu) ui_fill(mx + 1, y, mw - 2, 1, C_SELECT, ' ');
            ui_textn(mx + 1, y, mw - 2, i == st->choix_menu ? C_SELECT : C_TEXTE,
                     ligne);
        }
    }

    ui_box(px, py, pw, ph, C_BORD, " Données ");
    ui_textn(px + 2, py + 2, pw - 4, C_JAUNE, st->vue.titre);
    ui_textn(px + 2, py + 3, pw - 4, C_DIM,
             st->panneau_donnees ? "Panneau actif : ↑ ↓ défiler, PageUp/PageDown"
                                 : "Tab : activer ce panneau");

    visible = (ph - 6) / 2;
    if (visible < 1) visible = 1;
    if (st->ligne < 0) st->ligne = 0;
    if (st->ligne >= st->vue.n) st->ligne = st->vue.n ? st->vue.n - 1 : 0;
    if (st->ligne < st->debut) st->debut = st->ligne;
    if (st->ligne >= st->debut + visible) st->debut = st->ligne - visible + 1;
    if (st->debut < 0) st->debut = 0;

    if (st->vue.n == 0) {
    {
        int tx = px + (pw - 27) / 2;
        if (tx < px + 1) tx = px + 1;
        ui_textn(tx, py + ph / 2, pw - 2, C_DIM, "Aucun étudiant à afficher.");
    }
    } else {
        for (i = st->debut; i < st->vue.n && i < st->debut + visible; i++) {
            const etudiant *e = &st->vue.donnees[i];
            UiAttr a = (i == st->ligne && st->panneau_donnees) ? C_SELECT : C_TEXTE;
            UiAttr a2 = (i == st->ligne && st->panneau_donnees)
                              ? C_SELECT : C_DIM;
            char ligne1[180], ligne2[180], nom[16], prenom[16];
            int ry = py + 5 + (i - st->debut) * 2;
            int sexe = (e->sexe == M) ? 'M' : 'F';

            if (pw >= 62) {
                borner_utf8(e->nom, nom, sizeof nom, 14);
                borner_utf8(e->prenom, prenom, sizeof prenom, 14);
                snprintf(ligne1, sizeof ligne1,
                         "%2d. %-14s %-14s %3d ans  %c   moy %6.2f",
                         i + 1, nom, prenom, e->age, sexe,
                         moyenne_etudiant((etudiant *)e));
                snprintf(ligne2, sizeof ligne2,
                         "     Notes : %5.2f  %5.2f  %5.2f  %5.2f  %5.2f",
                         e->notes[0], e->notes[1], e->notes[2],
                         e->notes[3], e->notes[4]);
            } else {
                /* Format compact pour les terminaux 80 colonnes. */
                borner_utf8(e->nom, nom, sizeof nom, 10);
                borner_utf8(e->prenom, prenom, sizeof prenom, 10);
                snprintf(ligne1, sizeof ligne1, "%2d. %-10s %-10s %2da%c %6.2f",
                         i + 1, nom, prenom, e->age, sexe,
                         moyenne_etudiant((etudiant *)e));
                snprintf(ligne2, sizeof ligne2,
                         "     N : %5.2f %5.2f %5.2f %5.2f %5.2f",
                         e->notes[0], e->notes[1], e->notes[2],
                         e->notes[3], e->notes[4]);
            }
            if (ry < py + ph - 1) ui_textn(px + 2, ry, pw - 4, a, ligne1);
            if (ry + 1 < py + ph - 1) ui_textn(px + 2, ry + 1, pw - 4, a2, ligne2);
        }
        if (st->vue.n > visible)
            ui_textf(px + pw - 18, py + ph - 2, C_DIM, "%d/%d", st->ligne + 1, st->vue.n);
    }

    if (*st->message) {
        UiAttr bande = st->erreur ? at_bande_erreur() : at_bande_ok();
        ui_fill(1, H - 4, W - 2, 1, bande, ' ');
        ui_textn(3, H - 4, W - 6, bande, st->message);
    }
    ui_textn(2, H - 2, W - 4, C_DIM,
             "↑ ↓ : naviguer   Tab : panneau   Entrée : action   Échap : retour");
}

/* ---------- formulaires ---------- */

static const char *LIBELLES_FORM[9] = {
    "Nom", "Prénom", "Âge", "Sexe (M/F)",
    "Note 1", "Note 2", "Note 3", "Note 4", "Note 5"
};

static bool valider_formulaire(Champ *ch, char *msg, size_t taille, etudiant *e) {
    int age, i;
    double note;

    if (ch[0].len == 0 || ch[1].len == 0) {
        snprintf(msg, taille, "Le nom et le prénom sont obligatoires.");
        return false;
    }
    if (!champ_entier(&ch[2], 1, 120, &age)) {
        snprintf(msg, taille, "Âge invalide (1 à 120).");
        return false;
    }
    if (ch[3].len != 1 || (ch[3].buf[0] != 'M' && ch[3].buf[0] != 'F')) {
        snprintf(msg, taille, "Sexe : M ou F (flèches gauche/droite).");
        return false;
    }
    for (i = 0; i < 5; i++) {
        if (!champ_reel(&ch[4 + i], 0, 20, &note)) {
            snprintf(msg, taille, "Note %d invalide (0 à 20).", i + 1);
            return false;
        }
        e->notes[i] = (float)note;
    }
    snprintf(e->nom, sizeof e->nom, "%.49s", ch[0].buf);
    snprintf(e->prenom, sizeof e->prenom, "%.49s", ch[1].buf);
    e->age = age;
    e->sexe = (ch[3].buf[0] == 'M') ? M : F;
    return true;
}

static bool formulaire_etudiant(void *ctx, Peintre fond, etudiant *e) {
    Champ ch[9];
    char msg[160] = "";
    int sel = 0, i, x, y, w = 64;

    champ_init(&ch[0], "", 49, false);
    champ_init(&ch[1], "", 49, false);
    champ_init(&ch[2], "", 4, true);
    champ_init(&ch[3], "M", 1, false);
    for (i = 4; i < 9; i++) champ_init(&ch[i], "", 6, true);

    for (;;) {
        Touche k;
        peindre_base(ctx, fond);
        modal_box(w, 16, " Nouvel étudiant ", &x, &y);
        for (i = 0; i < 9; i++) {
            int fy = y + 2 + i;
            ui_textf(x + 3, fy, C_TEXTE, "%-12s", LIBELLES_FORM[i]);
            if (i == 3) {
                ui_textf(x + 20, fy, (i == sel) ? C_SELECT : C_TEXTE, "  %c  ",
                         ch[3].buf[0]);
                ui_text(x + 28, fy, C_DIM, "(← → pour changer)");
            } else {
                champ_draw(x + 20, fy, w - 24, at_champ_inactif(),
                           at_champ_actif(), at_champ_curseur(), &ch[i], i == sel);
            }
        }
        if (*msg) ui_textn(x + 3, y + 13, w - 6, C_ERREUR, msg);
        else ui_textn(x + 3, y + 13, w - 6, C_DIM,
                      "Entrée : champ suivant    Échap : annuler");
        ui_end();

        k = ui_key();
        if (k.type == TOUCHE_ECHAP) return false;
        if (k.type == TOUCHE_TAB || k.type == TOUCHE_BAS) {
            sel = (sel + 1) % 9;
            continue;
        }
        if (k.type == TOUCHE_HAUT) {
            sel = (sel + 8) % 9;
            continue;
        }
        if (sel == 3) {
            if (k.type == TOUCHE_GAUCHE || k.type == TOUCHE_DROITE ||
                (k.type == TOUCHE_CARACTERE &&
                 (k.code == ' ' || k.code == 'm' || k.code == 'M' ||
                  k.code == 'f' || k.code == 'F'))) {
                ch[3].buf[0] = (ch[3].buf[0] == 'M') ? 'F' : 'M';
            } else if (k.type == TOUCHE_ENTREE) {
                sel++;                 /* le sexe se valide en fin de formulaire */
                msg[0] = '\0';
            }
            continue;
        }
        if (champ_key(&ch[sel], k)) {
            if (sel < 8) {
                sel++;
                msg[0] = '\0';
            } else if (valider_formulaire(ch, msg, sizeof msg, e)) {
                return true;
            }
        }
    }
}

/* ---------- actions des structures ---------- */

static void action_ajouter(EtatStructure *st) {
    etudiant e;

    memset(&e, 0, sizeof e);
    if (!formulaire_etudiant(st, peindre_structure, &e)) return;
    if (st->type == STR_LISTE) {
        etudiant *p = malloc(sizeof *p);
        if (p) {
            *p = e;
            st->l = ajouter_liste(st->l, p);
        } else {
            message(st, true, "Mémoire insuffisante.");
            return;
        }
    } else if (st->type == STR_TABLEAU) {
        if (!InserTab(&st->t, e)) {
            message(st, true, "Ajout impossible (mémoire insuffisante).");
            return;
        }
    } else {
        st->a = inserer_abr(st->a, e);
    }
    vue_construire(st, 0, 0);
    message(st, false, "Étudiant ajouté avec succès.");
}

static void action_generer(EtatStructure *st) {
    int n, i;

    if (!dialogue_entier(st, peindre_structure, "Génération aléatoire",
                         "Nombre d'étudiants à générer (1 à 100000) :",
                         1, 100000, &n)) return;
    if (st->type == STR_LISTE) {
        st->l = generer_liste_etudiant(st->l, n);
    } else if (st->type == STR_TABLEAU) {
        for (i = 0; i < n; i++) {
            etudiant *tmp = generer_etudiant();
            if (tmp == NULL || !InserTab(&st->t, *tmp)) {
                free(tmp);
                break;
            }
            free(tmp);
        }
    } else {
        for (i = 0; i < n; i++) {
            etudiant *tmp = generer_etudiant();
            if (tmp == NULL) break;
            st->a = inserer_abr(st->a, *tmp);
            free(tmp);
        }
    }
    vue_construire(st, 0, 0);
    message(st, false, "%d étudiant(s) généré(s).", n);
}

static void action_afficher(EtatStructure *st) {
    vue_construire(st, 0, 0);
    st->panneau_donnees = true;
    message(st, false, "%d étudiant(s) affiché(s) par moyenne croissante.", st->vue.n);
}

static void action_rechercher(EtatStructure *st) {
    double m;

    if (!dialogue_reel(st, peindre_structure, "Recherche",
                       "Moyenne à rechercher (0 à 20) :", 0, 20, &m)) return;
    vue_construire(st, 2, m);
    st->panneau_donnees = true;
    message(st, false, "%d étudiant(s) trouvé(s) pour la moyenne %.2f.",
            st->vue.n, m);
}

static void action_compter(EtatStructure *st) {
    double m;
    char l1[120], l2[120];
    const char *lignes[2] = {l1, l2};

    if (!dialogue_reel(st, peindre_structure, "Comptage",
                       "Moyenne à compter (0 à 20) :", 0, 20, &m)) return;
    snprintf(l1, sizeof l1, "Moyenne : %.2f", m);
    snprintf(l2, sizeof l2, "Nombre d'étudiants : %d", compter_abr(st->a, (float)m));
    dialogue_message(st, peindre_structure, "Résultat", lignes, 2);
}

static void action_topk(EtatStructure *st) {
    int k;

    if (!dialogue_entier(st, peindre_structure, "Top-k",
                         "Nombre de meilleurs étudiants à afficher (1 à 100000) :",
                         1, 100000, &k)) return;
    vue_construire(st, 1, k);
    st->panneau_donnees = true;
    message(st, false, "Top-%d affiché (%d étudiant(s)).", k, st->vue.n);
}

static void action_supprimer(EtatStructure *st) {
    double m;
    etudiant cible;
    bool trouve = false;
    int debut = 0, fin = 0;
    char l[6][120];
    const char *lignes[6];
    int i, ok;

    if (!dialogue_reel(st, peindre_structure, "Suppression",
                       "Moyenne de l'étudiant à supprimer (0 à 20) :",
                       0, 20, &m)) return;

    if (st->type == STR_LISTE) {
        liste *p;
        for (p = st->l; p; p = p->suivant) {
            if (moyenne_etudiant(p->e) == (float)m) {
                cible = *p->e;
                trouve = true;
                break;
            }
        }
    } else if (st->type == STR_TABLEAU) {
        if (Dichotomie(&st->t, (float)m, &debut, &fin) != -1) {
            cible = st->t.E[debut];
            trouve = true;
        }
    } else {
        NoeudABR *p = st->a;
        while (p) {
            if ((float)m < p->cle) p = p->gauche;
            else if ((float)m == p->cle) { cible = p->e; trouve = true; break; }
            else p = p->droit;
        }
    }
    if (!trouve) {
        message(st, true, "Aucun étudiant avec la moyenne %.2f.", m);
        return;
    }

    {
        char nom[22], prenom[22];
        borner_utf8(cible.nom, nom, sizeof nom, 18);
        borner_utf8(cible.prenom, prenom, sizeof prenom, 18);
        snprintf(l[0], sizeof l[0], "Étudiant trouvé : %s %s", nom, prenom);
    }
    snprintf(l[1], sizeof l[1], "Âge : %d    Sexe : %c    Moyenne : %.2f",
             cible.age, cible.sexe == M ? 'M' : 'F', moyenne_etudiant(&cible));
    snprintf(l[2], sizeof l[2], "Notes : %.2f  %.2f  %.2f  %.2f  %.2f",
             cible.notes[0], cible.notes[1], cible.notes[2], cible.notes[3],
             cible.notes[4]);
    snprintf(l[3], sizeof l[3], " ");
    snprintf(l[4], sizeof l[4], "Le premier étudiant correspondant sera supprimé.");
    for (i = 0; i < 5; i++) lignes[i] = l[i];
    if (!dialogue_confirm(st, peindre_structure, "Confirmer la suppression",
                          lignes, 5)) {
        message(st, false, "Suppression annulée.");
        return;
    }

    if (st->type == STR_LISTE) {
        st->l = supprimer_etudiant(st->l, (float)m);
    } else if (st->type == STR_TABLEAU) {
        for (i = debut; i < st->t.taille - 1; i++) st->t.E[i] = st->t.E[i + 1];
        st->t.taille--;
    } else {
        int supprime = 0;
        st->a = supprimer_abr(st->a, (float)m, &supprime);
        ok = supprime;
        (void)ok;
    }
    vue_construire(st, 0, 0);
    message(st, false, "Étudiant supprimé.");
}

static void action_stats(EtatStructure *st) {
    char l1[120], l2[120], l3[120];
    const char *lignes[3] = {l1, l2, l3};

    snprintf(l1, sizeof l1, "Hauteur de l'ABR : %d niveau(x)", hauteur_abr(st->a));
    snprintf(l2, sizeof l2, "Taille de l'ABR  : %d étudiant(s)", taille_abr(st->a));
    snprintf(l3, sizeof l3, "h = O(log n) si équilibré, O(n) au pire.");
    dialogue_message(st, peindre_structure, "Statistiques de l'arbre", lignes, 3);
}

static void executer_action(EtatStructure *st, int action) {
    switch (action) {
    case 0: action_ajouter(st); break;
    case 1: action_generer(st); break;
    case 2: action_afficher(st); break;
    case 3: action_rechercher(st); break;
    case 4: action_compter(st); break;
    case 5: action_topk(st); break;
    case 6: action_supprimer(st); break;
    case 7: action_stats(st); break;
    default: break;
    }
}

static void ecran_structure(Structure type) {
    EtatStructure st;
    int nb;

    memset(&st, 0, sizeof st);
    st.type = type;
    if (type == STR_TABLEAU) {
        st.tableau_initialise = InitTab(&st.t, 10);
        if (!st.tableau_initialise) return;
    }
    vue_construire(&st, 0, 0);
    message(&st, false, "Bienvenue dans l'espace « %s ».", NOM_STRUCT[type]);
    nb = (type == STR_ABR) ? 9 : 7;

    for (;;) {
        Touche k;
        ui_begin();
        peindre_structure(&st);
        ui_end();
        k = ui_key();

        if (k.type == TOUCHE_ECHAP ||
            (k.type == TOUCHE_CARACTERE && (k.code == 'q' || k.code == 3))) break;
        if (k.type == TOUCHE_HAUT) {
            if (st.panneau_donnees && st.vue.n) {
                if (st.ligne > 0) st.ligne--;
            } else {
                st.choix_menu = (st.choix_menu + nb - 1) % nb;
                st.panneau_donnees = false;
            }
        } else if (k.type == TOUCHE_BAS) {
            if (st.panneau_donnees && st.vue.n) {
                if (st.ligne < st.vue.n - 1) st.ligne++;
            } else {
                st.choix_menu = (st.choix_menu + 1) % nb;
                st.panneau_donnees = false;
            }
        } else if (k.type == TOUCHE_PAGE_HAUT) {
            if (st.vue.n) { st.ligne -= 8; if (st.ligne < 0) st.ligne = 0; }
        } else if (k.type == TOUCHE_PAGE_BAS) {
            if (st.vue.n) { st.ligne += 8; if (st.ligne >= st.vue.n) st.ligne = st.vue.n - 1; }
        } else if (k.type == TOUCHE_TAB || k.type == TOUCHE_GAUCHE ||
                   k.type == TOUCHE_DROITE) {
            st.panneau_donnees = !st.panneau_donnees;
        } else if (k.type == TOUCHE_ENTREE) {
            int action = (type == STR_ABR) ? st.choix_menu
                                           : ITEMS_COURTS[st.choix_menu];
            if (action == 8) break;
            executer_action(&st, action);
        } else if (k.type == TOUCHE_CARACTERE && k.code >= '1' && k.code <= '9') {
            int idx = k.code - '1';
            if (idx < nb) {
                int action = (type == STR_ABR) ? idx : ITEMS_COURTS[idx];
                if (action == 8) break;
                st.choix_menu = idx;
                executer_action(&st, action);
            }
        }
    }

    vue_libérer(&st.vue);
    if (type == STR_LISTE) detruire_liste(&st.l);
    else if (type == STR_TABLEAU) LibTab(&st.t);
    else detruit_arbre(st.a);
}

/* ---------- ecran de comparaison ---------- */

static void peindre_comparaison(void *p) {
    EtatComparaison *ec = p;
    int W = ui_largeur(), H = ui_hauteur();
    int lw, i;
    bool etroit;
    static const char *OPERATIONS[4] = {"Insertion", "Recherche", "Suppression", "Mémoire"};
    static const char *ENTETES[4] = {"Opération", "Liste", "Tableau", "ABR"};

    if (!assez_grand()) { avertir_taille(); return; }
    etroit = W < 100;
    lw = etroit ? 38 : 50;
    if (lw > W - 4) lw = W - 4;

    ui_box(1, 0, W - 2, 4, C_BORD, " Comparaison ");
    ui_textn(3, 1, W - 6, C_TITRE, "Complexités théoriques et mesures réelles");
    ui_textn(3, 2, W - 6, C_DIM, "Un seul jeu de données pour les trois approches.");

    ui_box(1, 5, lw, H - 10, C_BORD, " Complexités ");
    {
        char ligne[128];
        static const char *COMP[5][4] = {
            {"Insertion", "O(n)", "O(n)", "O(h)"},
            {"Recherche", "O(n)", "O(log n)", "O(h)"},
            {"Suppression", "O(n)", "O(n)", "O(h)"},
            {"Parcours trié", "O(n²)", "O(n)", "O(n)"},
            {"Top-k", "O(n²)", "O(k)", "O(h + k)"}
        };
        const char *fmt = etroit ? "%-11s %-5s %-6s %s"
                                 : "%-20s %-8s %-8s %s";
        snprintf(ligne, sizeof ligne, fmt,
                 ENTETES[0], ENTETES[1], ENTETES[2], ENTETES[3]);
        ui_textn(3, 7, lw - 4, C_JAUNE, ligne);
        for (i = 0; i < 5; i++) {
            snprintf(ligne, sizeof ligne, fmt,
                     COMP[i][0], COMP[i][1], COMP[i][2], COMP[i][3]);
            ui_textn(3, 9 + i, lw - 4, C_TEXTE, ligne);
        }
    }
    ui_textn(3, 16, lw - 4, C_DIM,
             "h = hauteur ABR : O(log n) équilibré, O(n) au pire.");

    ui_box(lw + 2, 5, W - lw - 3, H - 10, C_BORD, " Mesures ");
    if (ec->resultat) {
        int px = lw + 4;
        int pw = W - lw - 6;
        char ligne[128];
        ui_textf(px, 7, C_JAUNE, "Dernier point : n = %d (ms/op, Ko)", ec->dernier_n);
        const char *fmt = etroit ? "%-9s %8s %8s %8s" : "%-12s %9s %9s %9s";
        const char *fmtv = etroit ? "%-9s %8.5f %8.5f %8.5f"
                                  : "%-12s %9.6f %9.6f %9.6f";
        snprintf(ligne, sizeof ligne, fmt, "", "Liste", "Tableau", "ABR");
        ui_textn(px, 9, pw, C_DIM, ligne);
        for (i = 0; i < 4; i++) {
            double *v = &ec->valeur[i * 3];
            snprintf(ligne, sizeof ligne, fmtv, OPERATIONS[i], v[0], v[1], v[2]);
            ui_textn(px, 11 + i, pw, C_TEXTE, ligne);
        }
        ui_textn(px, 17, pw, C_DIM, "Temps en ms/op, mémoire en Ko.");
        ui_textn(px, 19, pw, C_OK, "mesures.dat et mesures.gp écrits.");
        ui_textn(px, 20, pw, C_DIM, "gnuplot mesures.gp -> comparaison.png");
    } else {
        int pw = W - lw - 6;
        ui_textn(lw + 5, 9, pw, C_DIM, "Appuyez sur Entrée pour lancer une mesure.");
        ui_textn(lw + 5, 10, pw, C_DIM, "Taille max : 1 à 1000000 étudiants.");
        ui_textn(lw + 5, 11, pw, C_DIM, "Jusqu'à 200 : chaque taille est mesurée.");
        ui_textn(lw + 5, 12, pw, C_DIM, "Au-delà : 50 tailles réparties.");
        ui_textn(lw + 5, 13, pw, C_DIM, "Attention : un grand n peut prendre minutes.");
    }
    if (*ec->message) ui_textn(lw + 4, H - 7, W - lw - 6, C_ERREUR, ec->message);

    ui_textn(2, H - 2, W - 4, C_DIM,
             "Entrée : lancer les mesures    Échap / q : retour au menu");
}

static void lire_resultat(EtatComparaison *ec) {
    FILE *f = fopen("mesures.dat", "r");
    char ligne[512];

    if (f == NULL) {
        snprintf(ec->message, sizeof ec->message, "mesures.dat introuvable.");
        return;
    }
    while (fgets(ligne, sizeof ligne, f)) {
        int n;
        double v[12];
        if (ligne[0] == '#') continue;
        if (sscanf(ligne, "%d %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
                   &n, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                   &v[6], &v[7], &v[8], &v[9], &v[10], &v[11]) == 13) {
            ec->dernier_n = n;
            memcpy(ec->valeur, v, sizeof v);
            ec->resultat = true;
        }
    }
    fclose(f);
    if (!ec->resultat)
        snprintf(ec->message, sizeof ec->message, "Aucune mesure exploitable dans mesures.dat.");
}

static void lancer_mesures(EtatComparaison *ec) {
    int x, y, sauvegarde, devnull;

    ui_begin();
    peindre_comparaison(ec);
    modal_box(56, 7, " Mesures en cours ", &x, &y);
    ui_textf(x + 3, y + 2, C_JAUNE, "Calcul de %d points jusqu'à %d étudiants...",
             ec->n > 200 ? 50 : ec->n + 1, ec->n);
    ui_text(x + 3, y + 4, C_DIM, "Cela peut prendre plusieurs minutes. Patientez.");
    ui_end();

    /* afficher_graphes() ecrit dans stdout : on le détourne le temps du calcul. */
    int fd_stdout = FILENO(stdout);
    sauvegarde = DUP(fd_stdout);
    devnull = OPEN(DEVNULL, O_WRONLY);
    fflush(stdout);
    if (sauvegarde >= 0 && devnull >= 0) {
        DUP2(devnull, fd_stdout);
        afficher_graphes(ec->n);
        fflush(stdout);
        DUP2(sauvegarde, fd_stdout);
        CLOSE(sauvegarde);
        CLOSE(devnull);
    } else {
        afficher_graphes(ec->n);
    }
    lire_resultat(ec);
    if (!*ec->message)
        snprintf(ec->message, sizeof ec->message, "Mesures terminées avec succès.");
}

static void ecran_comparaison(void) {
    EtatComparaison ec;
    int n;

    memset(&ec, 0, sizeof ec);
    ec.n = 1000;
    for (;;) {
        Touche k;
        ui_begin();
        peindre_comparaison(&ec);
        ui_end();
        k = ui_key();
        if (k.type == TOUCHE_ECHAP ||
            (k.type == TOUCHE_CARACTERE && (k.code == 'q' || k.code == 3))) break;
        if (k.type == TOUCHE_ENTREE) {
            if (dialogue_entier(&ec, peindre_comparaison, "Mesures",
                                "Taille maximale du jeu de données (1 à 1000000) :",
                                1, MAX_ETUDIANTS, &n)) {
                ec.n = n;
                ec.message[0] = '\0';
                lancer_mesures(&ec);
            }
        }
    }
}

/* ---------- ecran de choix du theme ---------- */

/* Apercu en direct : naviguer applique provisoirement le theme a tout
 * l'ecran (arriere-plan inclus). Entree sauvegarde, Echap restaure. */
static void ecran_themes(int *menu_sel) {
    int sauvegarde = theme_courant_index();
    int sel = sauvegarde;
    int nb = themes_nombre();

    for (;;) {
        Touche k;
        int x, y, w = 62, h = nb + 7, i;

        ui_begin();
        peindre_accueil(menu_sel);
        modal_box(w, h, " Thème ", &x, &y);

        for (i = 0; i < nb; i++) {
            const Theme *t = themes_lire(i);
            int ry = y + 2 + i;
            int sx = x + 6;
            UiAttr fond_ligne = (i == sel) ? at_selection()
                                           : ui_attr(t->texte, t->fond, 0);

            if (i == sel) ui_fill(x + 1, ry, w - 2, 1, at_selection(), ' ');
            if (i == sauvegarde)
                ui_textn(x + 2, ry, 2, i == sel ? at_selection() : at_ok(), "●");
            /* Pastilles : les 4 couleurs signature du theme survole. */
            ui_fill(sx,      ry, 2, 1, ui_attr(-1, t->accent, 0), ' ');
            ui_fill(sx + 3,  ry, 2, 1, ui_attr(-1, t->ok, 0), ' ');
            ui_fill(sx + 6,  ry, 2, 1, ui_attr(-1, t->erreur, 0), ' ');
            ui_fill(sx + 9,  ry, 2, 1, ui_attr(-1, t->jaune, 0), ' ');
            ui_textn(sx + 13, ry, w - 16,
                     i == sel ? at_selection() : fond_ligne, t->nom);
        }

        ui_textn(x + 2, y + 3 + nb, w - 4, at_jaune(),
                 themes_lire(sel)->description);
        ui_textn(x + 2, y + h - 2, w - 4, at_dim(),
                 "↑ ↓ : parcourir    Entrée : appliquer    Échap : annuler");
        ui_end();

        k = ui_key();
        if (k.type == TOUCHE_ECHAP ||
            (k.type == TOUCHE_CARACTERE && (k.code == 'q' || k.code == 3))) {
            theme_appliquer(sauvegarde);
            return;
        }
        if (k.type == TOUCHE_HAUT) sel = (sel + nb - 1) % nb;
        else if (k.type == TOUCHE_BAS) sel = (sel + 1) % nb;
        else if (k.type == TOUCHE_CARACTERE && k.code >= '1' && k.code <= '9') {
            int idx = k.code - '1';
            if (idx < nb) sel = idx;
        } else if (k.type == TOUCHE_ENTREE) {
            theme_appliquer(sel);
            theme_sauver_config();
            return;
        } else {
            continue;
        }
        theme_appliquer(sel);   /* apercu immediat */
    }
}

/* ---------- point d'entree ---------- */

void lancer_tui(void) {
    int sel = 0;

    ui_init();
    theme_charger_config();
    srand((unsigned)time(NULL));

    for (;;) {
        Touche k;

        ui_begin();
        peindre_accueil(&sel);
        ui_end();
        k = ui_key();

        if (k.type == TOUCHE_ECHAP ||
            (k.type == TOUCHE_CARACTERE && (k.code == 'q' || k.code == 3))) break;
        if (k.type == TOUCHE_HAUT) sel = (sel + 5) % 6;
        if (k.type == TOUCHE_BAS) sel = (sel + 1) % 6;
        if (k.type == TOUCHE_ENTREE ||
            (k.type == TOUCHE_CARACTERE && k.code >= '1' && k.code <= '6')) {
            if (k.type == TOUCHE_CARACTERE) sel = k.code - '1';
            if (sel == 5) break;
            if (sel == 4) ecran_themes(&sel);
            else if (sel == 3) ecran_comparaison();
            else ecran_structure((Structure)sel);
        }
    }
    ui_close();
}
