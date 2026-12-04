#ifndef MENU_H
#define MENU_H

/* Efface l'ecran du terminal et replace le curseur en haut a gauche. */
void clear_screen(void);

/* Affiche le menu principal (5 options) et renvoie le choix saisi. */
int menu(void);

/* Lance la boucle du menu principal jusqu'a ce que l'utilisateur quitte. */
void lancer_menu(void);

#endif
