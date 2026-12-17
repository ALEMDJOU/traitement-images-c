/**
 * @file binaire.h
 * @brief Chapitre 8 - Images binaires : connexite, distances discretes,
 *        codage de Freeman, etiquetage des composantes connexes, seuillage
 *        par hysteresis, morphologie mathematique.
 *
 * Convention : image binaire = ImageGris avec fond = 0 et objet = 1.
 */
#ifndef BINAIRE_H
#define BINAIRE_H

#include "image.h"

/* ---------------------- Distances discretes ----------------------- */

int    distance_d4(int x, int y, int s, int t);   /**< |x-s| + |y-t| (Manhattan, "diamant")   */
int    distance_d8(int x, int y, int s, int t);   /**< max(|x-s|,|y-t|) (echiquier, "carre")   */
double distance_euclidienne(int x, int y, int s, int t);

/**
 * Transformee en distance (chanfrein 2 passes) : pour chaque pixel objet,
 * distance (D4 ou D8) au pixel de fond le plus proche.
 */
ImageEntiere *transformee_distance(const ImageGris *bin, int connexite);

/* -------------------------- Codage de Freeman --------------------- */

/**
 * Directions de Freeman en 8-connexite (y vers le bas) :
 *        3 2 1
 *        4 . 0
 *        5 6 7
 * Suit le contour exterieur de l'objet qui contient le premier pixel objet
 * rencontre (balayage haut-gauche), dans le sens horaire a l'ecran.
 * Retourne la longueur de la chaine (codes dans `codes`, au plus `max`).
 */
int code_freeman(const ImageGris *bin, int *x_depart, int *y_depart, int *codes, int max);
/** Reconstruit les pixels du contour a partir du code de Freeman. */
void freeman_dessiner(ImageGris *img, int x0, int y0, const int *codes, int n, unsigned char val);
/** Perimetre estime : nb codes pairs + sqrt(2) x nb codes impairs. */
double freeman_perimetre(const int *codes, int n);

/* -------------------- Etiquetage des composantes ------------------ */

/**
 * Etiquetage par parcours successifs (methode du cours) : 1er parcours
 * haut-gauche -> bas-droite (plus petite etiquette des voisins deja vus ou
 * nouvelle etiquette), puis parcours alternes jusqu'a stabilite.
 * Retourne le nombre de composantes ; etiquettes 1..n (0 = fond).
 */
int etiquetage_parcours(const ImageGris *bin, int connexite, ImageEntiere *etiq);
/** Etiquetage en 2 passes avec table d'equivalences (union-find). */
int etiquetage_union_find(const ImageGris *bin, int connexite, ImageEntiere *etiq);

/** Caracteristiques d'une composante connexe. */
typedef struct {
    long aire;                 /**< nombre de pixels */
    double cx, cy;             /**< centre de gravite */
    int xmin, ymin, xmax, ymax;/**< boite englobante */
} Composante;

/** Calcule les caracteristiques des n composantes (tableau de taille n+1, indice = etiquette). */
void composantes_mesurer(const ImageEntiere *etiq, int n, Composante *c);
/** Supprime les composantes de moins de `aire_min` pixels (nettoyage post-segmentation). */
ImageGris *supprimer_petites_composantes(const ImageGris *bin, long aire_min, int connexite);
/** Bouchage des trous : le fond non relie au bord de l'image devient objet. */
ImageGris *boucher_trous(const ImageGris *bin);


/* ----------------------- Seuillage par hysteresis ----------------- */

/**
 * (1) pixels >= seuil_haut -> contours surs ; (2) on ajoute les pixels
 * >= seuil_bas CONNECTES (8-connexite) a un contour sur.
 */
ImageGris *seuillage_hysteresis(const ImageReelle *img, double seuil_bas, double seuil_haut);

/* --------------------- Morphologie mathematique ------------------- */

/** Element structurant : masque binaire de taille impaire, origine au centre. */
typedef struct { int largeur, hauteur; unsigned char *m; } ElementStructurant;

ElementStructurant *es_croix(void);            /**< connexite 4 (croix 3x3) */
ElementStructurant *es_carre(int taille);      /**< connexite 8 (carre)     */
ElementStructurant *es_disque(int rayon);
void                es_liberer(ElementStructurant *es);

/** Erosion : le pixel reste objet si TOUS les pixels sous l'element sont objet. */
ImageGris *erosion(const ImageGris *bin, const ElementStructurant *es);
/** Dilatation : le pixel devient objet si AU MOINS UN pixel sous l'element est objet. */
ImageGris *dilatation(const ImageGris *bin, const ElementStructurant *es);
/** Ouverture = erosion puis dilatation (supprime les petits objets / le bruit). */
ImageGris *ouverture(const ImageGris *bin, const ElementStructurant *es);
/** Fermeture = dilatation puis erosion (bouche les petits trous). */
ImageGris *fermeture(const ImageGris *bin, const ElementStructurant *es);
/** Gradient interne = image - erodee (contour interieur). */
ImageGris *gradient_interne(const ImageGris *bin, const ElementStructurant *es);
/** Gradient externe = dilatee - image (contour exterieur). */
ImageGris *gradient_externe(const ImageGris *bin, const ElementStructurant *es);
/** Gradient morphologique = dilatee - erodee. */
ImageGris *gradient_morphologique(const ImageGris *bin, const ElementStructurant *es);

/** Erosion / dilatation en niveaux de gris (min / max sous l'element). */
ImageGris *erosion_gris(const ImageGris *img, const ElementStructurant *es);
ImageGris *dilatation_gris(const ImageGris *img, const ElementStructurant *es);

/* ------------------------- Separation d'objets ------------------------- */
/**
 * Separation d'objets qui se touchent, par marqueurs :
 *   1. une erosion par `es` (assez grand) detache les objets et laisse un
 *      "noyau" (marqueur) par objet ;
 *   2. les marqueurs sont etiquetes (8-connexite) ;
 *   3. chaque etiquette est propagee en largeur a l'interieur du masque
 *      d'origine (reconstruction geodesique) : chaque pixel recoit l'etiquette
 *      du marqueur le plus proche en chemin interne a l'objet.
 * Les pixels non atteints (objets trop fins, effaces par l'erosion) restent a 0.
 * Retourne le nombre d'objets.
 */
int separer_par_marqueurs(const ImageGris *bin, const ElementStructurant *es, ImageEntiere *etiq);

#endif
