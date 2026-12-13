/* gui.c - Annuaire Etudiant : interface raylib pour la liste, le tableau et l'ABR.
 *
 * Compilation (tous les fichiers sauf main.c et menu.c, qui sont la version console) :
 *   gcc gui.c etudiant.c liste.c tableau.c arbre.c -o gui.exe -lraylib -lopengl32 -lgdi32 -lwinmm
 */

#include "raylib.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include "etudiant.h"
#include "liste.h"
#include "tableau.h"
#include "arbre.h"

typedef enum { S_LISTE, S_TABLEAU, S_ABR } Struc;

static const char *NOMS_STRUC[] = { "Liste chainee", "Tableau trie", "Arbre binaire de recherche" };
static const char *NOMS_ONGLET[] = { "Liste", "Tableau", "ABR" };

/* ------------------------------------------------------------------ */
/*  Theme                                                              */
/* ------------------------------------------------------------------ */
static const Color COL_BG      = { 15, 17, 26, 255 };
static const Color COL_PANEL   = { 25, 29, 42, 255 };
static const Color COL_PANEL2  = { 36, 41, 58, 255 };
static const Color COL_FIELD   = { 18, 21, 32, 255 };
static const Color COL_LINE    = { 52, 58, 80, 255 };
static const Color COL_TEXT    = { 232, 236, 247, 255 };
static const Color COL_MUTED   = { 138, 147, 173, 255 };
static const Color COL_FAINT   = { 84, 92, 118, 255 };
static const Color COL_ACCENT  = { 94, 129, 255, 255 };
static const Color COL_VERT    = { 46, 184, 120, 255 };
static const Color COL_ROUGE   = { 232, 80, 96, 255 };
static const Color COL_ORANGE  = { 255, 171, 64, 255 };

#define ROWH 46
#define NB_CHAMPS 8

/* ------------------------------------------------------------------ */
/*  Donnees : les trois structures                                    */
/* ------------------------------------------------------------------ */
static liste *lst = NULL;
static TabEtu tab = { NULL, 0, 0 };
static NoeudABR *abr = NULL;

/* vue = copie a plat de la structure courante, c'est ce qu'on affiche */
static etudiant *vue = NULL;
static int nvue = 0;
static int total = 0;
static float moy_gen = 0, moy_max = 0;
static bool dirty = true;

/* filtres d'affichage */
static int ordre = 0;                  /* 0 structure, 1 croissant, 2 decroissant */
static int topk = 0;                   /* 0 = tout afficher */
static bool recherche_active = false;
static float cible = 0;
static int nb_trouves = 0;
static bool saut = false;              /* defiler jusqu'au premier resultat */
static float scroll = 0;

/* ------------------------------------------------------------------ */
/*  Etat de l'interface                                                */
/* ------------------------------------------------------------------ */
static bool formulaire = false;
static char champ[NB_CHAMPS][50];
static int sexe = 0;                   /* 0 = pas choisi, sinon 'M' ou 'F' */
static const char *message = "";

static char buf_gen[50], buf_rech[50], buf_topk[50], buf_supp[50];
static int focus = -1;                 /* 0..7 formulaire, 10..13 panneau gauche */
static bool clic_champ = false;
static bool modal_ouvert = false, dans_modal = false;

static char toast_txt[128];
static float toast_t = 0;
static Color toast_c;

