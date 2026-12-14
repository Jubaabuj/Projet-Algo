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
#include "logo_data.h"

typedef enum { S_LISTE, S_TABLEAU, S_ABR } Struc;

static const char *NOMS_STRUC[] = { "Liste chainee", "Tableau trie", "Arbre binaire de recherche" };
static const char *NOMS_ONGLET[] = { "Liste", "Tableau", "ABR" };

/* ------------------------------------------------------------------ */
/*  Theme                                                              */
/* ------------------------------------------------------------------ */
static Color COL_BG      = { 15, 17, 26, 255 };
static Color COL_PANEL   = { 25, 29, 42, 255 };
static Color COL_PANEL2  = { 36, 41, 58, 255 };
static Color COL_FIELD   = { 18, 21, 32, 255 };
static Color COL_LINE    = { 52, 58, 80, 255 };
static Color COL_TEXT    = { 232, 236, 247, 255 };
static Color COL_MUTED   = { 138, 147, 173, 255 };
static Color COL_FAINT   = { 84, 92, 118, 255 };
static const Color COL_ACCENT  = { 94, 129, 255, 255 };
static const Color COL_VERT    = { 46, 184, 120, 255 };
static const Color COL_ROUGE   = { 232, 80, 96, 255 };
static const Color COL_ORANGE  = { 255, 171, 64, 255 };

static bool theme_clair = false;

static void appliquer_theme(bool clair)
{
    theme_clair = clair;
    if (clair) {
        COL_BG    = (Color){ 238, 241, 248, 255 };
        COL_PANEL = (Color){ 255, 255, 255, 255 };
        COL_PANEL2 = (Color){ 228, 232, 243, 255 };
        COL_FIELD = (Color){ 244, 246, 251, 255 };
        COL_LINE  = (Color){ 208, 214, 230, 255 };
        COL_TEXT  = (Color){ 28, 32, 48, 255 };
        COL_MUTED = (Color){ 96, 106, 134, 255 };
        COL_FAINT = (Color){ 150, 158, 182, 255 };
    } else {
        COL_BG    = (Color){ 15, 17, 26, 255 };
        COL_PANEL = (Color){ 25, 29, 42, 255 };
        COL_PANEL2 = (Color){ 36, 41, 58, 255 };
        COL_FIELD = (Color){ 18, 21, 32, 255 };
        COL_LINE  = (Color){ 52, 58, 80, 255 };
        COL_TEXT  = (Color){ 232, 236, 247, 255 };
        COL_MUTED = (Color){ 138, 147, 173, 255 };
        COL_FAINT = (Color){ 84, 92, 118, 255 };
    }
}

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
static int tri_col = 0;                /* 0 = ordre de la structure, 1 nom, 2 prenom, 3 age, 4 sexe, 5 moyenne */
static bool tri_asc = true;
static int filtre_sexe = 0;            /* 0 tous, 1 hommes, 2 femmes */
static int filtre_statut = 0;          /* 0 tous, 1 recus (>= 10), 2 ajournes (< 10) */
static float taux_reussite = 0;
static int topk = 0;                   /* 0 = tout afficher */
static bool recherche_active = false;
static float cible = 0;
static int nb_trouves = 0;
static bool saut = false;              /* defiler jusqu'au premier resultat */
static float scroll = 0;

/* ------------------------------------------------------------------ */
/*  Etat de l'interface                                                */
/* ------------------------------------------------------------------ */
static Texture2D logo_tex;             /* logo de l'application */
static bool graphes = false;           /* onglet Complexite affiche */
static bool formulaire = false;
static char champ[NB_CHAMPS][50];
static int sexe = 0;                   /* 0 = pas choisi, sinon 'M' ou 'F' */
static const char *message = "";

static char buf_gen[50], buf_rech[50], buf_topk[50], buf_supp[50];
static int focus = -1;                 /* 0..7 formulaire, 10..13 panneau gauche */
static bool clic_champ = false;
static bool modal_ouvert = false, dans_modal = false;

/* fenetre de detail : notes de chaque module d'un etudiant */
static bool detail_ouvert = false;
static bool detail_attente = false;    /* ignore le relachement du clic qui a ouvert la fenetre */
static etudiant detail_e;
static Struc detail_struc;
static float detail_moy_promo[5];
static int detail_rang = 0, detail_nb = 0;

/* modification d'un etudiant (formulaire pre-rempli) */
static bool en_modif = false;
static etudiant modif_orig;
static Struc modif_struc;

/* page de visualisation de l'arbre */
static bool arbre_vue = false;
static int arbre_prof = 4;
static NoeudABR *arbre_noeud_sv = NULL;

/* recherche par nom */
static char buf_nom[50], nom_filtre[50];

/* selection multiple (les etudiants sont identifies par leur contenu) */
static etudiant *sel = NULL;
static int nsel = 0, capsel = 0;

/* annulation de la derniere suppression */
static etudiant *undo_buf = NULL;
static int nundo = 0;
static Struc undo_struc;
static bool toast_undo = false;
/* confirmation avant de tout supprimer */
static bool confirm_ouvert = false;
static bool confirm_attente = false;   /* ignore le relachement du clic qui a ouvert la fenetre */
static int confirm_mode = 0;           /* 0 = tout supprimer, 1 = supprimer la selection */

static const char *MODULES[5] = { "Algorithmique", "Structures de donnees", "Analyse", "Algebre", "Anglais" };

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
    toast_undo = false;
}

static void annuler_suppression(void);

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

/* versions silencieuses : celles de liste.c affichent des messages dans la console */
static bool liste_existe(liste *l, float v)
{
    for (; l != NULL; l = l->suivant)
        if (fabsf(moyenne_etudiant(l->e) - v) < 0.001f) return true;
    return false;
}

static int liste_compter(liste *l, float v)
{
    int c = 0;
    for (; l != NULL; l = l->suivant)
        if (fabsf(moyenne_etudiant(l->e) - v) < 0.001f) c++;
    return c;
}

static liste *liste_supprimer(liste *l, float v)      /* premier etudiant trouve */
{
    liste *prec = NULL, *p = l;
    while (p != NULL && fabsf(moyenne_etudiant(p->e) - v) >= 0.001f) { prec = p; p = p->suivant; }
    if (p == NULL) return l;
    if (prec) prec->suivant = p->suivant;
    else l = p->suivant;
    free(p->e);
    free(p);
    return l;
}

static bool inserer(Struc s, etudiant e)
{
    if (s == S_LISTE) {
        etudiant *copie = malloc(sizeof *copie);
        if (copie == NULL) return false;
        *copie = e;
        lst = ajouter_listealea(lst, copie);
    } else if (s == S_TABLEAU) {
        if (!InserTab(&tab, e)) return false;
    } else {
        abr = inserer_abr(abr, e);
    }
    dirty = true;
    return true;
}

static bool tab_supprimer(TabEtu *t, float m)
{
    int d = 0, f = 0;
    if (Dichotomie(t, m, &d, &f) == -1) return false;
    for (int i = d; i < t->taille - 1; i++) t->E[i] = t->E[i + 1];
    t->taille--;
    return true;
}

/* ---- selection multiple ---- */
static bool meme_etu(const etudiant *a, const etudiant *b)
{
    if (a->age != b->age || a->sexe != b->sexe) return false;
    if (strcmp(a->nom, b->nom) != 0 || strcmp(a->prenom, b->prenom) != 0) return false;
    for (int i = 0; i < 5; i++)
        if (a->notes[i] != b->notes[i]) return false;
    return true;
}

static int sel_index(const etudiant *e)
{
    for (int i = 0; i < nsel; i++)
        if (meme_etu(&sel[i], e)) return i;
    return -1;
}

static void sel_vider(void) { nsel = 0; }

static void sel_retirer(const etudiant *e)
{
    int i = sel_index(e);
    if (i >= 0) sel[i] = sel[--nsel];
}

static bool sel_reserver(int n)
{
    if (n <= capsel) return true;
    int nc = capsel ? capsel : 64;
    while (nc < n) nc *= 2;
    etudiant *t = realloc(sel, (size_t)nc * sizeof *t);
    if (t == NULL) return false;
    sel = t;
    capsel = nc;
    return true;
}

static void sel_basculer(const etudiant *e)
{
    int i = sel_index(e);
    if (i >= 0) { sel[i] = sel[--nsel]; return; }
    if (!sel_reserver(nsel + 1)) return;
    sel[nsel++] = *e;
}

static void sel_tout(void)                 /* selectionne toutes les lignes affichees */
{
    if (nvue <= 0 || !sel_reserver(nvue)) return;
    memcpy(sel, vue, (size_t)nvue * sizeof *vue);
    nsel = nvue;
}

