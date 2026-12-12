/*
 * menu.h — Classic console menu API.
 *
 * This is the application's only user interface: a numbered, stdin/stdout
 * menu that lets the user pick a data structure and run operations on it,
 * or launch the performance comparison.
 */

#ifndef MENU_H
#define MENU_H

/* Clear the terminal and move the cursor to the top-left corner. */
void clear_screen(void);

/* Print the main menu (5 options) and return the number entered. */
int menu(void);

/* Run the main menu loop until the user chooses to quit.
 * Seeds the random generator and frees all student data on exit. */
void lancer_menu(void);

#endif