static void toast(Color c, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static void toast(Color c, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(toast_txt, sizeof toast_txt, fmt, ap);
    va_end(ap);
    toast_c = c;
    toast_t = 3.2f;
}

/* ------------------------------------------------------------------ */
/*  Operations sur les structures                                      */
/* ------------------------------------------------------------------ */
static float arrondi(float m) { return (float)(lroundf(m * 100) / 100.0); }

static int compter(Struc s)
{
    if (s == S_TABLEAU) return tab.taille;
    if (s == S_ABR) return taille_abr(abr);
    int n = 0;
    for (liste *p = lst; p != NULL; p = p->suivant) n++;
    return n;
}

static bool inserer(Struc s, etudiant e)
{
    if (s == S_LISTE) {
        etudiant *copie = malloc(sizeof *copie);
        if (copie == NULL) return false;
        *copie = e;
        lst = ajouter_liste(lst, copie);
    } else if (s == S_TABLEAU) {
        if (!InserTab(&tab, e)) return false;
    } else {
        abr = inserer_abr(abr, e);
    }
    dirty = true;
    return true;
}

static bool supprimer(Struc s, float m)
{
    bool ok = false;
    if (s == S_LISTE) {
        if (etudiant_existe_l(lst, m)) { lst = supprimer_etudiant(lst, m); ok = true; }
    } else if (s == S_TABLEAU) {
        int d = 0, f = 0;
        if (Dichotomie(&tab, m, &d, &f) != -1) {
            for (int i = d; i < tab.taille - 1; i++) tab.E[i] = tab.E[i + 1];
            tab.taille--;
            ok = true;
        }
    } else {
        int sup = 0;
        abr = supprimer_abr(abr, m, &sup);
        ok = sup != 0;
    }
    if (ok) dirty = true;
    return ok;
}

static int compter_moy(Struc s, float m)
{
    if (s == S_LISTE) return nombre_moyenne(lst, m);
    if (s == S_TABLEAU) {
        int d = 0, f = 0;
        return Dichotomie(&tab, m, &d, &f) == -1 ? 0 : f - d + 1;
    }
    return compter_abr(abr, m);
}

/* generation aleatoire integree : pas besoin des fichiers .txt */
static const char *NOMS[] = { "Benali", "Martin", "Bernard", "Dubois", "Moreau", "Laurent", "Haddad",
    "Cherif", "Petit", "Roux", "Girard", "Mansouri", "Lefebvre", "Boukhalfa", "Fontaine", "Amrani",
    "Garcia", "Bouzid", "Meyer", "Slimani", "Morel", "Khelifi", "Simon", "Rousseau", "Belkacem" };
static const char *PRENOMS_H[] = { "Karim", "Lucas", "Yanis", "Hugo", "Amine", "Louis", "Nassim",
    "Adam", "Thomas", "Mehdi", "Paul", "Rayan", "Jules", "Samir", "Ethan" };
static const char *PRENOMS_F[] = { "Lina", "Emma", "Sara", "Camille", "Yasmine", "Lea", "Nour",
    "Chloe", "Ines", "Manon", "Amel", "Julie", "Maya", "Lucie", "Salma" };
#define NB(t) ((int)(sizeof(t) / sizeof((t)[0])))

static etudiant etudiant_alea(void)
{
    etudiant e;
    memset(&e, 0, sizeof e);
    strcpy(e.nom, NOMS[rand() % NB(NOMS)]);
    e.sexe = (rand() % 2) ? M : F;
    strcpy(e.prenom, e.sexe == M ? PRENOMS_H[rand() % NB(PRENOMS_H)] : PRENOMS_F[rand() % NB(PRENOMS_F)]);
    e.age = 18 + rand() % 20;
    for (int i = 0; i < 5; i++) e.notes[i] = (rand() % 81) / 4.0f;
    return e;
}

/* ------------------------------------------------------------------ */
/*  Vue : copie de la structure, filtree et triee                     */
/* ------------------------------------------------------------------ */
static int cmp_asc(const void *a, const void *b)
{
    float x = moyenne_etudiant((etudiant *)a), y = moyenne_etudiant((etudiant *)b);
    if (x < y) return -1;
    if (x > y) return 1;
    return strcmp(((const etudiant *)a)->nom, ((const etudiant *)b)->nom);
}
static int cmp_desc(const void *a, const void *b) { return cmp_asc(b, a); }

static void reconstruire(Struc s)
{
    free(vue);
    vue = NULL;
    nvue = total = 0;
    moy_gen = moy_max = 0;

    int n = compter(s);
    vue = malloc((size_t)(n > 0 ? n : 1) * sizeof *vue);
    if (vue == NULL) { dirty = false; return; }

    if (s == S_LISTE) {
        for (liste *p = lst; p != NULL; p = p->suivant) vue[nvue++] = *p->e;
    } else if (s == S_TABLEAU) {
        if (tab.taille > 0) memcpy(vue, tab.E, (size_t)tab.taille * sizeof *vue);
        nvue = tab.taille;
    } else {
        nvue = parcours_croissant_abr(abr, vue);
    }
    total = nvue;

    double somme = 0;
    for (int i = 0; i < total; i++) {
        float m = moyenne_etudiant(&vue[i]);
        somme += m;
        if (m > moy_max) moy_max = m;
    }
    if (total > 0) moy_gen = (float)(somme / total);

    if (topk > 0) {
        qsort(vue, (size_t)nvue, sizeof *vue, cmp_desc);
        if (topk < nvue) nvue = topk;
    } else if (ordre == 1) {
        qsort(vue, (size_t)nvue, sizeof *vue, cmp_asc);
    } else if (ordre == 2) {
        qsort(vue, (size_t)nvue, sizeof *vue, cmp_desc);
    }
    dirty = false;
}

/* ------------------------------------------------------------------ */
/*  Briques graphiques                                                 */
/* ------------------------------------------------------------------ */
static bool actif_ui(void) { return !modal_ouvert || dans_modal; }
static bool survol(Rectangle r) { return actif_ui() && CheckCollisionPointRec(GetMousePosition(), r); }

static void Rond(Rectangle r, float rayon, Color c)
{
    float m = r.width < r.height ? r.width : r.height;
    float k = rayon * 2 / m;
    DrawRectangleRounded(r, k > 1 ? 1 : k, 8, c);
}

static void Cadre(Rectangle r, float rayon, Color fond, Color bord)
{
    Rond(r, rayon, bord);
    Rond((Rectangle){ r.x + 1.5f, r.y + 1.5f, r.width - 3, r.height - 3 }, rayon > 1.5f ? rayon - 1.5f : rayon, fond);
}

static bool Bouton(Rectangle r, const char *t, Color c)
{
    bool sv = survol(r);
    bool presse = sv && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color f = presse ? ColorBrightness(c, -0.15f) : sv ? ColorBrightness(c, 0.15f) : c;
    Rond(r, 9, f);
    int tw = MeasureText(t, 18);
    DrawText(t, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - 18) / 2), 18, WHITE);
    if (sv) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return sv && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

