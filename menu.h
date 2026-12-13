/* menu.h — console menu API. */

#ifndef MENU_H
#define MENU_H

void clear_screen(void);   /* clear the terminal */
int menu(void);            /* print the main menu, return the choice */
void lancer_menu(void);    /* main loop until quit */

#endif
