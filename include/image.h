/**
 * @file image.h
 * @brief Chapitre 1 - Introduction : structures de base pour representer une image.
 *
 * Une image numerique est une matrice M x N de nombres (pixels).
 *  - Image en niveaux de gris : I(x,y) dans [0..255] (8 bits, K=8, L=2^K=256)
 *  - Image binaire           : I(x,y) dans {0,1}
 *  - Image couleur (RVB)     : trois plans IR(x,y), IG(x,y), IB(x,y)
 *
 * Convention utilisee dans TOUT le projet :
 *   - x = colonne (0 .. largeur-1), y = ligne (0 .. hauteur-1)
 *   - le pixel (x,y) est stocke a l'indice  y * largeur + x  (stockage ligne par ligne)
 *
 * Formats de fichiers utilises (sans compression, cf. cours) :
 *   - PGM (P5 binaire ou P2 texte) : niveaux de gris 8 bits
 *   - PPM (P6 binaire ou P3 texte) : couleur RVB 24 bits
 */
#ifndef IMAGE_H
#define IMAGE_H

#include <stddef.h>

/* M_PI n'est pas garanti par la norme C99 : on le definit si besoin. */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ------------------------------------------------------------------ */
/*  Types                                                              */
/* ------------------------------------------------------------------ */

/** Image en niveaux de gris 8 bits (aussi utilisee pour les images binaires 0/1 ou 0/255). */
typedef struct {
    int largeur;            /**< nombre de colonnes N */
    int hauteur;            /**< nombre de lignes M   */
    unsigned char *pixels;  /**< largeur*hauteur octets */
} ImageGris;

/** Image couleur RVB 24 bits : 3 octets consecutifs (R,V,B) par pixel. */
typedef struct {
    int largeur;
    int hauteur;
    unsigned char *pixels;  /**< 3*largeur*hauteur octets : R,V,B,R,V,B,... */
} ImageRVB;

/**
 * Image de nombres reels : utile pour les resultats intermediaires
 * (gradient, laplacien, transformee de Fourier, ...) qui peuvent etre
 * negatifs ou depasser 255.
 */
typedef struct {
    int largeur;
    int hauteur;
    float *pixels;
} ImageReelle;

/** Image d'entiers : utilisee pour les etiquettes (composantes connexes, k-moyennes, ...). */
typedef struct {
    int largeur;
    int hauteur;
    int *pixels;
} ImageEntiere;

/* ------------------------------------------------------------------ */
/*  Acces aux pixels (macros pratiques)                                */
/* ------------------------------------------------------------------ */

/** Acces au pixel (x,y) d'une image (gris, reelle ou entiere). */
#define PIX(img, x, y)   ((img)->pixels[(size_t)(y) * (img)->largeur + (x)])
/** Acces a la composante c (0=R,1=V,2=B) du pixel (x,y) d'une image RVB. */
#define PIXC(img, x, y, c) ((img)->pixels[3 * ((size_t)(y) * (img)->largeur + (x)) + (c)])

/** Bornage d'une valeur entiere dans [0,255] (saturation). */
static inline unsigned char sature(double v)
{
    if (v < 0.0)   return 0;
    if (v > 255.0) return 255;
    return (unsigned char)(v + 0.5); /* arrondi au plus proche */
}

/* ------------------------------------------------------------------ */
/*  Creation / destruction                                             */
/* ------------------------------------------------------------------ */

ImageGris   *image_gris_creer(int largeur, int hauteur);
ImageRVB    *image_rvb_creer(int largeur, int hauteur);
ImageReelle *image_reelle_creer(int largeur, int hauteur);
ImageEntiere*image_entiere_creer(int largeur, int hauteur);

void image_gris_liberer(ImageGris *img);
void image_rvb_liberer(ImageRVB *img);
void image_reelle_liberer(ImageReelle *img);
void image_entiere_liberer(ImageEntiere *img);

ImageGris *image_gris_copier(const ImageGris *src);
ImageRVB  *image_rvb_copier(const ImageRVB *src);
/** Extrait la zone rectangulaire (x, y, largeur, hauteur) ; les pixels hors image valent 0. */
ImageGris *image_gris_extraire(const ImageGris *src, int x, int y, int largeur, int hauteur);

/* ------------------------------------------------------------------ */
/*  Entrees / sorties PGM et PPM                                        */
/* ------------------------------------------------------------------ */

ImageGris *pgm_lire(const char *chemin);                 /* accepte P2 et P5 */
int        pgm_ecrire(const char *chemin, const ImageGris *img); /* ecrit en P5 */
ImageRVB  *ppm_lire(const char *chemin);                 /* accepte P3 et P6 */
int        ppm_ecrire(const char *chemin, const ImageRVB *img);  /* ecrit en P6 */

/* ------------------------------------------------------------------ */
/*  Conversions                                                        */
/* ------------------------------------------------------------------ */

/** Convertit une image reelle en image 8 bits par normalisation lineaire min..max -> 0..255. */
ImageGris *reelle_vers_gris_normalise(const ImageReelle *src);
/** Convertit une image reelle en 8 bits en saturant (|v| si valeur_absolue != 0). */
ImageGris *reelle_vers_gris_sature(const ImageReelle *src, int valeur_absolue);
/** Convertit une image 8 bits en image reelle. */
ImageReelle *gris_vers_reelle(const ImageGris *src);
/** Image binaire {0,1} -> {0,255} pour l'affichage (et inversement). */
ImageGris *binaire_vers_affichage(const ImageGris *bin);
ImageGris *affichage_vers_binaire(const ImageGris *img);

/* ------------------------------------------------------------------ */
/*  Numerisation : echantillonnage et quantification                   */
/* ------------------------------------------------------------------ */

/**
 * Echantillonnage (reduction de la resolution spatiale) :
 * on ne garde qu'un pixel sur `pas` dans chaque direction, puis on
 * replique ce pixel pour garder la meme taille d'affichage (effet "mosaique").
 */
ImageGris *echantillonner(const ImageGris *src, int pas);

/**
 * Quantification (reduction de la resolution tonale) :
 * on ramene l'image a 2^k niveaux de gris (k bits, 1 <= k <= 8).
 */
ImageGris *quantifier(const ImageGris *src, int k);

/** Taille memoire (en bits) d'une image M x N codee sur K bits : b = M*N*K. */
long taille_en_bits(int M, int N, int K);

/**
 * Profil d'intensite : copie dans `profil` (taille >= largeur) les valeurs
 * de la ligne y de l'image (signal 1D). Retourne le nombre de valeurs copiees.
 */
int profil_ligne(const ImageGris *img, int y, int *profil);

/** Profil d'intensite le long d'un segment (x0,y0)-(x1,y1) (algorithme de Bresenham). */
int profil_segment(const ImageGris *img, int x0, int y0, int x1, int y1, int *profil, int max);

#endif /* IMAGE_H */
