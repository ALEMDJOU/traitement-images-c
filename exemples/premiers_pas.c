/**
 * @file premiers_pas.c
 * @brief Exemple minimal : lit une image (PNG, JPEG...), la lisse, detecte ses contours
 *        (Sobel) et la segmente (Otsu).
 *
 * Usage : premiers_pas photo.jpg   (PNG, JPEG, BMP, PGM...)
 *         (sans argument, une image de test est generee)
 * Produit : contours.png et masque.png dans le dossier courant.
 */
#include "traitement_images.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    /* 1. Acquisition : image fournie ou image de synthese */
    ImageGris *img = (argc > 1) ? image_charger_gris(argv[1]) : generer_formes(256, 256, 10, 1);
    if (!img) return 1;

    /* 2. Pre-traitement : lissage gaussien 5x5 (sigma = 1) */
    ImageGris *lisse = filtre_gaussien(img, 5, 1.0);

    /* 3. Contours : norme du gradient de Sobel, ramenee dans [0,255] */
    Gradient g = gradient(lisse, GRAD_SOBEL);
    ImageGris *contours = reelle_vers_gris_normalise(g.norme);
    image_sauver_gris("contours.png", contours);

    /* 4. Segmentation : seuil automatique d'Otsu, masque binaire affiche en 0/255 */
    int seuil = seuil_otsu(lisse);
    ImageGris *masque = seuillage(lisse, seuil);
    ImageGris *affichage = binaire_vers_affichage(masque);
    image_sauver_gris("masque.png", affichage);
    printf("Seuil d'Otsu : %d -> contours.png et masque.png ecrits\n", seuil);

    /* 5. Liberation de la memoire (chaque fonction qui renvoie une image l'alloue) */
    image_gris_liberer(affichage);
    image_gris_liberer(masque);
    image_gris_liberer(contours);
    gradient_liberer(&g);
    image_gris_liberer(lisse);
    image_gris_liberer(img);
    return 0;
}
