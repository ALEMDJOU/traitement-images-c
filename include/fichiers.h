/**
 * @file fichiers.h
 * @brief Lecture et ecriture des formats d'images courants (PNG, JPEG, BMP,
 *        TGA, GIF, PGM/PPM), pour travailler sur de vraies photos.
 *
 * Le decodage et l'encodage sont confies a la bibliotheque stb (domaine public,
 * fichiers d'en-tete inclus dans third_party/stb) : aucune dependance a
 * installer, aucune connexion internet requise.
 *
 * Le format est choisi d'apres l'extension du fichier :
 *   - lecture  : .png .jpg .jpeg .bmp .tga .gif .pgm .ppm .psd .hdr
 *   - ecriture : .png .jpg .jpeg .bmp .tga .pgm .ppm
 */
#ifndef FICHIERS_H
#define FICHIERS_H

#include "image.h"

/**
 * Charge une image quelconque et la convertit en niveaux de gris
 * (luminance Y = 0.299 R + 0.587 V + 0.114 B). Retourne NULL en cas d'erreur.
 */
ImageGris *image_charger_gris(const char *chemin);

/** Charge une image quelconque en couleur RVB (une image grise donne R = V = B). */
ImageRVB  *image_charger_rvb(const char *chemin);

/**
 * Enregistre une image en niveaux de gris ; le format depend de l'extension.
 * Retourne 0 en cas de succes, -1 sinon.
 */
int image_sauver_gris(const char *chemin, const ImageGris *img);

/** Enregistre une image couleur ; le format depend de l'extension. */
int image_sauver_rvb(const char *chemin, const ImageRVB *img);

/**
 * Reduit une image (moyenne par blocs) pour que son plus grand cote ne depasse
 * pas `cote_max` pixels. Utile pour accelerer les traitements sur des photos
 * de plusieurs megapixels. Retourne une copie si l'image est deja assez petite.
 */
ImageGris *image_reduire_gris(const ImageGris *img, int cote_max);
ImageRVB  *image_reduire_rvb(const ImageRVB *img, int cote_max);

/**
 * Cree un dossier s'il n'existe pas encore (Windows et Unix).
 * Retourne 0 si le dossier existe a la fin de l'appel, -1 sinon.
 */
int dossier_creer(const char *chemin);

#endif /* FICHIERS_H */
