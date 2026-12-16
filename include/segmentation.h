/**
 * @file segmentation.h
 * @brief Chapitre 6 - Segmentation : seuillage (simple, multiple, automatique
 *        d'Otsu, adaptatif local), k-moyennes, division-fusion (quadtree),
 *        croissance de regions.
 */
#ifndef SEGMENTATION_H
#define SEGMENTATION_H

#include "image.h"

/* ------------------------------ Seuillage ------------------------- */

/** g(x,y) = 1 si f(x,y) >= T, 0 sinon  (image binaire 0/1). */
ImageGris *seuillage(const ImageGris *img, int T);
/** n seuils croissants -> n+1 classes (valeurs 0..n). */
ImageGris *multi_seuillage(const ImageGris *img, const int *seuils, int n);

/** Seuil = moyenne des niveaux de gris. */
int seuil_moyenne(const ImageGris *img);
/** Seuil = (min + max) / 2. */
int seuil_milieu_dynamique(const ImageGris *img);
/** Seuil iteratif (Ridler-Calvard / "balance" des deux sections de l'histogramme). */
int seuil_iteratif(const ImageGris *img);
/** Seuil d'Otsu : minimise la variance intra-classes sigma_w^2 = P1 s1^2 + P2 s2^2. */
int seuil_otsu(const ImageGris *img);
/** Otsu calcule directement sur un histogramme (utile pour le seuillage adaptatif). */
int seuil_otsu_histogramme(const long H[256]);

/**
 * Seuillage adaptatif par blocs : l'image est decoupee en sous-images
 * taille_bloc x taille_bloc ; chaque bloc est seuille avec son propre seuil
 * d'Otsu si sa variance > variance_min, sinon il est affecte entierement a la
 * classe la plus proche de la moyenne globale.
 */
ImageGris *seuillage_adaptatif_blocs(const ImageGris *img, int taille_bloc, double variance_min);
/** Seuillage local : T(x,y) = moyenne locale (fenetre taille) - C. */
ImageGris *seuillage_local_moyenne(const ImageGris *img, int taille, int C);

/* ---------------------------- k-moyennes -------------------------- */

/**
 * k-moyennes sur l'intensite. `etiquettes` recoit le numero du groupe de chaque
 * pixel ; `centres` (taille k) recoit les centres finaux. Retourne le nombre
 * d'iterations.
 */
int kmoyennes_gris(const ImageGris *img, int k, ImageEntiere *etiquettes, double *centres, int iter_max);
/** k-moyennes sur la couleur (vecteurs R,V,B). centres : k*3 valeurs. */
int kmoyennes_rvb(const ImageRVB *img, int k, ImageEntiere *etiquettes, double *centres, int iter_max);
/** Image ou chaque pixel est remplace par le centre de son groupe. */
ImageGris *kmoyennes_reconstruire(const ImageEntiere *etiq, const double *centres);

/* ------------------------- Division - fusion ---------------------- */

/**
 * Split-and-merge : division recursive en quadtree tant que le bloc n'est pas
 * homogene (ecart-type > seuil_div et taille > taille_min), puis fusion des
 * blocs adjacents dont les moyennes different de moins de seuil_fus.
 * Retourne le nombre de regions ; `etiquettes` recoit le numero de region.
 */
int division_fusion(const ImageGris *img, double seuil_div, double seuil_fus,
                    int taille_min, ImageEntiere *etiquettes);

/* ------------------------ Croissance de regions ------------------- */

/**
 * Croissance a partir d'un germe (x0,y0) : on ajoute les voisins (4-connexite)
 * dont le niveau de gris differe de la MOYENNE COURANTE de la region de moins
 * de `seuil`. Retourne le nombre de pixels de la region ; `masque` (0/1).
 */
long croissance_region(const ImageGris *img, int x0, int y0, double seuil, ImageGris *masque);
/** Croissance avec plusieurs germes ; chaque germe i donne l'etiquette i+1. */
void croissance_multi_germes(const ImageGris *img, const int *gx, const int *gy, int n,
                             double seuil, ImageEntiere *etiquettes);

/** Etiquettes -> image en niveaux de gris (couleurs reparties sur 0..255) pour affichage. */
ImageGris *etiquettes_en_image(const ImageEntiere *etiq);
/** Etiquettes -> image ou chaque region prend la moyenne de ses pixels dans `img`. */
ImageGris *etiquettes_moyenne(const ImageEntiere *etiq, const ImageGris *img);

#endif