/* copie a plat de la structure (a liberer avec free) */
static etudiant *copie_plate(Struc s, int *n)
{
    int cnt = compter(s);
    etudiant *t = malloc((size_t)(cnt > 0 ? cnt : 1) * sizeof *t);
    *n = 0;
    if (t == NULL) return NULL;
    if (s == S_LISTE) {
        for (liste *p = lst; p != NULL; p = p->suivant) t[(*n)++] = *p->e;
    } else if (s == S_TABLEAU) {
        if (tab.taille > 0) memcpy(t, tab.E, (size_t)tab.taille * sizeof *t);
        *n = tab.taille;
    } else {
        *n = parcours_croissant_abr(abr, t);
    }
    return t;
}

/* supprime un etudiant precis de l'ABR (et pas un autre de meme moyenne) :
   on retire tous ceux de cette moyenne, puis on remet les autres */
static bool abr_supprimer_exact(const etudiant *cible_e)
{
    etudiant e = *cible_e;
    float m = moyenne_etudiant(&e);
    int n = taille_abr(abr);
    if (n <= 0) return false;

    etudiant *t = malloc((size_t)n * sizeof *t);
    if (t == NULL) return false;
    int cnt = parcours_croissant_abr(abr, t);
    int *mm = malloc((size_t)(cnt > 0 ? cnt : 1) * sizeof *mm);
    if (mm == NULL) { free(t); return false; }

    int nm = 0, trouve = -1;
    for (int i = 0; i < cnt; i++) {
        if (fabsf(moyenne_etudiant(&t[i]) - m) < 0.001f) {
            if (trouve < 0 && meme_etu(&t[i], &e)) trouve = nm;
            mm[nm++] = i;
        }
    }

    bool ok = trouve >= 0;
    if (ok) {
        for (int g = 0; g <= nm && compter_abr(abr, m) > 0; g++) {
            int sup = 0;
            abr = supprimer_abr(abr, m, &sup);
            if (!sup) break;
        }
        for (int k = 0; k < nm; k++)
            if (k != trouve) abr = inserer_abr(abr, t[mm[k]]);
    }
    free(mm);
    free(t);
    return ok;
}

/* supprime exactement cet etudiant de la structure */
static bool supprimer_etu(Struc s, const etudiant *cible_e)
{
    etudiant e = *cible_e;                 /* copie : le pointeur peut viser la structure elle-meme */
    float m = moyenne_etudiant(&e);
    bool ok = false;

    if (s == S_LISTE) {
        liste *prec = NULL, *p = lst;
        while (p != NULL && !meme_etu(p->e, &e)) { prec = p; p = p->suivant; }
        if (p != NULL) {
            if (prec) prec->suivant = p->suivant;
            else lst = p->suivant;
            free(p->e);
            free(p);
            ok = true;
        }
    } else if (s == S_TABLEAU) {
        int d = 0, f = 0;
        if (Dichotomie(&tab, m, &d, &f) != -1) {
            for (int i = d; i <= f && !ok; i++) {
                if (meme_etu(&tab.E[i], &e)) {
                    for (int j = i; j < tab.taille - 1; j++) tab.E[j] = tab.E[j + 1];
                    tab.taille--;
                    ok = true;
                }
            }
        }
    } else {
        ok = abr_supprimer_exact(&e);
    }
    if (ok) { sel_retirer(&e); dirty = true; }
    return ok;
}

/* supprime le premier etudiant de cette moyenne ; il est renvoye dans *out pour pouvoir l'annuler */
static bool supprimer(Struc s, float m, etudiant *out)
{
    int n = 0, idx = -1;
    etudiant *t = copie_plate(s, &n);
    if (t == NULL) return false;
    for (int i = 0; i < n && idx < 0; i++)
        if (fabsf(moyenne_etudiant(&t[i]) - m) < 0.001f) idx = i;
    bool ok = false;
    if (idx >= 0) {
        *out = t[idx];
        ok = supprimer_etu(s, &t[idx]);
    }
    free(t);
    return ok;
}

/* garde les etudiants supprimes pour "Annuler" (a appeler apres le toast de confirmation) */
static void memoriser_suppression(Struc s, const etudiant *t, int n)
{
    free(undo_buf);
    undo_buf = NULL;
    nundo = 0;
    if (n <= 0) return;
    undo_buf = malloc((size_t)n * sizeof *undo_buf);
    if (undo_buf == NULL) return;
    memcpy(undo_buf, t, (size_t)n * sizeof *undo_buf);
    nundo = n;
    undo_struc = s;
    toast_undo = true;
    toast_t = 6.0f;
}

static void annuler_suppression(void)
{
    if (nundo <= 0) { toast(COL_ORANGE, "Rien a annuler"); return; }
    for (int i = nundo - 1; i > 0; i--) {          /* melange : evite un ABR degenere */
        int j = rand() % (i + 1);
        etudiant tmp = undo_buf[i];
        undo_buf[i] = undo_buf[j];
        undo_buf[j] = tmp;
    }
    int ok = 0;
    for (int i = 0; i < nundo; i++)
        if (inserer(undo_struc, undo_buf[i])) ok++;
    free(undo_buf);
    undo_buf = NULL;
    nundo = 0;
    sel_vider();
    toast(COL_VERT, "%d etudiant(s) restaure(s) (%s)", ok, NOMS_ONGLET[undo_struc]);
}

/* supprime les etudiants coches */
static void supprimer_selection(Struc s)
{
    int n = nsel, nlot = 0;
    if (n <= 0) return;
    etudiant *lot = malloc((size_t)n * sizeof *lot);
    if (lot == NULL) return;
    memcpy(lot, sel, (size_t)n * sizeof *lot);
    for (int i = 0; i < n; i++)
        if (supprimer_etu(s, &lot[i])) lot[nlot++] = lot[i];
    sel_vider();
    if (nlot > 0) {
        toast(COL_VERT, "%d etudiant(s) supprime(s)", nlot);
        memoriser_suppression(s, lot, nlot);
    }
    free(lot);
}

/* ouvre la fenetre de detail : notes, moyenne de la structure et rang */
static void ouvrir_detail(Struc s, etudiant *e)
{
    int n = 0;
    detail_e = *e;
    detail_struc = s;
    detail_rang = 1;
    detail_nb = 0;
    memset(detail_moy_promo, 0, sizeof detail_moy_promo);

    etudiant *t = copie_plate(s, &n);
    if (t != NULL) {
        float m = moyenne_etudiant(e);
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < 5; k++) detail_moy_promo[k] += t[i].notes[k];
            if (moyenne_etudiant(&t[i]) > m + 0.0001f) detail_rang++;
        }
        if (n > 0) for (int k = 0; k < 5; k++) detail_moy_promo[k] /= n;
        detail_nb = n;
        free(t);
    }
    detail_ouvert = true;
    detail_attente = true;
}