/* champ de saisie ; renvoie true quand on appuie sur Entree dedans */
static bool Champ(Rectangle r, const char *titre, char *buf, int id, bool num, const char *indice)
{
    bool entree = false;
    bool sv = survol(r);

    if (sv) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { focus = id; clic_champ = true; }
    }
    if (focus == id && actif_ui()) {
        int n = (int)strlen(buf), c;
        while ((c = GetCharPressed()) > 0) {
            if (num) {
                if (c == ',') c = '.';
                if (!((c >= '0' && c <= '9') || c == '.')) continue;
            }
            if (c >= 32 && c <= 126 && n < 49) { buf[n++] = (char)c; buf[n] = '\0'; }
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && n > 0) buf[n - 1] = '\0';
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) entree = true;
    }

    if (titre[0]) DrawText(titre, (int)r.x, (int)r.y - 22, 16, COL_MUTED);
    Cadre(r, 9, COL_FIELD, focus == id ? COL_ACCENT : COL_LINE);

    int ty = (int)(r.y + (r.height - 18) / 2);
    BeginScissorMode((int)r.x + 4, (int)r.y, (int)r.width - 8, (int)r.height);
    if (buf[0] == '\0' && indice != NULL) DrawText(indice, (int)r.x + 12, ty, 18, COL_FAINT);
    else DrawText(buf, (int)r.x + 12, ty, 18, COL_TEXT);
    if (focus == id && ((int)(GetTime() * 2) % 2 == 0))
        DrawRectangle((int)r.x + 13 + MeasureText(buf, 18), ty, 2, 18, COL_ACCENT);
    EndScissorMode();
    return entree;
}

static const char *tronque(const char *t, int maxw, int taille)
{
    static char bufs[4][64];
    static int k = 0;
    char *b = bufs[k++ % 4];
    strncpy(b, t, 60);
    b[60] = '\0';
    if (MeasureText(b, taille) <= maxw) return b;
    int n = (int)strlen(b);
    while (n > 1 && MeasureText(b, taille) + MeasureText("..", taille) > maxw) b[--n] = '\0';
    strcat(b, "..");
    return b;
}

static Color couleur_moy(float m) { return m < 10 ? COL_ROUGE : m < 14 ? COL_ORANGE : COL_VERT; }

static void Carte(Rectangle r, const char *titre, const char *valeur, Color c)
{
    Cadre(r, 14, COL_PANEL, COL_LINE);
    Rond((Rectangle){ r.x + 14, r.y + 16, 4, r.height - 32 }, 2, c);
    DrawText(titre, (int)r.x + 30, (int)r.y + 14, 16, COL_MUTED);
    DrawText(valeur, (int)r.x + 30, (int)r.y + 38, 28, COL_TEXT);
}

