/**
 * @file contours.h
 * @brief Chapitre 5 - Detection de contours.
 *
 * Un contour est une variation brusque d'intensite. On le detecte :
 *  - aux MAXIMA de la derivee premiere (gradient : Roberts, Prewitt, Sobel)
 *  - aux PASSAGES PAR ZERO de la derivee seconde (Laplacien)
 * Approche globale : transformee de Hough (detection de droites).
 */
#ifndef CONTOURS_H
#define CONTOURS_H

#include "image.h"

/** Operateurs de gradient disponibles. */
typedef enum { GRAD_DIFF_SIMPLE, GRAD_ROBERTS, GRAD_PREWITT, GRAD_SOBEL, GRAD_ISOTROPIQUE } TypeGradient;

/** Resultat d'un calcul de gradient. */
typedef struct {
    ImageReelle *gx;         /**< derivee selon x (contours verticaux)   */
    ImageReelle *gy;         /**< derivee selon y (contours horizontaux) */
    ImageReelle *norme;      /**< |G| = sqrt(gx^2 + gy^2)                */
    ImageReelle *direction;  /**< theta = atan2(gy, gx) en radians       */
} Gradient;

/** Calcule gx, gy, la norme et la direction du gradient. */
Gradient gradient(const ImageGris *img, TypeGradient type);
void     gradient_liberer(Gradient *g);
/** Approximation rapide de la norme : |gx| + |gy|. */
ImageReelle *norme_gradient_l1(const Gradient *g);

/** Norme du gradient seuillee : 255 si |G| > seuil, 0 sinon. */
ImageGris *seuillage_gradient(const ImageReelle *norme, double seuil);

/**
 * Suppression des non-maxima : on ne garde un pixel que s'il est maximum
 * local dans la direction du gradient (contours d'epaisseur 1 pixel).
 */
ImageReelle *suppression_non_maxima(const Gradient *g);

/** Laplacien (masque 4-voisins [0 1 0;1 -4 1;0 1 0] ou 8-voisins [1 1 1;1 -8 1;1 1 1]). */
ImageReelle *laplacien(const ImageGris *img, int huit_voisins);
/** Laplacien de gaussienne (LoG) : lissage gaussien puis Laplacien. */
ImageReelle *laplacien_de_gaussienne(const ImageGris *img, double sigma);
/**
 * Passages par zero : un pixel est contour si le Laplacien change de signe
 * avec un voisin ET que la difference depasse `seuil`.
 */
ImageGris *passages_par_zero(const ImageReelle *lap, double seuil);

/** Detecteur de Canny simplifie : gauss + Sobel + non-maxima + hysteresis. */
ImageGris *canny(const ImageGris *img, double sigma, double seuil_bas, double seuil_haut);

/* ------------------------- Transformee de Hough ------------------- */

/** Accumulateur de Hough dans l'espace (rho, theta). */
typedef struct {
    int n_theta;      /**< nombre de valeurs d'angle (theta dans [-90, 90[ degres) */
    int n_rho;        /**< nombre de valeurs de rho (de -rho_max a +rho_max)       */
    double rho_max;
    int *votes;       /**< votes[r * n_theta + t]                                  */
} Hough;

/** Droite detectee : rho = x cos(theta) + y sin(theta). */
typedef struct { double rho, theta; int votes; } Droite;

/** Construit l'accumulateur a partir d'une image binaire de contours (pixels != 0). */
Hough *hough_droites(const ImageGris *contours, int n_theta);
void   hough_liberer(Hough *h);
/** Accumulateur en image (pour visualiser les sinusoides). */
ImageGris *hough_en_image(const Hough *h);
/** Extrait les `max` droites les plus votees (avec suppression des voisins). Retourne le nombre trouve. */
int hough_meilleures_droites(const Hough *h, Droite *droites, int max, int votes_min);
/** Dessine une droite (rho,theta) dans une image (valeur `couleur`). */
void dessiner_droite(ImageGris *img, Droite d, unsigned char couleur);

/** Variante historique du cours (espace (a,b), y = a x + b) pour illustrer le principe. */
int hough_ab(const int *xs, const int *ys, int n, double amin, double amax, int na,
             double bmin, double bmax, int nb, double *a_trouve, double *b_trouve);

#endif