static int compter_moy(Struc s, float m)
{
    if (s == S_LISTE) return liste_compter(lst, m);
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

/* noms lus dans nom.txt, prenomhomme.txt, prenomfemme.txt (charges une seule fois) */
typedef struct { char (*v)[50]; int n; } ListeNoms;
static ListeNoms L_NOM, L_PH, L_PF;

static void charger_noms(ListeNoms *L, const char *fichier)
{
    FILE *f = fopen(fichier, "r");
    if (f == NULL) return;
    int cap = 0;
    char mot[64];
    while (fscanf(f, "%63s", mot) == 1) {
        const char *p = mot;
        if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;   /* BOM UTF-8 */
        if (p[0] == '\0' || strlen(p) > 49) continue;
        bool ascii = true;                   /* la police par defaut n'affiche pas les accents */
        for (const char *c = p; *c; c++) if ((unsigned char)*c > 126) ascii = false;
        if (!ascii) continue;
        if (L->n == cap) {
            cap = cap ? cap * 2 : 256;
            char (*t)[50] = realloc(L->v, (size_t)cap * sizeof *t);
            if (t == NULL) break;
            L->v = t;
        }
        strcpy(L->v[L->n++], p);
    }
    fclose(f);
}

/* un nom au hasard dans le fichier charge, sinon dans la liste de secours */
static const char *choisir_nom(const ListeNoms *L, const char **secours, int ns)
{
    if (L->n > 0) return L->v[rand() % L->n];
    return secours[rand() % ns];
}

static etudiant etudiant_alea(void)
{
    etudiant e;
    memset(&e, 0, sizeof e);
    strcpy(e.nom, choisir_nom(&L_NOM, NOMS, NB(NOMS)));
    e.sexe = (rand() % 2) ? M : F;
    strcpy(e.prenom, e.sexe == M ? choisir_nom(&L_PH, PRENOMS_H, NB(PRENOMS_H))
                                 : choisir_nom(&L_PF, PRENOMS_F, NB(PRENOMS_F)));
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

/* tri choisi en cliquant sur l'en-tete d'une colonne */
static int cmp_tri(const void *a, const void *b)
{
    const etudiant *x = a, *y = b;
    int r = 0;
    if (tri_col == 5) {
        r = cmp_asc(a, b);
    } else {
        if (tri_col == 1) r = strcmp(x->nom, y->nom);
        else if (tri_col == 2) r = strcmp(x->prenom, y->prenom);
        else if (tri_col == 3) r = x->age - y->age;
        else if (tri_col == 4) r = (int)x->sexe - (int)y->sexe;
        if (r == 0) r = cmp_asc(a, b);
    }
    return tri_asc ? r : -r;
}

static bool contient_ci(const char *h, const char *n)
{
    size_t ln = strlen(n);
    if (ln == 0) return true;
    for (; *h; h++) {
        size_t i = 0;
        while (i < ln && h[i] && tolower((unsigned char)h[i]) == tolower((unsigned char)n[i])) i++;
        if (i == ln) return true;
    }
    return false;
}

static bool passe_filtres(etudiant *e)
{
    if (filtre_sexe == 1 && e->sexe != M) return false;
    if (filtre_sexe == 2 && e->sexe != F) return false;
    if (filtre_statut) {
        bool recu = moyenne_etudiant(e) >= 10;
        if (filtre_statut == 1 && !recu) return false;
        if (filtre_statut == 2 && recu) return false;
    }
    if (nom_filtre[0] && !contient_ci(e->nom, nom_filtre) && !contient_ci(e->prenom, nom_filtre)) return false;
    return true;
}

static void reconstruire(Struc s)
{
    free(vue);
    vue = NULL;
    nvue = total = 0;
    moy_gen = moy_max = 0;
    taux_reussite = 0;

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
    int reussis = 0;
    for (int i = 0; i < total; i++) {
        float m = moyenne_etudiant(&vue[i]);
        somme += m;
        if (m > moy_max) moy_max = m;
        if (m >= 10) reussis++;
    }
    if (total > 0) {
        moy_gen = (float)(somme / total);
        taux_reussite = 100.0f * reussis / total;
    }

    if (nom_filtre[0] || filtre_sexe || filtre_statut) {      /* filtres d'affichage */
        int k = 0;
        for (int i = 0; i < nvue; i++)
            if (passe_filtres(&vue[i])) vue[k++] = vue[i];
        nvue = k;
    }

    if (topk > 0) {
        qsort(vue, (size_t)nvue, sizeof *vue, cmp_desc);
        if (topk < nvue) nvue = topk;
    } else if (tri_col > 0) {
        qsort(vue, (size_t)nvue, sizeof *vue, cmp_tri);
    }
    dirty = false;
}

/* ------------------------------------------------------------------ */
/*  Briques graphiques                                                 */
/* ------------------------------------------------------------------ */
static bool actif_ui(void) { return !modal_ouvert || dans_modal; }

/* le message "Annuler" est dessine par-dessus l'interface : tant que la souris est dessus,
   le reste de l'interface ne doit pas reagir au clic */
static bool dessin_toast = false;

static bool souris_sur_toast(void)
{
    if (!toast_undo || toast_t <= 0.5f) return false;
    int w = MeasureText(toast_txt, 18) + 48 + 104;
    Rectangle r = { (GetScreenWidth() - w) / 2.0f, GetScreenHeight() - 76.0f, (float)w, 44.0f };
    return CheckCollisionPointRec(GetMousePosition(), r);
}

static bool survol(Rectangle r)
{
    return actif_ui() && (dessin_toast || !souris_sur_toast()) && CheckCollisionPointRec(GetMousePosition(), r);
}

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
    int lum = (299 * c.r + 587 * c.g + 114 * c.b) / 1000;      /* texte sombre sur fond clair */
    DrawText(t, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - 18) / 2), 18, lum > 170 ? COL_TEXT : WHITE);
    if (sv) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    return sv && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

/* case a cocher (le clic est gere par l'appelant) */
static void Case(Rectangle r, bool coche)
{
    Rond(r, 5, coche ? COL_ACCENT : COL_MUTED);
    if (!coche) {
        Rond((Rectangle){ r.x + 1.5f, r.y + 1.5f, r.width - 3, r.height - 3 }, 4, COL_FIELD);
    } else {
        Vector2 a = { r.x + 4, r.y + r.height / 2 };
        Vector2 b = { r.x + r.width / 2 - 1, r.y + r.height - 5 };
        Vector2 c = { r.x + r.width - 4, r.y + 5 };
        DrawLineEx(a, b, 2.0f, WHITE);
        DrawLineEx(b, c, 2.0f, WHITE);
    }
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
    static char bufs[4][160];
    static int k = 0;
    char *b = bufs[k++ % 4];
    strncpy(b, t, 150);
    b[150] = '\0';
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
    int bw = toast_undo ? 104 : 0;                 /* place du bouton Annuler */
    int w = MeasureText(toast_txt, 18) + 48 + bw, h = 44;
    Rectangle r = { (GetScreenWidth() - w) / 2.0f, GetScreenHeight() - 76.0f, (float)w, (float)h };
    Rond(r, 12, Fade(COL_PANEL2, a));
    Rond((Rectangle){ r.x + 12, r.y + 12, 6, 20 }, 3, Fade(toast_c, a));
    DrawText(toast_txt, (int)r.x + 30, (int)r.y + 13, 18, Fade(COL_TEXT, a));
    if (toast_undo && toast_t > 0.5f) {
        dessin_toast = true;
        bool clic = Bouton((Rectangle){ r.x + r.width - bw - 4, r.y + 6, (float)bw, 32 }, "Annuler", COL_ACCENT);
        dessin_toast = false;
        if (clic) annuler_suppression();
    }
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
    sel_vider();
    dirty = true;
    scroll = 0;
    recherche_active = false;
}

static void aller_page(Struc *ps, int i)           /* 0..2 structures, 3 complexite, 4 arbre */
{
    graphes = (i == 3);
    arbre_vue = (i == 4);
    if (i < 3) changer(ps, (Struc)i);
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
    etudiant e;
    if (supprimer(s, v, &e)) {
        toast(COL_VERT, "Etudiant de moyenne %.2f supprime", v);
        memoriser_suppression(s, &e, 1);
        buf_supp[0] = '\0';
    } else {
        toast(COL_ORANGE, "Aucun etudiant avec la moyenne %.2f", v);
    }
}

static void tout_supprimer(Struc s)
{
    if (s == S_LISTE) {
        detruire_liste(&lst);
        lst = NULL;
    } else if (s == S_TABLEAU) {
        LibTab(&tab);
        InitTab(&tab, 16);
    } else {
        detruit_arbre(abr);
        abr = NULL;
    }
    sel_vider();
    recherche_active = false;
    scroll = 0;
    dirty = true;
}

/* ------------------------------------------------------------------ */
/*  Mesures de complexite                                              */
/* ------------------------------------------------------------------ */
/* BENCH-BEGIN */
#define MAXPTS 8
#define BENCH_K 10
enum { OP_AJOUT, OP_RECH, OP_SUPP, OP_TOPK };

static double mesure[4][3][MAXPTS];    /* [operation][structure][point] en microsecondes */
static int tailles[MAXPTS];
static int npts = 0, npts_fait = 0;
static bool bench_actif = false;
static int bench_max = 5000;
static bool echelle_log = true;
static volatile int sink = 0;

/* nombre de repetitions par operation et par structure (liste, tableau, ABR) */
static const int REPS[4][3] = { { 30, 200, 2000 }, { 100, 5000, 5000 }, { 30, 100, 2000 }, { 1, 20000, 5000 } };

static etudiant etudiant_bench(void)
{
    etudiant e;
    memset(&e, 0, sizeof e);
    strcpy(e.nom, "Bench");
    strcpy(e.prenom, "Test");
    e.age = 20;
    e.sexe = M;
    for (int i = 0; i < 5; i++) e.notes[i] = (25 + rand() % 1976) / 100.0f;   /* 0.25 a 20 */
    return e;
}

static void ajout_queue(liste **tete, liste **queue, etudiant *e)
{
    liste *nd = creeNoeud(e);
    if (nd == NULL) { free(e); return; }
    if (*tete == NULL) *tete = *queue = nd;
    else { (*queue)->suivant = nd; *queue = nd; }
}

static void topk_abr_gui(NoeudABR *a, int k, int *c, etudiant *out)
{
    if (a == NULL || *c >= k) return;
    topk_abr_gui(a->droit, k, c, out);
    if (*c < k) out[(*c)++] = a->e;
    topk_abr_gui(a->gauche, k, c, out);
}

static double us_depuis(double t0, int reps) { return (GetTime() - t0) * 1e6 / reps; }