static void dessiner_toast(float dt)
{
    if (toast_t <= 0) return;
    toast_t -= dt;
    float a = toast_t < 0.5f ? (toast_t < 0 ? 0 : toast_t / 0.5f) : 1.0f;
    int w = MeasureText(toast_txt, 18) + 48, h = 44;
    Rectangle r = { (GetScreenWidth() - w) / 2.0f, GetScreenHeight() - 76.0f, (float)w, (float)h };
    Rond(r, 12, Fade(COL_PANEL2, a));
    Rond((Rectangle){ r.x + 12, r.y + 12, 6, 20 }, 3, Fade(toast_c, a));
    DrawText(toast_txt, (int)r.x + 30, (int)r.y + 13, 18, Fade(COL_TEXT, a));
}

/* ------------------------------------------------------------------ */
/*  Actions du panneau de gauche                                       */
/* ------------------------------------------------------------------ */
static bool nombre(const char *s, float min, float max, float *v)
{
    char *fin;
    *v = strtof(s, &fin);
    return s[0] != '\0' && fin != s && *fin == '\0' && *v >= min && *v <= max;
}

static void changer(Struc *s, Struc n)
{
    if (*s == n) return;
    *s = n;
    dirty = true;
    scroll = 0;
    recherche_active = false;
}

static void action_generer(Struc s)
{
    float v;
    if (!nombre(buf_gen, 1, 20000, &v) || v != (int)v) { toast(COL_ROUGE, "Entrez un nombre entier entre 1 et 20000"); return; }
    int n = (int)v, ok = 0;
    for (int i = 0; i < n; i++)
        if (inserer(s, etudiant_alea())) ok++;
    toast(COL_VERT, "%d etudiant(s) genere(s)", ok);
    buf_gen[0] = '\0';
}

static void action_chercher(Struc s)
{
    float v;
    if (!nombre(buf_rech, 0, 20, &v)) { toast(COL_ROUGE, "Moyenne invalide (entre 0 et 20)"); return; }
    cible = arrondi(v);
    nb_trouves = compter_moy(s, cible);
    recherche_active = true;
    saut = nb_trouves > 0;
    if (nb_trouves > 0) toast(COL_VERT, "%d etudiant(s) avec la moyenne %.2f", nb_trouves, cible);
    else toast(COL_ORANGE, "Aucun etudiant avec la moyenne %.2f", cible);
}

static void action_topk(void)
{
    float v;
    if (!nombre(buf_topk, 1, 100000, &v) || v != (int)v) { toast(COL_ROUGE, "Entrez un entier superieur ou egal a 1"); return; }
    topk = (int)v;
    dirty = true;
    scroll = 0;
}

static void action_supprimer(Struc s)
{
    float v;
    if (!nombre(buf_supp, 0, 20, &v)) { toast(COL_ROUGE, "Moyenne invalide (entre 0 et 20)"); return; }
    v = arrondi(v);
    if (supprimer(s, v)) { toast(COL_VERT, "Etudiant de moyenne %.2f supprime", v); buf_supp[0] = '\0'; }
    else toast(COL_ORANGE, "Aucun etudiant avec la moyenne %.2f", v);
}

/* ------------------------------------------------------------------ */
/*  Ecran principal                                                    */
/* ------------------------------------------------------------------ */
static void ouvrir_formulaire(void)
{
    for (int i = 0; i < NB_CHAMPS; i++) champ[i][0] = '\0';
    sexe = 0;
    message = "";
    focus = 0;
    formulaire = true;
}

