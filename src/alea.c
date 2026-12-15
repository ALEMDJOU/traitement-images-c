/**
 * @file alea.c
 * @brief Generateur pseudo-aleatoire reproductible (LCG + Box-Muller).
 */
#include "alea.h"

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void alea_init(Alea *g, unsigned int graine)
{
    g->etat = graine;
}

double alea_uniforme(Alea *g)
{
    /* LCG : etat <- a * etat + c (mod 2^32) ; on garde 24 bits de poids fort,
     * les bits de poids faible d'un LCG etant peu aleatoires. */
    g->etat = g->etat * 1103515245u + 12345u;
    return ((g->etat >> 8) & 0xFFFFFFu) / (double)0x1000000;
}

double alea_gauss(Alea *g)
{
    /* Box-Muller : deux uniformes independantes -> une gaussienne N(0,1).
     * On ajoute un epsilon a u1 pour eviter log(0). */
    double u1 = alea_uniforme(g) + 1e-12;
    double u2 = alea_uniforme(g);
    return sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2);
}