/* mesure les 4 operations sur les 3 structures pour la taille tailles[npts_fait] */
static void bench_pas(void)
{
    int idx = npts_fait, n = tailles[idx], k = BENCH_K;
    etudiant *src = malloc((size_t)n * sizeof *src);
    etudiant *ins = malloc(2000 * sizeof *ins);
    float *vals = malloc(5000 * sizeof *vals);
    if (src == NULL || ins == NULL || vals == NULL) { free(src); free(ins); free(vals); return; }

    etudiant zero;                     /* moyenne 0.00 : le pire cas pour les suppressions */
    memset(&zero, 0, sizeof zero);
    strcpy(zero.nom, "Zero");
    strcpy(zero.prenom, "Zero");
    zero.sexe = M;

    for (int i = 0; i < n; i++) src[i] = etudiant_bench();
    for (int i = 0; i < 2000; i++) ins[i] = etudiant_bench();
    for (int i = 0; i < 5000; i++) vals[i] = (rand() % 2000) / 100.0f + 0.004f;   /* jamais presente */

    etudiant out[BENCH_K];
    double t0;
    int reps;

    /* ---------- liste ---------- */
    {
        liste *L = NULL, *q = NULL;
        int nsup = REPS[OP_SUPP][0];
        for (int i = 0; i < n; i++) {
            etudiant *c = malloc(sizeof *c);
            if (c) { *c = src[i]; ajout_queue(&L, &q, c); }
        }
        for (int i = 0; i < nsup; i++) {
            etudiant *c = malloc(sizeof *c);
            if (c) { *c = zero; ajout_queue(&L, &q, c); }
        }

        reps = REPS[OP_RECH][0];
        t0 = GetTime();
        for (int r = 0; r < reps; r++) sink += liste_existe(L, vals[r]);
        mesure[OP_RECH][0][idx] = us_depuis(t0, reps);

        t0 = GetTime();                                  /* tri decroissant puis lecture des k premiers */
        trier_liste_decroissant(L);
        { liste *p = L; for (int i = 0; i < k && p; i++, p = p->suivant) out[i] = *p->e; }
        sink += out[0].age;
        mesure[OP_TOPK][0][idx] = us_depuis(t0, 1);

        reps = REPS[OP_AJOUT][0];
        etudiant **cp = malloc((size_t)reps * sizeof *cp);
        if (cp) {
            for (int r = 0; r < reps; r++) { cp[r] = malloc(sizeof **cp); if (cp[r]) *cp[r] = ins[r]; }
            t0 = GetTime();
            for (int r = 0; r < reps; r++) if (cp[r]) L = ajouter_listealea(L, cp[r]);
            mesure[OP_AJOUT][0][idx] = us_depuis(t0, reps);
            free(cp);
        }

        t0 = GetTime();
        for (int r = 0; r < nsup; r++) L = liste_supprimer(L, 0.0f);
        mesure[OP_SUPP][0][idx] = us_depuis(t0, nsup);
        detruire_liste(&L);
    }

    /* ---------- tableau ---------- */
    {
        int nsup = REPS[OP_SUPP][1];
        TabEtu t = { NULL, 0, 0 };
        if (InitTab(&t, n + nsup + REPS[OP_AJOUT][1] + 16)) {
            memcpy(t.E, src, (size_t)n * sizeof *src);
            for (int i = 0; i < nsup; i++) t.E[n + i] = zero;
            t.taille = n + nsup;
            qsort(t.E, (size_t)t.taille, sizeof *t.E, cmp_asc);

            reps = REPS[OP_RECH][1];
            t0 = GetTime();
            for (int r = 0; r < reps; r++) { int d, f; sink += Dichotomie(&t, vals[r], &d, &f); }
            mesure[OP_RECH][1][idx] = us_depuis(t0, reps);

            reps = REPS[OP_TOPK][1];
            t0 = GetTime();
            for (int r = 0; r < reps; r++) {
                for (int i = 0; i < k; i++) out[i] = t.E[t.taille - 1 - i];
                sink += out[0].age;
            }
            mesure[OP_TOPK][1][idx] = us_depuis(t0, reps);

            reps = REPS[OP_AJOUT][1];
            t0 = GetTime();
            for (int r = 0; r < reps; r++) InserTab(&t, ins[r]);
            mesure[OP_AJOUT][1][idx] = us_depuis(t0, reps);

            t0 = GetTime();
            for (int r = 0; r < nsup; r++) tab_supprimer(&t, 0.0f);
            mesure[OP_SUPP][1][idx] = us_depuis(t0, nsup);
            LibTab(&t);
        }
    }

    /* ---------- ABR ---------- */
    {
        NoeudABR *A = NULL;
        int nsup = REPS[OP_SUPP][2];
        for (int i = 0; i < n; i++) A = inserer_abr(A, src[i]);
        for (int i = 0; i < nsup; i++) A = inserer_abr(A, zero);

        reps = REPS[OP_RECH][2];
        t0 = GetTime();
        for (int r = 0; r < reps; r++) sink += rechercher_abr(A, vals[r]);
        mesure[OP_RECH][2][idx] = us_depuis(t0, reps);

        reps = REPS[OP_TOPK][2];
        t0 = GetTime();
        for (int r = 0; r < reps; r++) { int c = 0; topk_abr_gui(A, k, &c, out); sink += out[0].age; }
        mesure[OP_TOPK][2][idx] = us_depuis(t0, reps);

        reps = REPS[OP_AJOUT][2];
        t0 = GetTime();
        for (int r = 0; r < reps; r++) A = inserer_abr(A, ins[r]);
        mesure[OP_AJOUT][2][idx] = us_depuis(t0, reps);

        t0 = GetTime();
        for (int r = 0; r < nsup; r++) { int ok = 0; A = supprimer_abr(A, 0.0f, &ok); }
        mesure[OP_SUPP][2][idx] = us_depuis(t0, nsup);
        detruit_arbre(A);
    }

    free(src);
    free(ins);
    free(vals);
}
/* BENCH-END */

static void lancer_bench(void)
{
    memset(mesure, 0, sizeof mesure);
    npts = MAXPTS;
    for (int i = 0; i < MAXPTS; i++) tailles[i] = bench_max * (i + 1) / MAXPTS;
    npts_fait = 0;
    bench_actif = true;
}

static const Color COL_S[3] = { { 255, 125, 92, 255 }, { 94, 129, 255, 255 }, { 46, 184, 120, 255 } };
static const char *OPS[4] = { "Ajout", "Recherche", "Suppression", "Top-k  (k = 10)" };
static const char *CAS[4] = { "cas moyen", "pire cas : moyenne absente", "pire cas : plus petite moyenne", "10 meilleurs" };
static const char *THEO[4] = {
    "Theorie :  Liste O(n)   Tableau O(n)   ABR O(h)",
    "Theorie :  Liste O(n)   Tableau O(log n)   ABR O(h)",
    "Theorie :  Liste O(n)   Tableau O(n)   ABR O(h)",
    "Theorie :  Liste O(n^2)   Tableau O(k)   ABR O(h + k)"
};
static const char *NOMS_S[3] = { "Liste", "Tableau", "ABR" };

static const char *fmt_us(double v)
{
    static char b[6][32];
    static int k = 0;
    char *s = b[k++ % 6];
    if (v >= 1e6) snprintf(s, 32, "%.1f s", v / 1e6);
    else if (v >= 1e3) snprintf(s, 32, "%.1f ms", v / 1e3);
    else if (v >= 10) snprintf(s, 32, "%.0f us", v);
    else if (v >= 1) snprintf(s, 32, "%.1f us", v);
    else snprintf(s, 32, "%.2f us", v);
    return s;
}

static double nice_max(double v)
{
    if (v <= 0) return 1;
    double p = pow(10, floor(log10(v)));
    double m = v / p;
    return (m <= 1 ? 1 : m <= 2 ? 2 : m <= 5 ? 5 : 10) * p;
}

static float ypos(double v, double lo, double hi, Rectangle pr)
{
    double f;
    if (echelle_log) { if (v < 1e-3) v = 1e-3; f = (log10(v) - lo) / (hi - lo); }
    else f = v / hi;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    return (float)(pr.y + pr.height * (1 - f));
}

