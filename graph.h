/*
 * graph.h — Public entry point for the performance benchmark.
 */

#ifndef GRAPH_H
#define GRAPH_H

/* Largest dataset size accepted for a benchmark run. */
#define MAX_ETUDIANTS 1000000

/*
 * afficher_graphes — measure and export the three structures' performance.
 *
 * Measures 100 insertions, 100 searches, and 100 deletions for five evenly
 * spaced sizes up to n, then writes two files in the current directory:
 *   - mesures.dat : one row per size (n, 9 timings in ms/op, 3 memory
 *     estimates in KiB), whitespace-separated.
 *   - mesures.gp  : a gnuplot script; run `gnuplot mesures.gp` to produce
 *     comparaison.png (four panels: insertion, search, deletion, memory).
 *
 * Prints nothing on stdout; the console menu reports the file names itself.
 */
void afficher_graphes(int n);

#endif
