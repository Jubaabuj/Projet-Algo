#ifndef THEMES_H
#define THEMES_H

#include "ui.h"

/* Un theme = une palette semantique. Les couleurs valent 0xRRGGBB,
 * ou -1 (UI_COULEUR_DEFAUT) pour garder le fond du terminal. */
typedef struct {
    const char *nom;            /* nom affiche dans le selecteur */
    const char *identifiant;    /* cle stockee dans le fichier de config */
    const char *description;
    int fond;
    int texte;
    int dim;
    int accent;
    int selection_fond;
    int selection_texte;
    int erreur;
    int ok;
    int jaune;
} Theme;

int themes_nombre(void);
const Theme *themes_lire(int index);
const Theme *theme_courant(void);
int theme_courant_index(void);
void theme_appliquer(int index);
int theme_index_par_id(const char *identifiant);

/* Charge le choix sauvegarde (~/.config/projet-algo/theme), sinon le defaut.
 * La variable d'environnement PROJET_ALGO_THEME a priorite. */
void theme_charger_config(void);
/* Sauvegarde le theme courant dans le fichier de config. */
bool theme_sauver_config(void);

/* Attributs semantiques derives du theme courant. */
UiAttr at_bord(void);
UiAttr at_titre(void);
UiAttr at_texte(void);
UiAttr at_dim(void);
UiAttr at_selection(void);
UiAttr at_ok(void);
UiAttr at_erreur(void);
UiAttr at_jaune(void);
UiAttr at_bande_ok(void);
UiAttr at_bande_erreur(void);
UiAttr at_champ_actif(void);
UiAttr at_champ_inactif(void);
UiAttr at_champ_curseur(void);

#endif