static void graphe(Rectangle r, int op)
{
    Cadre(r, 16, COL_PANEL, COL_LINE);
    DrawText(OPS[op], (int)r.x + 20, (int)r.y + 14, 20, COL_TEXT);
    DrawText(CAS[op], (int)(r.x + r.width - 20 - MeasureText(CAS[op], 14)), (int)r.y + 19, 14, COL_MUTED);
    DrawText(tronque(THEO[op], (int)r.width - 40, 14), (int)r.x + 20, (int)r.y + 42, 14, COL_FAINT);

    Rectangle pr = { r.x + 80, r.y + 68, r.width - 80 - 26, r.height - 68 - 42 };
    if (npts_fait == 0) {
        const char *m = bench_actif ? "Mesure en cours..." : "Cliquez sur \"Lancer les mesures\"";
        DrawText(m, (int)(pr.x + (pr.width - MeasureText(m, 18)) / 2), (int)(pr.y + pr.height / 2 - 9), 18, COL_MUTED);
        return;
    }

    int pf = npts_fait;
    double xmax = tailles[npts - 1], vmax = 0, vmin = 1e18;
    for (int st = 0; st < 3; st++)
        for (int p = 0; p < pf; p++) {
            double v = mesure[op][st][p];
            if (v > vmax) vmax = v;
            if (v > 0 && v < vmin) vmin = v;
        }
    if (vmax <= 0) vmax = 1;
    if (vmin > vmax) vmin = vmax;

    double lo = 0, hi;
    if (echelle_log) {
        lo = floor(log10(vmin < 1e-3 ? 1e-3 : vmin));
        hi = ceil(log10(vmax));
        if (hi <= lo) hi = lo + 1;
    } else {
        hi = nice_max(vmax);
    }

    /* grille et graduations de l'axe y */
    if (echelle_log) {
        for (int e = (int)lo; e <= (int)hi; e++) {
            float y = ypos(pow(10, e), lo, hi, pr);
            DrawLine((int)pr.x, (int)y, (int)(pr.x + pr.width), (int)y, Fade(COL_LINE, 0.8f));
            const char *l = fmt_us(pow(10, e));
            DrawText(l, (int)(pr.x - 10 - MeasureText(l, 14)), (int)y - 7, 14, COL_MUTED);
        }
    } else {
        for (int j = 0; j <= 4; j++) {
            float y = (float)(pr.y + pr.height * (1 - j / 4.0));
            DrawLine((int)pr.x, (int)y, (int)(pr.x + pr.width), (int)y, Fade(COL_LINE, 0.8f));
            const char *l = fmt_us(hi * j / 4);
            DrawText(l, (int)(pr.x - 10 - MeasureText(l, 14)), (int)y - 7, 14, COL_MUTED);
        }
    }
    for (int j = 0; j <= 4; j++) {
        float x = pr.x + pr.width * j / 4;
        const char *l = TextFormat("%d", (int)(xmax * j / 4));
        DrawText(l, (int)(x - MeasureText(l, 14) / 2), (int)(pr.y + pr.height + 8), 14, COL_MUTED);
    }
    const char *at = "Nombre d'etudiants";
    DrawText(at, (int)(pr.x + (pr.width - MeasureText(at, 12)) / 2), (int)(pr.y + pr.height + 26), 12, COL_FAINT);

    /* courbes */
    for (int st = 0; st < 3; st++) {
        for (int p = 1; p < pf; p++) {
            Vector2 a = { (float)(pr.x + pr.width * tailles[p - 1] / xmax), ypos(mesure[op][st][p - 1], lo, hi, pr) };
            Vector2 b = { (float)(pr.x + pr.width * tailles[p] / xmax), ypos(mesure[op][st][p], lo, hi, pr) };
            DrawLineEx(a, b, 2.5f, COL_S[st]);
        }
        for (int p = 0; p < pf; p++)
            DrawCircle((int)(pr.x + pr.width * tailles[p] / xmax), (int)ypos(mesure[op][st][p], lo, hi, pr), 3.5f, COL_S[st]);
    }

    /* info-bulle au survol */
    if (survol(pr)) {
        int p = (int)lround((GetMouseX() - pr.x) / pr.width * npts - 1);
        if (p < 0) p = 0;
        if (p >= pf) p = pf - 1;
        float px = (float)(pr.x + pr.width * tailles[p] / xmax);
        DrawLine((int)px, (int)pr.y, (int)px, (int)(pr.y + pr.height), Fade(COL_TEXT, 0.25f));
        float bw = 190, bh = 28 + 3 * 22;
        float bx = px + 14 + bw > r.x + r.width - 6 ? px - 14 - bw : px + 14;
        float by = pr.y + 6;
        Cadre((Rectangle){ bx, by, bw, bh }, 10, COL_PANEL2, COL_LINE);
        DrawText(TextFormat("n = %d", tailles[p]), (int)bx + 12, (int)by + 8, 16, COL_TEXT);
        for (int st = 0; st < 3; st++) {
            float ly = by + 30 + st * 22;
            DrawCircle((int)bx + 18, (int)ly + 8, 5, COL_S[st]);
            DrawText(NOMS_S[st], (int)bx + 30, (int)ly, 16, COL_MUTED);
            const char *v = fmt_us(mesure[op][st][p]);
            DrawText(v, (int)(bx + bw - 12 - MeasureText(v, 16)), (int)ly, 16, COL_TEXT);
        }
    }
}

static void ecran_graphes(void)
{
    int W = GetScreenWidth(), H = GetScreenHeight();
    Rectangle st = { 20, 90, (float)(W - 40), 58 };
    Cadre(st, 14, COL_PANEL, COL_LINE);
    float x = st.x + 16, y = st.y + 10;

    Rectangle b = { x, y, 180, 38 };
    if (bench_actif) {
        Rond(b, 9, COL_FIELD);
        float f = (float)npts_fait / npts;
        if (f > 0) Rond((Rectangle){ b.x, b.y, b.width * f < 12 ? 12 : b.width * f, b.height }, 9, Fade(COL_ACCENT, 0.55f));
        const char *t = TextFormat("Mesure : n = %d", tailles[npts_fait < npts ? npts_fait : npts - 1]);
        DrawText(t, (int)(b.x + (b.width - MeasureText(t, 16)) / 2), (int)b.y + 11, 16, COL_TEXT);
    } else if (Bouton(b, "Lancer les mesures", COL_ACCENT)) {
        lancer_bench();
    }
    x += 180 + 18;

    DrawText("Max", (int)x, (int)y + 11, 16, COL_MUTED);
    x += MeasureText("Max", 16) + 10;
    static const int PRE[3] = { 2000, 5000, 10000 };
    for (int i = 0; i < 3; i++) {
        Color c = bench_max == PRE[i] ? (Color){ 60, 80, 160, 255 } : COL_PANEL2;
        if (Bouton((Rectangle){ x, y, 66, 38 }, TextFormat("%d", PRE[i]), c) && !bench_actif) bench_max = PRE[i];
        x += 72;
    }
    x += 8;
    if (Bouton((Rectangle){ x, y, 160, 38 }, echelle_log ? "Echelle log" : "Echelle lineaire", COL_PANEL2)) echelle_log = !echelle_log;

    float lw = 0;
    for (int i = 0; i < 3; i++) lw += 18 + MeasureText(NOMS_S[i], 16) + 22;
    float lx = st.x + st.width - 16 - lw;
    for (int i = 0; i < 3; i++) {
        DrawCircle((int)lx + 6, (int)y + 19, 6, COL_S[i]);
        DrawText(NOMS_S[i], (int)lx + 18, (int)y + 11, 16, COL_TEXT);
        lx += 18 + MeasureText(NOMS_S[i], 16) + 22;
    }

    float gy = 160, gap = 14;
    float cw = (W - 40 - gap) / 2, ch = (H - 20 - gy - gap) / 2;
    for (int op = 0; op < 4; op++)
        graphe((Rectangle){ 20 + (op % 2) * (cw + gap), gy + (op / 2) * (ch + gap), cw, ch }, op);
}

/* ------------------------------------------------------------------ */
/*  Visualisation de l'arbre binaire de recherche                      */
/* ------------------------------------------------------------------ */
static int niveaux_abr(NoeudABR *a)
{
    if (a == NULL) return 0;
    int g = niveaux_abr(a->gauche), d = niveaux_abr(a->droit);
    return 1 + (g > d ? g : d);
}

