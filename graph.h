#ifndef GRAPH_H
#define GRAPH_H

/* Taille maximale acceptee pour le jeu de donnees des graphes. */
#define MAX_ETUDIANTS 1000000

/*
 * Mesure 100 insertions, 100 recherches et 100 suppressions pour cinq
 * tailles reparties jusqu'a n, puis ecrit mesures.dat et mesures.gp dans
 * le dossier courant. L'utilisateur lance ensuite gnuplot mesures.gp.
 */
void afficher_graphes(int n);

#endif
