/**
 * @file traitement_base.h
 * @brief Chapitre 2 - Traitements de base (transformations PONCTUELLES) :
 *   histogramme, luminance, contraste, etirement lineaire (avec/sans saturation,
 *   par morceaux), correction gamma, LUT, egalisation globale/locale,
 *   operations logiques et arithmetiques, interpolation (changement d'echelle).
 */
#ifndef TRAITEMENT_BASE_H
#define TRAITEMENT_BASE_H

#include "image.h"

/* ---------------------------- Histogramme ------------------------- */

/** H(k) = nombre de pixels ayant la valeur k, k = 0..255. */
void histogramme(const ImageGris *img, long H[256]);
/** Histogramme normalise : Hn(k) = H(k) / (nombre de pixels)  (une probabilite). */
void histogramme_normalise(const ImageGris *img, double Hn[256]);
/** Histogramme cumule normalise C(k) = somme_{j<=k} Hn(j). */
void histogramme_cumule(const ImageGris *img, double C[256]);
/** Dynamique de l'image : [valeur_min, valeur_max]. */
void dynamique(const ImageGris *img, int *vmin, int *vmax);
/** Dessine l'histogramme dans une image (largeur 256, hauteur donnee). */
ImageGris *histogramme_en_image(const ImageGris *img, int hauteur);

/* ---------------------- Luminance et contraste -------------------- */

/** Luminance (brillance) = moyenne de tous les pixels. */
double luminance(const ImageGris *img);
/** Contraste defini comme l'ecart-type des niveaux de gris. */
double contraste_ecart_type(const ImageGris *img);
/** Contraste defini par (max - min) / (max + min) (contraste de Michelson). */
double contraste_min_max(const ImageGris *img);

/* ------------------------------ LUT ------------------------------- */

/** Applique une table de correspondance (Look Up Table) : I'(x,y) = LUT[I(x,y)]. */
ImageGris *appliquer_lut(const ImageGris *img, const unsigned char lut[256]);

/* -------------------- Amelioration du contraste ------------------- */

/** Etirement lineaire : I' = 255 * (I - min) / (max - min)  (implementation par LUT). */
ImageGris *etirement_lineaire(const ImageGris *img);
/** Etirement lineaire avec saturation entre Smin et Smax. */
ImageGris *etirement_sature(const ImageGris *img, int smin, int smax);
/**
 * Etirement lineaire par morceaux : la courbe passe par (0,0), (x1,y1), (x2,y2), (255,255).
 */
ImageGris *etirement_par_morceaux(const ImageGris *img, int x1, int y1, int x2, int y2);
/** Correction gamma : I' = 255 * (I/255)^(1/gamma). */
ImageGris *correction_gamma(const ImageGris *img, double gamma);
/** Negatif : I' = 255 - I. */
ImageGris *negatif(const ImageGris *img);
/** Transformation logarithmique : I' = c * log(1 + I) normalisee. */
ImageGris *transformation_log(const ImageGris *img);
/** Egalisation de l'histogramme (globale) : I' = C(I) * 255. */
ImageGris *egalisation_histogramme(const ImageGris *img);
/** Egalisation locale : egalisation calculee dans une fenetre taille x taille autour de chaque pixel. */
ImageGris *egalisation_locale(const ImageGris *img, int taille);

/* ---------------------- Operations entre images ------------------- */

ImageGris *image_et(const ImageGris *f, const ImageGris *g);   /**< ET logique bit a bit */
ImageGris *image_ou(const ImageGris *f, const ImageGris *g);   /**< OU logique bit a bit */
ImageGris *image_xor(const ImageGris *f, const ImageGris *g);  /**< OU exclusif */
ImageGris *image_non(const ImageGris *f);                      /**< NON logique (=negatif) */
/** R = min(f + g, 255) */
ImageGris *image_addition(const ImageGris *f, const ImageGris *g);
/** S = max(f - g, 0) */
ImageGris *image_soustraction(const ImageGris *f, const ImageGris *g);
/** |f - g| : difference absolue (detection de mouvement / de defauts) */
ImageGris *image_difference_absolue(const ImageGris *f, const ImageGris *g);
/** S = min(f * ratio, 255) */
ImageGris *image_multiplication(const ImageGris *f, double ratio);
/** Melange : a*f + (1-a)*g */
ImageGris *image_melange(const ImageGris *f, const ImageGris *g, double a);
/** Moyenne de n images (reduction du bruit sur une serie d'images). */
ImageGris *image_moyenne_serie(ImageGris *const *serie, int n);

/* ------------------- Interpolation / changement d'echelle --------- */

/** Zoom par le plus proche voisin (facteur reel quelconque). */
ImageGris *zoom_plus_proche_voisin(const ImageGris *img, double facteur);
/** Zoom bilineaire (4 voisins). */
ImageGris *zoom_bilineaire(const ImageGris *img, double facteur);
/** Zoom bicubique (16 voisins, noyau cubique de Keys a = -0.5). */
ImageGris *zoom_bicubique(const ImageGris *img, double facteur);
/**
 * Interpolation 1D "a la main" du cours (zoom x2) :
 *  lineaire  : y(i+1/2) = (x(i) + x(i+1)) / 2
 *  cubique   : y(i+1/2) = (-x(i-1) + 9x(i) + 9x(i+1) - x(i+2)) / 16
 * `sortie` doit avoir 2*n cases, n >= 3. methode = 0 (lineaire) ou 1 (cubique).
 */
void interpolation_1d_x2(const double *x, int n, double *sortie, int methode);

#endif
