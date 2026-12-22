/**
 * @file couleur.h
 * @brief Chapitre 7 - Couleur : decomposition RVB, conversion en niveaux de
 *        gris, CMJ (soustractif), TSV/HSV, CIE XYZ et L*a*b*, histogramme 3D,
 *        segmentation par intervalle de teinte, modification de la saturation.
 */
#ifndef COULEUR_H
#define COULEUR_H

#include "image.h"

/** Extrait un plan couleur (0 = Rouge, 1 = Vert, 2 = Bleu) en image de gris. */
ImageGris *extraire_plan(const ImageRVB *img, int plan);
/** Recompose une image RVB a partir de 3 plans. */
ImageRVB  *composer_rvb(const ImageGris *r, const ImageGris *v, const ImageGris *b);

/** Gris = (R + V + B) / 3 (moyenne simple). */
ImageGris *rvb_vers_gris_moyenne(const ImageRVB *img);
/** Gris = 0.299 R + 0.587 V + 0.114 B (luminance perceptuelle, norme ITU-R BT.601). */
ImageGris *rvb_vers_gris_luminance(const ImageRVB *img);
/** Image de gris -> RVB (R = V = B). */
ImageRVB  *gris_vers_rvb(const ImageGris *img);

/** CMJ = 1 - RVB (synthese soustractive, imprimerie). Sur 8 bits : C = 255 - R ... */
void rvb_vers_cmj(unsigned char r, unsigned char v, unsigned char b,
                  unsigned char *c, unsigned char *m, unsigned char *j);

/**
 * RVB (0..255) -> TSV : T (teinte) en degres [0,360[, S (saturation) dans [0,1],
 * V (valeur) = max(R,V,B)/255 dans [0,1].
 */
void rvb_vers_tsv(unsigned char r, unsigned char v, unsigned char b, double *t, double *s, double *val);
/** TSV -> RVB (operation inverse). */
void tsv_vers_rvb(double t, double s, double val, unsigned char *r, unsigned char *v, unsigned char *b);

/** RVB (sRGB) -> CIE XYZ (illuminant D65). */
void rvb_vers_xyz(unsigned char r, unsigned char v, unsigned char b, double *X, double *Y, double *Z);
/** RVB -> CIE L*a*b* : L dans [0,100], a (vert- / rouge+), b (bleu- / jaune+). */
void rvb_vers_lab(unsigned char r, unsigned char v, unsigned char b, double *L, double *a, double *bb);
/** Distance couleur Delta E (CIE76) = distance euclidienne dans Lab. */
double delta_e(const double lab1[3], const double lab2[3]);

/**
 * Histogramme 3D RVB reduit a N x N x N cases (ex. N = 32).
 * Retourne un tableau de N^3 compteurs (a liberer avec free) ; case [r][v][b].
 */
long *histogramme_3d(const ImageRVB *img, int N);

/**
 * Segmentation par teinte : masque = 1 si la teinte est dans [tmin, tmax]
 * (intervalle CIRCULAIRE : tmin > tmax signifie "passe par 0", ex. 350..20)
 * et si la saturation > smin (sinon le pixel est un gris, teinte non significative).
 */
ImageGris *segmentation_teinte(const ImageRVB *img, double tmin, double tmax, double smin);

/** Multiplie la saturation par `facteur` (ex. 0.8 = -20 %, 1.2 = +20 %). */
ImageRVB *modifier_saturation(const ImageRVB *img, double facteur);

/** Egalisation de l'histogramme d'une image couleur sur la seule composante V (teinte preservee). */
ImageRVB *egalisation_couleur_v(const ImageRVB *img);

/** Seuillage couleur "vote" : 1 si au moins `nb_min` composantes sur 3 depassent leur seuil. */
ImageGris *seuillage_couleur_vote(const ImageRVB *img, const int seuils[3], int nb_min);

#endif