static void ecran(Struc *ps)
{
    Struc s = *ps;
    int W = GetScreenWidth(), H = GetScreenHeight();

    if (!formulaire && focus < 0) {
        if (IsKeyPressed(KEY_ONE)) changer(ps, S_LISTE);
        if (IsKeyPressed(KEY_TWO)) changer(ps, S_TABLEAU);
        if (IsKeyPressed(KEY_THREE)) changer(ps, S_ABR);
        s = *ps;
    }
    if (dirty) reconstruire(s);

    /* ---------- entete ---------- */
    Rond((Rectangle){ 24, 20, 42, 42 }, 12, COL_ACCENT);
    DrawText("E", 24 + (42 - MeasureText("E", 26)) / 2, 28, 26, WHITE);
    DrawText("Annuaire Etudiant", 78, 18, 26, COL_TEXT);
    DrawText(NOMS_STRUC[s], 78, 48, 16, COL_MUTED);

    float tw = 110, tg = 8;
    float tx = W - 24 - 3 * tw - 2 * tg;
    for (int i = 0; i < 3; i++) {
        Rectangle r = { tx + i * (tw + tg), 22, tw, 38 };
        if (Bouton(r, NOMS_ONGLET[i], (int)s == i ? COL_ACCENT : COL_PANEL2)) changer(ps, (Struc)i);
    }
    s = *ps;

    /* ---------- panneau de gauche ---------- */
    Rectangle sb = { 20, 90, 260, (float)(H - 110) };
    Cadre(sb, 16, COL_PANEL, COL_LINE);
    float x = sb.x + 16, iw = sb.width - 32, y = sb.y + 16;

    if (Bouton((Rectangle){ x, y, iw, 46 }, "+  Ajouter un etudiant", COL_VERT)) ouvrir_formulaire();
    y += 46 + 34;

    bool a_gen = Champ((Rectangle){ x, y, 128, 38 }, "Generer n etudiants", buf_gen, 10, true, "ex: 50");
    if (Bouton((Rectangle){ x + 136, y, iw - 136, 38 }, "Generer", COL_ACCENT)) a_gen = true;
    if (a_gen) action_generer(s);
    y += 38 + 38;

    bool a_rech = Champ((Rectangle){ x, y, 128, 38 }, "Rechercher une moyenne", buf_rech, 11, true, "ex: 12.50");
    if (Bouton((Rectangle){ x + 136, y, iw - 136, 38 }, "Chercher", COL_ACCENT)) a_rech = true;
    if (a_rech) action_chercher(s);
    y += 38 + 38;

    bool a_top = Champ((Rectangle){ x, y, 128, 38 }, "Les k meilleurs", buf_topk, 12, true, "ex: 5");
    if (Bouton((Rectangle){ x + 136, y, iw - 136, 38 }, "Top k", COL_ACCENT)) a_top = true;
    if (a_top) action_topk();
    y += 38 + 38;

    bool a_sup = Champ((Rectangle){ x, y, 128, 38 }, "Supprimer une moyenne", buf_supp, 13, true, "ex: 12.50");
    if (Bouton((Rectangle){ x + 136, y, iw - 136, 38 }, "Supprimer", COL_ROUGE)) a_sup = true;
    if (a_sup) action_supprimer(s);
    y += 38 + 22;

    if (Bouton((Rectangle){ x, y, iw, 38 }, "Reinitialiser la vue", COL_PANEL2)) {
        recherche_active = false;
        topk = 0;
        ordre = 0;
        scroll = 0;
        dirty = true;
    }
    DrawText("Touches 1 / 2 / 3 : changer de structure", (int)x, (int)(sb.y + sb.height - 28), 14, COL_FAINT);

    /* ---------- cartes de statistiques ---------- */
    float mx = 300, mw = W - 320.0f;
    float cg = 12, cw = (mw - 3 * cg) / 4;
    Carte((Rectangle){ mx, 90, cw, 76 }, "Etudiants", TextFormat("%d", total), COL_ACCENT);
    Carte((Rectangle){ mx + (cw + cg), 90, cw, 76 }, "Moyenne generale", total ? TextFormat("%.2f", moy_gen) : "-", COL_VERT);
    Carte((Rectangle){ mx + 2 * (cw + cg), 90, cw, 76 }, "Meilleure moyenne", total ? TextFormat("%.2f", moy_max) : "-", COL_ORANGE);
    if (s == S_LISTE) Carte((Rectangle){ mx + 3 * (cw + cg), 90, cw, 76 }, "Insertion en queue", "O(n)", COL_MUTED);
    else if (s == S_TABLEAU) Carte((Rectangle){ mx + 3 * (cw + cg), 90, cw, 76 }, "Capacite du tableau", TextFormat("%d", tab.capacite), COL_MUTED);
    else Carte((Rectangle){ mx + 3 * (cw + cg), 90, cw, 76 }, "Hauteur de l'arbre", TextFormat("%d", hauteur_abr(abr)), COL_MUTED);

    /* ---------- tableau des etudiants ---------- */
    Rectangle tp = { mx, 182, mw, (float)(H - 182 - 20) };
    Cadre(tp, 16, COL_PANEL, COL_LINE);

    DrawText(TextFormat("Etudiants (%d)", nvue), (int)tp.x + 20, (int)tp.y + 17, 20, COL_TEXT);
    int infox = (int)tp.x + 40 + MeasureText(TextFormat("Etudiants (%d)", nvue), 20);
    if (topk > 0) {
        DrawText(TextFormat("Top %d", topk), infox, (int)tp.y + 20, 16, COL_ACCENT);
        infox += MeasureText(TextFormat("Top %d", topk), 16) + 20;
    }
    if (recherche_active)
        DrawText(TextFormat("Recherche %.2f : %d trouve(s)", cible, nb_trouves), infox, (int)tp.y + 20, 16, COL_ORANGE);

    static const char *LIBELLES[] = { "Ordre : structure", "Ordre : croissant", "Ordre : decroissant" };
    if (Bouton((Rectangle){ tp.x + tp.width - 206, tp.y + 10, 190, 34 }, LIBELLES[ordre], COL_PANEL2) && topk == 0) {
        ordre = (ordre + 1) % 3;
        dirty = true;
    }

    float hy = tp.y + 54, hh = 34;
    Rond((Rectangle){ tp.x + 10, hy, tp.width - 20, hh }, 8, COL_PANEL2);
    static const float F[7] = { 0.06f, 0.24f, 0.19f, 0.08f, 0.12f, 0.25f, 0.06f };
    static const char *ENTETES[7] = { "#", "Nom", "Prenom", "Age", "Sexe", "Moyenne", "" };
    float cx[8], iw2 = tp.width - 56;
    cx[0] = tp.x + 28;
    for (int i = 0; i < 7; i++) cx[i + 1] = cx[i] + F[i] * iw2;
    for (int i = 0; i < 7; i++) DrawText(ENTETES[i], (int)cx[i] + (i == 1 ? 36 : 0), (int)hy + 9, 16, COL_MUTED);

    float by = hy + hh + 6, bh = tp.y + tp.height - by - 10;
    Rectangle corps = { tp.x, by, tp.width, bh };

    float contenu = (float)nvue * ROWH;
    float maxs = contenu > bh ? contenu - bh : 0;
    if (saut) {
        for (int i = 0; i < nvue; i++)
            if (moyenne_etudiant(&vue[i]) == cible) { scroll = (float)(i * ROWH - ROWH); break; }
        saut = false;
    }
    if (survol(corps)) scroll -= GetMouseWheelMove() * ROWH * 2;
    if (scroll > maxs) scroll = maxs;
    if (scroll < 0) scroll = 0;

    if (nvue == 0) {
        const char *m1 = "Aucun etudiant dans cette structure";
        const char *m2 = "Cliquez sur \"Ajouter\" ou \"Generer\" pour commencer";
        DrawText(m1, (int)(tp.x + (tp.width - MeasureText(m1, 22)) / 2), (int)(by + bh / 2 - 30), 22, COL_MUTED);
        DrawText(m2, (int)(tp.x + (tp.width - MeasureText(m2, 18)) / 2), (int)(by + bh / 2 + 4), 18, COL_FAINT);
    }

    int a_supprimer = -1;
    BeginScissorMode((int)tp.x, (int)by, (int)tp.width, (int)bh);
    int debut = (int)(scroll / ROWH);
    for (int i = debut; i < nvue; i++) {
        float ry = by - scroll + i * ROWH;
        if (ry > by + bh) break;
        etudiant *e = &vue[i];
        float m = moyenne_etudiant(e);
        Rectangle rr = { tp.x + 10, ry + 2, tp.width - 30, ROWH - 4 };
        bool dans = CheckCollisionPointRec(GetMousePosition(), corps);
        bool sv = dans && survol(rr);
        bool trouve = recherche_active && m == cible;

        if (trouve) Rond(rr, 8, Fade(COL_ORANGE, 0.20f));
        else if (sv) Rond(rr, 8, COL_PANEL2);
        else if (i % 2) Rond(rr, 8, Fade(WHITE, 0.025f));

        int ty = (int)(ry + (ROWH - 18) / 2);
        DrawText(TextFormat("%d", i + 1), (int)cx[0], ty, 18, COL_FAINT);

        /* avatar + nom */
        unsigned h = 0;
        for (const char *c = e->nom; *c; c++) h = h * 31 + (unsigned char)*c;
        DrawCircle((int)cx[1] + 14, (int)(ry + ROWH / 2), 15, ColorFromHSV((float)(h % 360), 0.55f, 0.80f));
        char ini[3] = { (char)toupper((unsigned char)e->prenom[0]), (char)toupper((unsigned char)e->nom[0]), '\0' };
        DrawText(ini, (int)cx[1] + 14 - MeasureText(ini, 14) / 2, (int)(ry + ROWH / 2) - 7, 14, WHITE);
        DrawText(tronque(e->nom, (int)(cx[2] - cx[1]) - 46, 18), (int)cx[1] + 36, ty, 18, COL_TEXT);
        DrawText(tronque(e->prenom, (int)(cx[3] - cx[2]) - 12, 18), (int)cx[2], ty, 18, COL_TEXT);
        DrawText(TextFormat("%d", e->age), (int)cx[3], ty, 18, COL_TEXT);

        bool homme = e->sexe == M;
        Color cs = homme ? (Color){ 110, 170, 255, 255 } : (Color){ 255, 130, 180, 255 };
        const char *ls = homme ? "Homme" : "Femme";
        Rond((Rectangle){ cx[4] - 2, ry + 10, (float)MeasureText(ls, 16) + 20, ROWH - 20.0f }, 8, Fade(cs, 0.18f));
        DrawText(ls, (int)cx[4] + 8, (int)(ry + (ROWH - 16) / 2), 16, cs);

        DrawText(TextFormat("%.2f", m), (int)cx[5], ty, 18, couleur_moy(m));
        float bw = (cx[6] - cx[5]) - 80 - 16;
        if (bw > 10) {
            Rond((Rectangle){ cx[5] + 64, ry + ROWH / 2.0f - 4, bw, 8 }, 4, COL_FIELD);
            if (m > 0) Rond((Rectangle){ cx[5] + 64, ry + ROWH / 2.0f - 4, bw * (m / 20.0f) < 8 ? 8 : bw * (m / 20.0f), 8 }, 4, couleur_moy(m));
        }

        Rectangle xr = { cx[6] + 4, ry + (ROWH - 28) / 2.0f, 28, 28 };
        bool sx = dans && survol(xr);
        Rond(xr, 8, sx ? COL_ROUGE : (sv ? COL_LINE : Fade(COL_LINE, 0.0f)));
        if (sv || sx) DrawText("x", (int)(xr.x + (xr.width - MeasureText("x", 18)) / 2), (int)(xr.y + 5), 18, WHITE);
        if (sx) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) a_supprimer = i;
        }
    }
    EndScissorMode();

    if (maxs > 0) {
        float th = bh * bh / contenu;
        if (th < 32) th = 32;
        float ty = by + (scroll / maxs) * (bh - th);
        Rond((Rectangle){ tp.x + tp.width - 12, by, 4, bh }, 2, COL_FIELD);
        Rond((Rectangle){ tp.x + tp.width - 12, ty, 4, th }, 2, COL_FAINT);
    }

    if (a_supprimer >= 0) {
        float m = moyenne_etudiant(&vue[a_supprimer]);
        if (supprimer(s, m)) toast(COL_VERT, "Etudiant supprime (moyenne %.2f)", m);
    }
}