static void dessiner_noeud(NoeudABR *a, int d, int maxd, float x0, float x1, float y, float dy, float rayon)
{
    if (a == NULL) return;
    float cx = (x0 + x1) / 2;

    if (d + 1 < maxd) {
        float ny = y + dy;
        if (a->gauche != NULL) DrawLineEx((Vector2){ cx, y }, (Vector2){ (x0 + cx) / 2, ny }, 2.0f, COL_FAINT);
        if (a->droit != NULL) DrawLineEx((Vector2){ cx, y }, (Vector2){ (cx + x1) / 2, ny }, 2.0f, COL_FAINT);
        dessiner_noeud(a->gauche, d + 1, maxd, x0, cx, ny, dy, rayon);
        dessiner_noeud(a->droit, d + 1, maxd, cx, x1, ny, dy, rayon);
    }

    float m = moyenne_etudiant(&a->e);
    bool sv = actif_ui() && CheckCollisionPointCircle(GetMousePosition(), (Vector2){ cx, y }, rayon);
    DrawCircle((int)cx, (int)y, rayon + 2, sv ? COL_TEXT : COL_LINE);
    DrawCircle((int)cx, (int)y, rayon, couleur_moy(m));
    const char *t = TextFormat("%.2f", m);
    DrawText(t, (int)(cx - MeasureText(t, 12) / 2.0f), (int)y - 6, 12, WHITE);

    if (d + 1 >= maxd) {                       /* sous-arbre non affiche : on indique sa taille */
        int cache = taille_abr(a->gauche) + taille_abr(a->droit);
        if (cache > 0) {
            const char *h = TextFormat("+%d", cache);
            DrawText(h, (int)(cx - MeasureText(h, 12) / 2.0f), (int)(y + rayon + 6), 12, COL_MUTED);
        }
    }
    if (sv) {
        arbre_noeud_sv = a;
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
}

static void ecran_arbre(void)
{
    int W = GetScreenWidth(), H = GetScreenHeight();
    arbre_noeud_sv = NULL;

    Rectangle st = { 20, 90, (float)(W - 40), 58 };
    Cadre(st, 14, COL_PANEL, COL_LINE);
    float x = st.x + 16, y = st.y + 10;
    DrawText("Niveaux affiches", (int)x, (int)y + 11, 16, COL_MUTED);
    x += MeasureText("Niveaux affiches", 16) + 14;
    if (Bouton((Rectangle){ x, y, 38, 38 }, "-", COL_PANEL2) && arbre_prof > 1) arbre_prof--;
    x += 46;
    DrawText(TextFormat("%d", arbre_prof), (int)x, (int)y + 10, 18, COL_TEXT);
    x += 24;
    if (Bouton((Rectangle){ x, y, 38, 38 }, "+", COL_PANEL2) && arbre_prof < 5) arbre_prof++;
    x += 60;
    DrawText(TextFormat("%d noeud(s)   hauteur %d", taille_abr(abr), hauteur_abr(abr)), (int)x, (int)y + 11, 16, COL_MUTED);

    static const char *LEG[3] = { "< 10", "10 a 14", ">= 14" };
    Color cl[3] = { COL_ROUGE, COL_ORANGE, COL_VERT };
    float lw = 0;
    for (int i = 0; i < 3; i++) lw += 18 + MeasureText(LEG[i], 16) + 22;
    float lx = st.x + st.width - 16 - lw;
    for (int i = 0; i < 3; i++) {
        DrawCircle((int)lx + 6, (int)y + 19, 6, cl[i]);
        DrawText(LEG[i], (int)lx + 18, (int)y + 11, 16, COL_TEXT);
        lx += 18 + MeasureText(LEG[i], 16) + 22;
    }

    Rectangle pr = { 20, 160, (float)(W - 40), (float)(H - 180) };
    Cadre(pr, 16, COL_PANEL, COL_LINE);
    if (abr == NULL) {
        const char *m1 = "L'arbre est vide";
        const char *m2 = "Ajoutez des etudiants depuis l'onglet ABR pour les voir ici";
        DrawText(m1, (int)(pr.x + (pr.width - MeasureText(m1, 22)) / 2), (int)(pr.y + pr.height / 2 - 30), 22, COL_MUTED);
        DrawText(m2, (int)(pr.x + (pr.width - MeasureText(m2, 18)) / 2), (int)(pr.y + pr.height / 2 + 4), 18, COL_FAINT);
        return;
    }

    int maxd = niveaux_abr(abr);
    if (maxd > arbre_prof) maxd = arbre_prof;
    float feuilles = (float)(1 << (maxd - 1));
    float slot = (pr.width - 40) / feuilles;
    float rayon = slot / 2 - 4;
    if (rayon > 24) rayon = 24;
    float y0 = pr.y + 44, y1 = pr.y + pr.height - 52;
    float dy = maxd > 1 ? (y1 - y0) / (maxd - 1) : 0;
    if (maxd > 1 && dy / 2 - 8 < rayon) rayon = dy / 2 - 8;
    if (rayon < 10) rayon = 10;
    dessiner_noeud(abr, 0, maxd, pr.x + 20, pr.x + pr.width - 20, y0, dy, rayon);

    if (arbre_noeud_sv != NULL) {
        etudiant *e = &arbre_noeud_sv->e;
        char l1[120], l2[64];
        snprintf(l1, sizeof l1, "%s %s", e->prenom, e->nom);
        snprintf(l2, sizeof l2, "Moyenne %.2f  -  %d ans", moyenne_etudiant(e), e->age);
        int bw = MeasureText(l1, 16);
        if (MeasureText(l2, 14) > bw) bw = MeasureText(l2, 14);
        bw += 28;
        Vector2 mp = GetMousePosition();
        float bx = mp.x + 18, by = mp.y + 18;
        if (bx + bw > W - 6) bx = mp.x - 18 - bw;
        if (by + 62 > H - 6) by = mp.y - 18 - 62;
        Cadre((Rectangle){ bx, by, (float)bw, 62 }, 10, COL_PANEL2, COL_LINE);
        DrawText(l1, (int)bx + 14, (int)by + 10, 16, COL_TEXT);
        DrawText(l2, (int)bx + 14, (int)by + 32, 14, COL_MUTED);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ouvrir_detail(S_ABR, e);
    }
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
    en_modif = false;
    formulaire = true;
}

/* ouvre le formulaire pre-rempli avec cet etudiant */
static void ouvrir_modification(const etudiant *e)
{
    ouvrir_formulaire();
    en_modif = true;
    modif_orig = *e;
    modif_struc = detail_struc;
    snprintf(champ[0], sizeof champ[0], "%s", e->nom);
    snprintf(champ[1], sizeof champ[1], "%s", e->prenom);
    snprintf(champ[2], sizeof champ[2], "%d", e->age);
    sexe = e->sexe == M ? 'M' : 'F';
    for (int k = 0; k < 5; k++) snprintf(champ[3 + k], sizeof champ[3 + k], "%g", e->notes[k]);
}

static void ecran(Struc *ps)
{
    Struc s = *ps;
    int W = GetScreenWidth(), H = GetScreenHeight();

    if (!formulaire && !detail_ouvert && !confirm_ouvert) {
        bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (ctrl && IsKeyPressed(KEY_Z)) annuler_suppression();
        if (ctrl && IsKeyPressed(KEY_N) && !graphes && !arbre_vue) ouvrir_formulaire();
        if (!ctrl && focus < 0) {
            if (IsKeyPressed(KEY_ONE)) aller_page(ps, 0);
            if (IsKeyPressed(KEY_TWO)) aller_page(ps, 1);
            if (IsKeyPressed(KEY_THREE)) aller_page(ps, 2);
            if (IsKeyPressed(KEY_FOUR)) aller_page(ps, 3);
            if (IsKeyPressed(KEY_FIVE)) aller_page(ps, 4);
            if (IsKeyPressed(KEY_T)) appliquer_theme(!theme_clair);
        }
        s = *ps;
    }
    if (dirty) reconstruire(s);

    /* ---------- entete ---------- */
    DrawTexturePro(logo_tex, (Rectangle){ 0, 0, (float)logo_tex.width, (float)logo_tex.height },
                   (Rectangle){ 18, 12, 60, 60 }, (Vector2){ 0, 0 }, 0, WHITE);
    DrawText("Annuaire Etudiant", 88, 18, 26, COL_TEXT);
    const char *sous;
    if (graphes) sous = "Complexite : mesures reelles des trois structures";
    else if (arbre_vue) sous = "Visualisation de l'arbre binaire de recherche";
    else sous = TextFormat("%s  |  %s", NOMS_STRUC[s],
                           s == S_LISTE ? "insertion en queue O(n)"
                           : s == S_TABLEAU ? TextFormat("capacite %d", tab.capacite)
                           : TextFormat("hauteur %d", hauteur_abr(abr)));
    DrawText(sous, 88, 48, 16, COL_MUTED);

    static const char *ONGLETS[5] = { "Liste", "Tableau", "ABR", "Complexite", "Arbre" };
    int page = graphes ? 3 : arbre_vue ? 4 : (int)s;
    float tw = 100, tg = 8;
    float tx = W - 24 - 5 * tw - 4 * tg;
    for (int i = 0; i < 5; i++) {
        Rectangle r = { tx + i * (tw + tg), 22, tw, 38 };
        if (Bouton(r, ONGLETS[i], i == page ? COL_ACCENT : COL_PANEL2)) aller_page(ps, i);
    }
    s = *ps;
    if (graphes) { ecran_graphes(); return; }
    if (arbre_vue) { ecran_arbre(); return; }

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
        tri_col = 0;
        tri_asc = true;
        filtre_sexe = filtre_statut = 0;
        buf_nom[0] = '\0';
        scroll = 0;
        dirty = true;
    }
    y += 38 + 12;
    if (Bouton((Rectangle){ x, y, iw, 38 }, "Tout supprimer", (Color){ 150, 50, 62, 255 })) {
        if (total > 0) { confirm_mode = 0; confirm_ouvert = true; confirm_attente = true; }
        else toast(COL_ORANGE, "Aucun etudiant a supprimer");
    }
    y += 38 + 12;
    if (Bouton((Rectangle){ x, y, iw, 34 }, theme_clair ? "Theme : clair" : "Theme : sombre", COL_PANEL2))
        appliquer_theme(!theme_clair);
    DrawText("1-5 onglets    T theme", (int)x, (int)(sb.y + sb.height - 50), 14, COL_FAINT);
    DrawText("Ctrl+N   Ctrl+Z   Suppr", (int)x, (int)(sb.y + sb.height - 28), 14, COL_FAINT);

    /* ---------- cartes de statistiques ---------- */
    float mx = 300, mw = W - 320.0f;
    float cg = 12, cw = (mw - 3 * cg) / 4;
    Carte((Rectangle){ mx, 90, cw, 76 }, "Etudiants", TextFormat("%d", total), COL_ACCENT);
    Carte((Rectangle){ mx + (cw + cg), 90, cw, 76 }, "Moyenne generale", total ? TextFormat("%.2f", moy_gen) : "-", COL_VERT);
    Carte((Rectangle){ mx + 2 * (cw + cg), 90, cw, 76 }, "Meilleure moyenne", total ? TextFormat("%.2f", moy_max) : "-", COL_ORANGE);
    Carte((Rectangle){ mx + 3 * (cw + cg), 90, cw, 76 }, "Taux de reussite",
          total ? TextFormat("%.0f%%", taux_reussite) : "-", couleur_moy(taux_reussite / 5));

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

    /* barre d'outils : recherche par nom, filtres, suppression de la selection */
    float oy = tp.y + 52;
    if (nsel > 0 && Bouton((Rectangle){ tp.x + tp.width - 186, tp.y + 10, 170, 34 }, TextFormat("Supprimer (%d)", nsel), COL_ROUGE)) {
        if (nsel == 1) supprimer_selection(s);
        else { confirm_mode = 1; confirm_ouvert = true; confirm_attente = true; }
    }
    Champ((Rectangle){ tp.x + 14, oy, 230, 34 }, "", buf_nom, 14, false, "Nom ou prenom...");
    if (strcmp(buf_nom, nom_filtre) != 0) { strcpy(nom_filtre, buf_nom); dirty = true; scroll = 0; }

    static const char *L_SEXE[3] = { "Sexe : tous", "Sexe : hommes", "Sexe : femmes" };
    static const char *L_STAT[3] = { "Tous les statuts", "Recus (>= 10)", "Ajournes (< 10)" };
    Color c_actif = { 60, 80, 160, 255 };
    if (Bouton((Rectangle){ tp.x + 254, oy, 150, 34 }, L_SEXE[filtre_sexe], filtre_sexe ? c_actif : COL_PANEL2)) {
        filtre_sexe = (filtre_sexe + 1) % 3;
        dirty = true;
        scroll = 0;
    }
    if (Bouton((Rectangle){ tp.x + 414, oy, 170, 34 }, L_STAT[filtre_statut], filtre_statut ? c_actif : COL_PANEL2)) {
        filtre_statut = (filtre_statut + 1) % 3;
        dirty = true;
        scroll = 0;
    }

    float hy = tp.y + 94, hh = 34;
    Rond((Rectangle){ tp.x + 10, hy, tp.width - 20, hh }, 8, COL_PANEL2);
    static const float F[7] = { 0.06f, 0.24f, 0.19f, 0.08f, 0.12f, 0.25f, 0.06f };
    static const char *ENTETES[7] = { "#", "Nom", "Prenom", "Age", "Sexe", "Moyenne", "" };
    float cx[8], iw2 = tp.width - 76;
    cx[0] = tp.x + 48;
    for (int i = 0; i < 7; i++) cx[i + 1] = cx[i] + F[i] * iw2;

    Rectangle cht = { tp.x + 20, hy + 8, 18, 18 };            /* tout selectionner */
    bool tout_sel = nvue > 0 && nsel >= nvue;
    Case(cht, tout_sel);
    if (survol(cht)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { if (tout_sel) sel_vider(); else sel_tout(); }
    }
    for (int i = 0; i < 6; i++) {                             /* clic sur un en-tete : tri */
        float hx = cx[i] + (i == 1 ? 36 : 0);
        bool tri_ici = topk == 0 && tri_col == i;
        DrawText(ENTETES[i], (int)hx, (int)hy + 9, 16, tri_ici ? COL_ACCENT : COL_MUTED);
        if (tri_ici) DrawText(tri_asc ? "^" : "v", (int)hx + MeasureText(ENTETES[i], 16) + 6, (int)hy + 9, 16, COL_ACCENT);
        if (i >= 1 && topk == 0) {
            Rectangle hr = { cx[i] - 4, hy, cx[i + 1] - cx[i], hh };
            if (survol(hr)) {
                SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (tri_col != i) { tri_col = i; tri_asc = true; }
                    else if (tri_asc) tri_asc = false;
                    else tri_col = 0;
                    dirty = true;
                }
            }
        }
    }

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

    /* barre de defilement : on peut cliquer sur la piste ou glisser le curseur */
    float th = bh * bh / (contenu > 0 ? contenu : 1);
    if (th < 32) th = 32;
    static bool glisse = false;
    static float decal = 0;
    Rectangle zone = { tp.x + tp.width - 26, by, 22, bh };
    if (maxs > 0) {
        Vector2 sou = GetMousePosition();
        float ty0 = by + (scroll / maxs) * (bh - th);
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && survol(zone)) {
            decal = (sou.y >= ty0 && sou.y <= ty0 + th) ? sou.y - ty0 : th / 2;
            glisse = true;
        }
        if (glisse) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) scroll = (sou.y - decal - by) / (bh - th) * maxs;
            else glisse = false;
        }
        if (glisse || survol(zone)) SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        glisse = false;
    }
    if (scroll > maxs) scroll = maxs;
    if (scroll < 0) scroll = 0;

    if (nvue == 0) {
        const char *m1 = total > 0 ? "Aucun etudiant ne correspond aux filtres" : "Aucun etudiant dans cette structure";
        const char *m2 = total > 0 ? "Modifiez la recherche ou cliquez sur \"Reinitialiser la vue\""
                                   : "Cliquez sur \"Ajouter\" ou \"Generer\" pour commencer";
        DrawText(m1, (int)(tp.x + (tp.width - MeasureText(m1, 22)) / 2), (int)(by + bh / 2 - 30), 22, COL_MUTED);
        DrawText(m2, (int)(tp.x + (tp.width - MeasureText(m2, 18)) / 2), (int)(by + bh / 2 + 4), 18, COL_FAINT);
    }

    int a_supprimer = -1;
    int ligne_sv = -1;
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

        bool coche = nsel > 0 && sel_index(e) >= 0;
        Rectangle cbr = { tp.x + 20, ry + (ROWH - 18) / 2.0f, 18, 18 };
        bool sc = dans && survol(cbr);
        if (sv) ligne_sv = i;

        if (trouve) Rond(rr, 8, Fade(COL_ORANGE, 0.20f));
        else if (coche) Rond(rr, 8, Fade(COL_ACCENT, 0.16f));
        else if (sv) { Rond(rr, 8, COL_PANEL2); SetMouseCursor(MOUSE_CURSOR_POINTING_HAND); }
        else if (i % 2) Rond(rr, 8, Fade(COL_TEXT, 0.04f));

        Case(cbr, coche);
        if (sc) {
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) sel_basculer(e);
        }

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

        /* clic sur la ligne : ouvre le detail des notes par module */
        if (sv && !sx && !sc && !glisse && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ouvrir_detail(s, e);
    }
    EndScissorMode();

    /* touche Suppr : lignes cochees, sinon la ligne sous la souris */
    if (!formulaire && !detail_ouvert && !confirm_ouvert && focus < 0 && IsKeyPressed(KEY_DELETE)) {
        if (nsel > 1) { confirm_mode = 1; confirm_ouvert = true; confirm_attente = true; }
        else if (nsel == 1) supprimer_selection(s);
        else if (ligne_sv >= 0) a_supprimer = ligne_sv;
    }

    if (maxs > 0) {
        float ty = by + (scroll / maxs) * (bh - th);
        Color cc = glisse ? COL_ACCENT : survol(zone) ? COL_MUTED : COL_FAINT;
        Rond((Rectangle){ tp.x + tp.width - 17, by, 8, bh }, 4, COL_FIELD);
        Rond((Rectangle){ tp.x + tp.width - 17, ty, 8, th }, 4, cc);
    }

    if (a_supprimer >= 0) {
        etudiant e = vue[a_supprimer];
        if (supprimer_etu(s, &e)) {
            toast(COL_VERT, "%s %s supprime", e.prenom, e.nom);
            memoriser_suppression(s, &e, 1);
        }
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

    Struc cible_s = en_modif ? modif_struc : s;
    if (!inserer(cible_s, e)) { message = "Memoire insuffisante"; return false; }
    if (en_modif) {
        supprimer_etu(cible_s, &modif_orig);
        toast(COL_VERT, "%s %s modifie (moyenne %.2f)", e.prenom, e.nom, moyenne_etudiant(&e));
        en_modif = false;
    } else {
        toast(COL_VERT, "%s %s ajoute (moyenne %.2f)", e.prenom, e.nom, moyenne_etudiant(&e));
    }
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
    DrawText(en_modif ? "Modifier l'etudiant" : "Nouvel etudiant", (int)px + 28, (int)py + 22, 26, COL_TEXT);
    DrawText(NOMS_STRUC[en_modif ? modif_struc : s], (int)px + 28, (int)py + 54, 16, COL_MUTED);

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
        en_modif = false;
    }
}

