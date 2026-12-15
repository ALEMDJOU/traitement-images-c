/**
 * @file alea.h
 * @brief Petit generateur pseudo-aleatoire portable et reproductible.
 *
 * rand() n'a pas la meme sequence sur toutes les plateformes : pour que les
 * images de bruit (et donc les tests) soient identiques partout, on utilise
 * notre propre generateur congruentiel lineaire (LCG), initialise par une graine.
 */
#ifndef ALEA_H
#define ALEA_H

/** Etat du generateur (une variable par flux de nombres). */
typedef struct { unsigned int etat; } Alea;

/** Initialise le generateur avec une graine. */
void   alea_init(Alea *g, unsigned int graine);
/** Nombre uniforme dans [0, 1[. */
double alea_uniforme(Alea *g);
/** Nombre suivant une loi normale N(0, 1) (methode de Box-Muller). */
double alea_gauss(Alea *g);

#endif /* ALEA_H */