/* ------------------------------------------------------------------ */
/*  Formulaire d'ajout (fenetre modale)                                */
/* ------------------------------------------------------------------ */
static bool valider(Struc s)
{
    etudiant e;
    float age, note;
    memset(&e, 0, sizeof e);

    if (champ[0][0] == '\0' || champ[1][0] == '\0') { message = "Nom et prenom obligatoires"; return false; }
    if (!nombre(champ[2], 1, 120, &age) || age != (int)age) { message = "Age invalide (entier entre 1 et 120)"; return false; }
    if (sexe == 0) { message = "Choisissez Homme ou Femme"; return false; }
    for (int i = 0; i < 5; i++) {
        if (!nombre(champ[3 + i], 0, 20, &note)) { message = "Chaque note doit etre entre 0 et 20"; return false; }
        e.notes[i] = note;
    }
    strcpy(e.nom, champ[0]);
    strcpy(e.prenom, champ[1]);
    e.age = (int)age;
    e.sexe = (Sexe)sexe;

    if (!inserer(s, e)) { message = "Memoire insuffisante"; return false; }
    toast(COL_VERT, "%s %s ajoute (moyenne %.2f)", e.prenom, e.nom, moyenne_etudiant(&e));
    return true;
}

static void champ_form(Rectangle r, const char *titre, int i, bool *fin)
{
    if (Champ(r, titre, champ[i], i, i >= 2, "")) {
        if (i == NB_CHAMPS - 1) *fin = true;
        else focus = i + 1;
    }
}