/* ------------------------------------------------------------------ */
/*  Detail des notes d'un etudiant (fenetre modale)                    */
/* ------------------------------------------------------------------ */
static void modal_detail(void)
{
    int W = GetScreenWidth(), H = GetScreenHeight();
    DrawRectangle(0, 0, W, H, Fade(BLACK, 0.65f));

    float pw = 540, ph = 540;
    float px = (W - pw) / 2, py = (H - ph) / 2;
    Cadre((Rectangle){ px, py, pw, ph }, 18, COL_PANEL, COL_LINE);

    DrawText(TextFormat("%s %s", detail_e.prenom, detail_e.nom), (int)px + 28, (int)py + 22, 26, COL_TEXT);
    DrawText(TextFormat("%d ans  -  %s", detail_e.age, detail_e.sexe == M ? "Homme" : "Femme"),
             (int)px + 28, (int)py + 54, 16, COL_MUTED);

    float x = px + 28, w = pw - 56;
    for (int i = 0; i < 5; i++) {
        float y = py + 96 + i * 56;
        float n = detail_e.notes[i];
        DrawText(MODULES[i], (int)x, (int)y, 18, COL_TEXT);
        const char *t = TextFormat("%.2f / 20", n);
        int tw = MeasureText(t, 18);
        DrawText(t, (int)(x + w - tw), (int)y, 18, couleur_moy(n));
        const char *p = TextFormat("promo %.2f", detail_moy_promo[i]);
        DrawText(p, (int)(x + w - tw - 16 - MeasureText(p, 14)), (int)y + 3, 14, COL_FAINT);

        Rond((Rectangle){ x, y + 28, w, 8 }, 4, COL_FIELD);
        if (n > 0) Rond((Rectangle){ x, y + 28, w * (n / 20.0f) < 8 ? 8 : w * (n / 20.0f), 8 }, 4, couleur_moy(n));
        DrawRectangle((int)(x + w * (detail_moy_promo[i] / 20.0f)) - 1, (int)y + 24, 3, 16, COL_TEXT);
    }

    float m = moyenne_etudiant(&detail_e);
    DrawLine((int)x, (int)(py + 376), (int)(x + w), (int)(py + 376), COL_LINE);
    DrawText("Moyenne", (int)x, (int)py + 390, 20, COL_MUTED);
    const char *tm = TextFormat("%.2f / 20", m);
    DrawText(tm, (int)(x + w - MeasureText(tm, 22)), (int)py + 388, 22, couleur_moy(m));
    if (detail_nb > 0)
        DrawText(TextFormat("Classement : %d sur %d", detail_rang, detail_nb), (int)x, (int)py + 424, 16, COL_MUTED);
    DrawText("Le trait sur chaque barre marque la moyenne de la structure", (int)x, (int)py + 448, 14, COL_FAINT);

    float bw2 = (w - 16) / 2, yb = py + ph - 28 - 40;
    bool modifier = Bouton((Rectangle){ x, yb, bw2, 40 }, "Modifier", COL_PANEL2);
    bool fermer = Bouton((Rectangle){ x + bw2 + 16, yb, bw2, 40 }, "Fermer", COL_ACCENT);
    if (detail_attente) {              /* le clic d'ouverture n'a pas fini : on ignore son relachement */
        modifier = fermer = false;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) detail_attente = false;
    }
    if (modifier) {
        detail_ouvert = false;
        ouvrir_modification(&detail_e);
    } else if (fermer || IsKeyPressed(KEY_ESCAPE)) {
        detail_ouvert = false;
    }
}

