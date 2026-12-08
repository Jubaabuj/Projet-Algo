#include <string.h>

#include "menu.h"
#include "tui.h"

int main(int argc, char **argv) {
    int i;

    /* Le menu console historique reste disponible pour les tests / scripts. */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--classic") == 0 || strcmp(argv[i], "-c") == 0) {
            lancer_menu();
            return 0;
        }
    }

    lancer_tui();
    return 0;
}