static void modal_formulaire(Struc s)
{
    int W = GetScreenWidth(), H = GetScreenHeight();
    DrawRectangle(0, 0, W, H, Fade(BLACK, 0.65f));

    float pw = W - 40 < 700 ? W - 40.0f : 700, ph = H - 40 < 500 ? H - 40.0f : 500;
    float px = (W - pw) / 2, py = (H - ph) / 2;
    Cadre((Rectangle){ px, py, pw, ph }, 18, COL_PANEL, COL_LINE);
    DrawText("Nouvel etudiant", (int)px + 28, (int)py + 22, 26, COL_TEXT);
    DrawText(NOMS_STRUC[s], (int)px + 28, (int)py + 54, 16, COL_MUTED);

    float marge = 28, ecart = 16, x = px + marge, w = pw - 2 * marge;
    float demi = (w - ecart) / 2, cinq = (w - 4 * ecart) / 5, h = 46;
    float y1 = py + 106, y2 = y1 + 88, y3 = y2 + 88;
    bool fin = false;

    champ_form((Rectangle){ x, y1, demi, h }, "Nom", 0, &fin);
    champ_form((Rectangle){ x + demi + ecart, y1, demi, h }, "Prenom", 1, &fin);

    champ_form((Rectangle){ x, y2, demi, h }, "Age", 2, &fin);
    float xs = x + demi + ecart, moitie = (demi - ecart) / 2;
    DrawText("Sexe", (int)xs, (int)y2 - 22, 16, COL_MUTED);
    if (Bouton((Rectangle){ xs, y2, moitie, h }, "Homme", sexe == 'M' ? COL_ACCENT : COL_PANEL2)) sexe = 'M';
    if (Bouton((Rectangle){ xs + moitie + ecart, y2, moitie, h }, "Femme", sexe == 'F' ? COL_ACCENT : COL_PANEL2)) sexe = 'F';

    for (int i = 0; i < 5; i++)
        champ_form((Rectangle){ x + i * (cinq + ecart), y3, cinq, h }, TextFormat("Note %d", i + 1), 3 + i, &fin);

    if (IsKeyPressed(KEY_TAB)) focus = (focus < 0 || focus >= NB_CHAMPS) ? 0 : (focus + 1) % NB_CHAMPS;

    DrawText(message, (int)x, (int)(y3 + h + 24), 18, COL_ORANGE);

    float yb = py + ph - 28 - h;
    if ((Bouton((Rectangle){ x, yb, demi, h }, "Valider", COL_VERT) || fin) && valider(s)) {
        formulaire = false;
        focus = -1;
    }
    if (Bouton((Rectangle){ x + demi + ecart, yb, demi, h }, "Annuler", COL_ROUGE) || IsKeyPressed(KEY_ESCAPE)) {
        formulaire = false;
        focus = -1;
        message = "";
    }
}

/* ------------------------------------------------------------------ */
int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1180, 720, "Annuaire Etudiant");
    SetWindowMinSize(980, 640);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    srand((unsigned)time(NULL));
    InitTab(&tab, 16);

    Struc s = S_LISTE;
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        modal_ouvert = formulaire;
        dans_modal = false;
        clic_champ = false;

        BeginDrawing();
        ClearBackground(COL_BG);
        ecran(&s);
        if (formulaire) {
            dans_modal = true;
            modal_formulaire(s);
            dans_modal = false;
        }
        dessiner_toast(dt);
        EndDrawing();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !clic_champ) focus = -1;
    }

    detruire_liste(&lst);
    LibTab(&tab);
    detruit_arbre(abr);
    free(vue);
    CloseWindow();
    return 0;
}