/* ------------------------------------------------------------------ */
/*  Confirmation : tout supprimer (fenetre modale)                     */
/* ------------------------------------------------------------------ */
static void modal_confirmation(Struc s)
{
    int W = GetScreenWidth(), H = GetScreenHeight();
    DrawRectangle(0, 0, W, H, Fade(BLACK, 0.65f));

    float pw = 480, ph = 250;
    float px = (W - pw) / 2, py = (H - ph) / 2;
    Cadre((Rectangle){ px, py, pw, ph }, 18, COL_PANEL, COL_ROUGE);

    if (confirm_mode == 0) {
        DrawText("Tout supprimer ?", (int)px + 28, (int)py + 24, 26, COL_TEXT);
        DrawText(TextFormat("%d etudiant(s) seront supprimes de", total), (int)px + 28, (int)py + 70, 18, COL_MUTED);
        DrawText(TextFormat("la structure : %s.", NOMS_STRUC[s]), (int)px + 28, (int)py + 94, 18, COL_MUTED);
    } else {
        DrawText("Supprimer la selection ?", (int)px + 28, (int)py + 24, 26, COL_TEXT);
        DrawText(TextFormat("%d etudiant(s) selectionne(s)", nsel), (int)px + 28, (int)py + 70, 18, COL_MUTED);
        DrawText("seront supprimes de la structure.", (int)px + 28, (int)py + 94, 18, COL_MUTED);
    }
    DrawText("Annulable ensuite avec Ctrl+Z.", (int)px + 28, (int)py + 128, 18, COL_ORANGE);

    float ecart = 16, w = (pw - 56 - ecart) / 2, h = 46, y = py + ph - 24 - h;
    bool annuler = Bouton((Rectangle){ px + 28, y, w, h }, "Annuler", COL_PANEL2);
    bool oui = Bouton((Rectangle){ px + 28 + w + ecart, y, w, h }, confirm_mode == 0 ? "Oui, tout supprimer" : "Oui, supprimer", COL_ROUGE);
    if (confirm_attente) {             /* le clic d'ouverture n'a pas fini : on ignore son relachement */
        annuler = oui = false;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) confirm_attente = false;
    }

    if (oui) {
        if (confirm_mode == 0) {
            int n = 0;
            etudiant *t = copie_plate(s, &n);
            tout_supprimer(s);
            toast(COL_VERT, "%d etudiant(s) supprime(s)", n);
            if (t != NULL) { memoriser_suppression(s, t, n); free(t); }
        } else {
            supprimer_selection(s);
        }
        confirm_ouvert = false;
    } else if (annuler || IsKeyPressed(KEY_ESCAPE)) {
        confirm_ouvert = false;
    }
}

/* ------------------------------------------------------------------ */
int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1180, 720, "Annuaire Etudiant");
    SetWindowMinSize(980, 700);

    /* logo : icone de la fenetre + image de l'en-tete, charge depuis le tableau integre */
    Image logo = LoadImageFromMemory(".png", LOGO_PNG, (int)sizeof LOGO_PNG);
    SetWindowIcon(logo);
    logo_tex = LoadTextureFromImage(logo);
    GenTextureMipmaps(&logo_tex);
    SetTextureFilter(logo_tex, TEXTURE_FILTER_TRILINEAR);
    UnloadImage(logo);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    srand((unsigned)time(NULL));
    InitTab(&tab, 16);

    charger_noms(&L_NOM, "nom.txt");
    charger_noms(&L_PH, "prenomhomme.txt");
    charger_noms(&L_PF, "prenomfemme.txt");
    if (L_NOM.n == 0 || L_PH.n == 0 || L_PF.n == 0)
        toast(COL_ORANGE, "Fichiers .txt introuvables : noms integres utilises");

    Struc s = S_LISTE;
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
        modal_ouvert = formulaire || detail_ouvert || confirm_ouvert;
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
        if (detail_ouvert) {
            dans_modal = true;
            modal_detail();
            dans_modal = false;
        }
        if (confirm_ouvert) {
            dans_modal = true;
            modal_confirmation(s);
            dans_modal = false;
        }
        dessiner_toast(dt);
        EndDrawing();

        if (bench_actif) {                 /* une taille mesuree par image */
            bench_pas();
            if (++npts_fait >= npts) bench_actif = false;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !clic_champ) focus = -1;
    }

    detruire_liste(&lst);
    LibTab(&tab);
    detruit_arbre(abr);
    free(sel);
    free(undo_buf);
    free(vue);
    free(L_NOM.v);
    free(L_PH.v);
    free(L_PF.v);
    UnloadTexture(logo_tex);
    CloseWindow();
    return 0;
}