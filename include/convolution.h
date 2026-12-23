/**
 * @file convolution.h
 * @brief Chapitre 3 - Convolution numerique et filtrage spatial.
 *
 *   I'(i,j) = (I * K)(i,j) = somme_u somme_v  I(i-u, j-v) . K(u,v)
 *
 * Le noyau (masque, filtre, kernel) K est une petite matrice, en general de
 * taille impaire (3x3, 5x5, ...). Le centre du noyau est en (taille/2, taille/2).
 */
#ifndef CONVOLUTION_H
#define CONVOLUTION_H

#include "image.h"

/** Strategies de gestion des bords (cf. cours : "pas de solution miracle"). */
typedef enum {
    BORD_ZERO,      /**< les pixels hors image valent 0                       */
    BORD_REPLIQUE,  /**< on recopie le pixel du bord le plus proche            */
    BORD_MIROIR,    /**< symetrie miroir : f(-x,y) = f(x,y)                    */
    BORD_PARTIEL    /**< convolution partielle : seule la partie du noyau dans l'image, renormalisee */
} ModeBord;

/** Noyau de convolution (coefficients reels). */
typedef struct {
    int largeur, hauteur;   /**< dimensions (impaires de preference) */
    double *coef;           /**< coef[v*largeur + u] */
} Noyau;

Noyau *noyau_creer(int largeur, int hauteur);
void   noyau_liberer(Noyau *k);
/** Cree un noyau a partir d'un tableau de coefficients (copie). */
Noyau *noyau_depuis_tableau(int largeur, int hauteur, const double *coef);
/** Divise les coefficients par leur somme (luminance conservee si somme != 0). */
void   noyau_normaliser(Noyau *k);

/** Noyau moyenneur taille x taille : tous les coefficients valent 1/(taille^2). */
Noyau *noyau_moyenneur(int taille);
/** Noyau gaussien taille x taille d'ecart-type sigma (normalise). */
Noyau *noyau_gaussien(int taille, double sigma);
/** Noyau gaussien 5x5 entier du cours : (1/98) [1 2 3 2 1; 2 6 8 6 2; 3 8 10 8 3; ...]. */
Noyau *noyau_gaussien_cours_5x5(void);

/**
 * Convolution generale d'une image reelle par un noyau (vraie convolution :
 * le noyau est retourne). Resultat reel (peut etre negatif).
 */
ImageReelle *convolution_reelle(const ImageReelle *img, const Noyau *k, ModeBord bord);
/** Convolution d'une image 8 bits avec saturation du resultat dans [0,255]. */
ImageGris   *convolution(const ImageGris *img, const Noyau *k, ModeBord bord);
/**
 * Convolution separable : un filtre 2D K = kx (ligne) * ky (colonne) s'applique
 * en deux passes 1D -> cout O(n) au lieu de O(n^2) par pixel.
 */
ImageReelle *convolution_separable(const ImageReelle *img, const double *kx, int nx,
                                   const double *ky, int ny, ModeBord bord);

/* -------------------------- Filtres lineaires --------------------- */
ImageGris *filtre_moyenneur(const ImageGris *img, int taille);
ImageGris *filtre_gaussien(const ImageGris *img, int taille, double sigma);
/** Rehaussement (accentuation) : I + alpha * (I - lissage(I))  ("unsharp masking"). */
ImageGris *filtre_rehaussement(const ImageGris *img, double alpha);

/* ------------------------ Filtres non lineaires ------------------- */
/** Filtre median : remplace le pixel par la mediane de son voisinage taille x taille. */
ImageGris *filtre_median(const ImageGris *img, int taille);
/** Filtre minimum (le plus petit voisin). */
ImageGris *filtre_min(const ImageGris *img, int taille);
/** Filtre maximum (le plus grand voisin). */
ImageGris *filtre_max(const ImageGris *img, int taille);

/* ------------------------------- Bruit ---------------------------- */
/** Ajoute un bruit "poivre et sel" : une proportion p des pixels devient 0 ou 255. */
ImageGris *bruit_poivre_sel(const ImageGris *img, double p, unsigned graine);
/** Ajoute un bruit gaussien d'ecart-type sigma. */
ImageGris *bruit_gaussien(const ImageGris *img, double sigma, unsigned graine);

#endif
