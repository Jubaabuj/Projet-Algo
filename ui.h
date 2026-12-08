#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include <stdint.h>

/* Attributs de cellule : couleurs vraies (24 bits) + drapeaux.
 * fg/bg valent 0xRRGGBB, ou -1 pour la couleur par defaut du terminal.
 * L'encodage sur 64 bits permet la comparaison directe des attributs. */
typedef uint64_t UiAttr;

#define UI_GRAS      0x01ull
#define UI_FAIBLE    0x02ull
#define UI_SOULIGNE  0x04ull
#define UI_INVERSE   0x08ull

#define UI_COULEUR_DEFAUT (-1)
#define UI_RGB(r, g, b) \
    (((unsigned)(r) << 16) | ((unsigned)(g) << 8) | (unsigned)(b))

UiAttr ui_attr(int fg, int bg, unsigned drapeaux);
#define UI_ATTR(fg, bg, flags) ui_attr((fg), (bg), (flags))
#define UI_VIDE UI_ATTR(UI_COULEUR_DEFAUT, UI_COULEUR_DEFAUT, 0)

/* Touches renvoyees par ui_key(). */
typedef enum {
    TOUCHE_AUCUNE = 0,
    TOUCHE_HAUT,
    TOUCHE_BAS,
    TOUCHE_GAUCHE,
    TOUCHE_DROITE,
    TOUCHE_ENTREE,
    TOUCHE_ECHAP,
    TOUCHE_TAB,
    TOUCHE_RETOUR,
    TOUCHE_SUPPR,
    TOUCHE_DEBUT,
    TOUCHE_FIN,
    TOUCHE_PAGE_HAUT,
    TOUCHE_PAGE_BAS,
    TOUCHE_CARACTERE
} TypeTouche;

typedef struct {
    TypeTouche type;
    int code;               /* code Unicode pour TOUCHE_CARACTERE */
} Touche;

/* Cycle de vie de l'ecran. */
void ui_init(void);
void ui_close(void);
void ui_begin(void);        /* efface le canevas logique */
void ui_end(void);          /* affiche le canevas en une seule ecriture */

/* Dimension du terminal (colonnes, lignes). */
int ui_largeur(void);
int ui_hauteur(void);

/* Style des cellules vides (fond d'ecran) et des titres de fenetres.
 * Principale API des themes : appeles par themes.c a chaque changement. */
void ui_attribut_defaut(UiAttr a);
void ui_attribut_titre(UiAttr a);

/* Primitives de dessin dans le canevas. */
void ui_box(int x, int y, int w, int h, UiAttr attr, const char *titre);
void ui_text(int x, int y, UiAttr attr, const char *s);
void ui_textn(int x, int y, int w, UiAttr attr, const char *s); /* borne la largeur, arrete au '\n' */
void ui_textf(int x, int y, UiAttr attr, const char *fmt, ...);
void ui_fill(int x, int y, int w, int h, UiAttr attr, unsigned cp);

/* Lecture clavier (mode brut, fleches et Unicode pris en charge). */
Touche ui_key(void);

/* Champ de saisie texte. */
typedef struct {
    char buf[80];
    int len;
    int pos;
    int max;
    bool numerique;
} Champ;

void champ_init(Champ *c, const char *valeur, int max, bool numerique);
bool champ_key(Champ *c, Touche t);     /* true si Entree */
/* inactif : champ non focus ; actif : champ focus ; curseur : case du curseur. */
void champ_draw(int x, int y, int w, UiAttr inactif, UiAttr actif,
                UiAttr curseur, const Champ *c, bool focus);
bool champ_entier(const Champ *c, int min, int max, int *out);
bool champ_reel(const Champ *c, double min, double max, double *out);

#endif
