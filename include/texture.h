/**
 * @file texture.h
 * @brief Chapitre 9 - Analyse de texture :
 *   (1) statistiques du premier ordre (moments de l'histogramme),
 *   (2) matrices de co-occurrence de Haralick et leurs parametres,
 *   (3) analyse frequentielle par banc de filtres de Gabor,
 *   + distances entre descripteurs (Chi2, euclidienne).
 */
#ifndef TEXTURE_H
#define TEXTURE_H

#include "image.h"

/* --------------------- Statistiques du 1er ordre ------------------ */

typedef struct {
    double moyenne;     /**< moment d'ordre 1                                  */
    double variance;    /**< moment centre d'ordre 2                            */
    double skewness;    /**< dissymetrie (moment centre 3 / sigma^3)            */
    double kurtosis;    /**< aplatissement (moment centre 4 / sigma^4 - 3)      */
    double energie;     /**< uniformite : somme p(k)^2                          */
    double entropie;    /**< -somme p(k) log2 p(k)                              */
} StatsPremierOrdre;

/** Statistiques calculees sur une fenetre (x,y,l,h) de l'image (l=h=0 : image entiere). */
StatsPremierOrdre stats_premier_ordre(const ImageGris *img, int x, int y, int l, int h);

/** Distance du Chi2 entre deux histogrammes normalises de n cases. */
double distance_chi2(const double *h1, const double *h2, int n);

/* ------------------------ Co-occurrences -------------------------- */

/** Matrice de co-occurrence Ng x Ng normalisee (somme = 1). */
typedef struct {
    int Ng;          /**< nombre de niveaux (8, 16, 32 ... apres reduction) */
    double *p;       /**< p[i*Ng + j]                                       */
} Cooccurrence;

/**
 * Calcule la matrice pour une distance d et une direction (0, 45, 90, 135
 * degres). Les niveaux de gris sont d'abord reduits a Ng niveaux.
 * symetrique != 0 : on compte (i,j) ET (j,i) (convention de Haralick).
 */
Cooccurrence *cooccurrence(const ImageGris *img, int Ng, int distance, int angle_deg, int symetrique);
/** Version "brute" non normalisee (pour verifier les exemples du cours). */
void cooccurrence_comptes(const ImageGris *img, int Ng, int dx, int dy, long *M);
void cooccurrence_liberer(Cooccurrence *c);

/** Principaux parametres de Haralick. */
typedef struct {
    double moyenne, variance;
    double energie;        /**< somme p(i,j)^2  (= ASM)                 */
    double contraste;      /**< inertie : somme (i-j)^2 p(i,j)          */
    double entropie;       /**< -somme p log p                          */
    double mdi;            /**< moment differentiel inverse : somme p/(1+(i-j)^2) */
    double correlation;
} ParamsHaralick;

ParamsHaralick haralick(const Cooccurrence *c);

/* ---------------------------- Gabor ------------------------------- */

/**
 * Noyau de Gabor complexe : gaussienne (ecart-type sigma) x onde
 * exp(i 2 pi f x') ou x' = x cos(theta) + y sin(theta).
 * Partie reelle = filtre pair (cosinus), partie imaginaire = filtre impair (sinus).
 * reel et imag : tableaux de taille*taille.
 */
void noyau_gabor(int taille, double sigma, double theta, double frequence, double *reel, double *imag);

/**
 * Banc de filtres de Gabor : n_echelles x n_orientations filtres ; pour chaque
 * filtre on calcule la moyenne et l'ecart-type de |reponse|^2.
 * `vecteur` doit contenir 2 * n_echelles * n_orientations cases.
 * Retourne la longueur du vecteur de caracteristiques.
 */
int caracteristiques_gabor(const ImageGris *img, int n_echelles, int n_orientations, double *vecteur);
/** Image de l'energie |reponse|^2 d'un filtre de Gabor (pour visualisation). */
ImageReelle *reponse_gabor(const ImageGris *img, double sigma, double theta, double frequence);

/** Distance euclidienne entre deux vecteurs de caracteristiques. */
double distance_euclidienne_vecteurs(const double *a, const double *b, int n);

/**
 * Classification simple : retourne l'indice de la texture de reference la plus
 * proche (plus proche voisin) du vecteur `v`.
 */
int classer_plus_proche(const double *v, const double *refs, int n_refs, int dim);

#endif
