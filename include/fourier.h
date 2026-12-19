/**
 * @file fourier.h
 * @brief Chapitre 4 - Transformee de Fourier et filtrage dans le domaine frequentiel.
 *
 *   F(u,v) = somme_x somme_y f(x,y) . exp(-2 i pi (u x / N + v y / M))
 *
 * - basses frequences : proches du centre du spectre (apres recentrage)
 * - hautes frequences : loin du centre (contours, details, bruit)
 * - F(0,0) (composante continue) = somme des pixels = N.M x moyenne
 *
 * La FFT (Fast Fourier Transform, Cooley-Tukey radix 2) exige des tailles
 * puissances de 2 : on complete l'image avec des zeros (zero-padding).
 */
#ifndef FOURIER_H
#define FOURIER_H

#include "image.h"

/** Nombre complexe simple (on evite <complex.h> pour la lisibilite). */
typedef struct { double re, im; } Complexe;

/** Image de nombres complexes (resultat de la TF). */
typedef struct {
    int largeur, hauteur;   /**< puissances de 2 */
    Complexe *pixels;
} ImageComplexe;

ImageComplexe *image_complexe_creer(int largeur, int hauteur);
void           image_complexe_liberer(ImageComplexe *img);

/** Plus petite puissance de 2 >= n. */
int puissance2_superieure(int n);

/** FFT 1D en place (n puissance de 2). sens = -1 : directe ; +1 : inverse (non normalisee). */
void fft_1d(Complexe *x, int n, int sens);
/** TF discrete 1D "naive" en O(n^2) (pour comparaison / verification). */
void dft_1d(const Complexe *x, Complexe *X, int n, int sens);

/** FFT 2D d'une image (zero-padding automatique jusqu'aux puissances de 2). */
ImageComplexe *fft_2d(const ImageGris *img);
/** FFT 2D inverse ; renvoie une image reelle de taille (largeur,hauteur) d'origine. */
ImageReelle   *fft_2d_inverse(const ImageComplexe *F, int largeur, int hauteur);

/** Echange des quadrants (1<->3, 2<->4) pour placer la frequence nulle au centre. */
void fft_recentrer(ImageComplexe *F);

/** Spectre d'amplitude |F| = sqrt(Re^2 + Im^2). */
ImageReelle *fft_module(const ImageComplexe *F);
/** Phase arg(F) = atan2(Im, Re). */
ImageReelle *fft_phase(const ImageComplexe *F);
/** Spectre rehausse log(1 + |F|) converti en image 8 bits (recentre) pour affichage. */
ImageGris   *fft_spectre_affichable(const ImageComplexe *F);

/* ---------------------- Filtrage frequentiel ---------------------- */
/* Les filtres suivants s'appliquent a un spectre RECENTRE (frequence 0 au centre). */

/** Passe-bas ideal : on met a zero les frequences a distance > rayon du centre. */
void filtre_passe_bas_ideal(ImageComplexe *F, double rayon);
/** Passe-haut ideal : on met a zero les frequences a distance < rayon (garde_continu: garde F(0,0)). */
void filtre_passe_haut_ideal(ImageComplexe *F, double rayon, int garde_continu);
/** Passe-bas gaussien H(D) = exp(-D^2 / (2 D0^2)) (pas d'effet d'anneaux / "ringing"). */
void filtre_passe_bas_gaussien(ImageComplexe *F, double d0);
/** Passe-haut gaussien H = 1 - exp(-D^2 / (2 D0^2)). */
void filtre_passe_haut_gaussien(ImageComplexe *F, double d0);
/** Passe-bas de Butterworth d'ordre n : H = 1 / (1 + (D/D0)^(2n)). */
void filtre_butterworth(ImageComplexe *F, double d0, int ordre, int passe_haut);
/** Filtre "notch" (coupe-bande ponctuel) : annule un disque de rayon r autour de (u,v) et de son symetrique. */
void filtre_notch(ImageComplexe *F, int u, int v, double r);

/** Pourcentage d'energie contenu dans le disque de rayon r (spectre recentre). */
double energie_dans_rayon(const ImageComplexe *F, double r);

/**
 * Chaine complete : FFT -> recentrage -> filtre -> recentrage -> FFT inverse.
 * type : 0 passe-bas ideal, 1 passe-haut ideal, 2 passe-bas gaussien, 3 passe-haut gaussien.
 */
ImageGris *filtrage_frequentiel(const ImageGris *img, int type, double parametre);

/** Rehaussement de contraste : image + k * (image filtree passe-haut). */
ImageGris *rehaussement_frequentiel(const ImageGris *img, double rayon, double k);

#endif
