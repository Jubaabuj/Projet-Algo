/*
 * main.c — Application entry point.
 *
 * The whole application is a classic console menu (menu.c). The user picks a
 * data structure (linked list, sorted array, or BST) and performs operations
 * on it, or runs the performance comparison implemented in graph.c.
 */

#include "menu.h"

/*
 * main — program entry point.
 *
 * No arguments are required. Any extra arguments (e.g. "--classic") are
 * accepted and ignored, so old invocation styles still work.
 *
 * Returns 0 when the user exits the menu.
 */
int main(void) {
    lancer_menu();   /* Runs the interactive console menu until the user quits. */
    return 0;
}
