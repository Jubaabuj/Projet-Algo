#ifndef GRAPH_H
#define GRAPH_H

/* Taille maximale acceptee pour le jeu de donnees des graphes. */
#define MAX_ETUDIANTS 1000000

/*
 * Mesure les operations (insertion, recherche, suppression) des trois
 * structures sur des tailles echantillonnees de 0 a n, puis :
 *   - affiche un resume comparatif dans le terminal ;
 *   - ecrit mesures.dat et mesures.gp dans le dossier courant.
 * Le script gnuplot trace des courbes (temps par operation en fonction de n).
 * L'utilisateur lance ensuite gnuplot mesures.gp pour produire l'image.
 */
void afficher_graphes(int n);

#endif
