/**
 * @file traitement_images.h
 * @brief En-tete unique : inclut toute la bibliotheque.
 *
 *     #include "traitement_images.h"
 *
 * Modules (un par chapitre du cours) :
 *   - image.h           : types d'images, E/S PGM/PPM, numerisation      (ch. 1)
 *   - traitement_base.h : histogramme, contraste, LUT, interpolation      (ch. 2)
 *   - convolution.h     : convolution, filtres lineaires et median        (ch. 3)
 *   - fourier.h         : FFT et filtrage frequentiel                     (ch. 4)
 *   - contours.h        : gradient, Laplacien, Canny, Hough               (ch. 5)
 *   - segmentation.h    : seuillages, Otsu, k-moyennes, regions           (ch. 6)
 *   - couleur.h         : espaces couleur RVB, TSV, Lab                   (ch. 7)
 *   - binaire.h         : connexite, etiquetage, morphologie              (ch. 8)
 *   - texture.h         : moments, co-occurrences, Gabor                  (ch. 9)
 *   - chaine.h          : chaine complete, images de test                 (ch. 10)
 *   - fichiers.h        : lecture/ecriture PNG, JPEG, BMP (via stb, hors ligne)
 *   - alea.h            : generateur pseudo-aleatoire reproductible
 */
#ifndef TRAITEMENT_IMAGES_H
#define TRAITEMENT_IMAGES_H

#define TRAITEMENT_IMAGES_VERSION "1.0.0"

#include "image.h"
#include "traitement_base.h"
#include "convolution.h"
#include "fourier.h"
#include "contours.h"
#include "segmentation.h"
#include "couleur.h"
#include "binaire.h"
#include "texture.h"
#include "chaine.h"
#include "fichiers.h"
#include "alea.h"

#endif /* TRAITEMENT_IMAGES_H */
