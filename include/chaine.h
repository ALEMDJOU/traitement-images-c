/**
 * @file chaine.h
 * @brief Chapitre 10 - Chaine complete de traitement + generateurs d'images de test.
 *
 * Etapes d'un systeme complet (exemple de segmentation) :
 *   1. Acquisition       (ici : lecture d'un fichier ou image synthetique)
 *   2. Pre-traitement    (debruitage median, etirement / egalisation)
 *   3. Segmentation      (seuillage d'Otsu)
 *   4. Post-traitement   (ouverture/fermeture, suppression des petites regions, etiquetage)
 *   5. Analyse / sortie  (nombre d'objets, aire, centre de gravite...)
 */
#ifndef CHAINE_H
#define CHAINE_H

#include "image.h"

/** Resultat de la chaine complete. */
typedef struct {
    int seuil;               /**< seuil d'Otsu trouve       */
    int nb_objets;           /**< composantes connexes      */
    ImageGris *pretraitee;   /**< apres debruitage/contraste*/
    ImageGris *segmentee;    /**< binaire 0/1 brute         */
    ImageGris *nettoyee;     /**< binaire 0/1 post-traitee  */
    ImageEntiere *etiquettes;
} ResultatChaine;

/**
 * Execute la chaine complete. objets_clairs = 1 si les objets sont plus clairs
 * que le fond. aire_min : taille minimale d'un objet conserve. Si `rapport`
 * n'est pas NULL, un compte-rendu y est ecrit (stdout par exemple).
 */
ResultatChaine chaine_complete(const ImageGris *img, int objets_clairs, long aire_min, void *rapport);
void chaine_liberer(ResultatChaine *r);

/* ----------------------- Images de test synthetiques -------------- */

/** Fond sombre degrade + rectangles et disques clairs (+ bruit optionnel). */
ImageGris *generer_formes(int l, int h, double bruit, unsigned graine);
/** Image bimodale : objet (valeur m2) sur fond (valeur m1) + bruit gaussien sigma. */
ImageGris *generer_bimodale(int l, int h, int m1, int m2, double sigma, unsigned graine);
/** Sinusoide 2D : periode (pixels) et orientation (degres). */
ImageGris *generer_sinus(int l, int h, double periode, double angle_deg);
/** Damier de cases de `c` pixels. */
ImageGris *generer_damier(int l, int h, int c);
/** Eclairage non uniforme : formes claires sur un fond dont la luminosite varie fortement. */
ImageGris *generer_eclairage_non_uniforme(int l, int h);
/** Image couleur : disques rouge, vert, bleu, jaune sur fond gris. */
ImageRVB  *generer_couleur(int l, int h);
/** Quelques segments de droite (pour Hough). */
ImageGris *generer_droites(int l, int h);
/** Image peu contrastee (dynamique reduite [lo,hi]). */
ImageGris *generer_peu_contrastee(int l, int h, int lo, int hi);

#endif
