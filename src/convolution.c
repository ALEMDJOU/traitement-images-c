/**
 * @file convolution.c
 * @brief Chapitre 3 - Implementation de la convolution et des filtres spatiaux.
 *
 * Transformation LOCALE : la nouvelle valeur d'un pixel depend de ses voisins.
 */
#include "convolution.h"
#include "alea.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/*  Noyaux                                                              */
/* ================================================================== */

Noyau *noyau_creer(int largeur, int hauteur)
{
    Noyau *k = malloc(sizeof *k);
    k->largeur = largeur;
    k->hauteur = hauteur;
    k->coef = calloc((size_t)largeur * hauteur, sizeof(double));
    return k;
}

void noyau_liberer(Noyau *k) { if (k) { free(k->coef); free(k); } }

Noyau *noyau_depuis_tableau(int largeur, int hauteur, const double *coef)
{
    Noyau *k = noyau_creer(largeur, hauteur);
    memcpy(k->coef, coef, (size_t)largeur * hauteur * sizeof(double));
    return k;
}

void noyau_normaliser(Noyau *k)
{
    double s = 0;
    int n = k->largeur * k->hauteur;
    for (int i = 0; i < n; i++) s += k->coef[i];
    if (fabs(s) > 1e-12)                       /* somme des coefficients = 1 */
        for (int i = 0; i < n; i++) k->coef[i] /= s;
}

Noyau *noyau_moyenneur(int taille)
{
    Noyau *k = noyau_creer(taille, taille);
    for (int i = 0; i < taille * taille; i++) k->coef[i] = 1.0 / (taille * taille);
    return k;
}

Noyau *noyau_gaussien(int taille, double sigma)
{
    Noyau *k = noyau_creer(taille, taille);
    int c = taille / 2;
    for (int v = 0; v < taille; v++)
        for (int u = 0; u < taille; u++) {
            double dx = u - c, dy = v - c;
            /* G(x,y) = exp(-(x^2+y^2) / (2 sigma^2)) ; la constante disparait a la normalisation */
            k->coef[v * taille + u] = exp(-(dx * dx + dy * dy) / (2 * sigma * sigma));
        }
    noyau_normaliser(k);
    return k;
}

Noyau *noyau_gaussien_cours_5x5(void)
{
    static const double g[25] = {
        1, 2,  3, 2, 1,
        2, 6,  8, 6, 2,
        3, 8, 10, 8, 3,
        2, 6,  8, 6, 2,
        1, 2,  3, 2, 1 };        /* somme = 98 */
    Noyau *k = noyau_depuis_tableau(5, 5, g);
    noyau_normaliser(k);         /* division par 98 */
    return k;
}

/* ================================================================== */
/*  Gestion des bords                                                   */
/* ================================================================== */

/**
 * Ramene la coordonnee c dans [0, n-1] selon le mode de bord.
 * Retourne -1 si le pixel doit etre considere comme absent (BORD_ZERO / BORD_PARTIEL).
 */
static int coord_bord(int c, int n, ModeBord bord)
{
    if (c >= 0 && c < n) return c;
    switch (bord) {
    case BORD_REPLIQUE:
        return c < 0 ? 0 : n - 1;
    case BORD_MIROIR:
        /* symetrie par rapport au bord : -1 -> 1, -2 -> 2, n -> n-2, ... */
        while (c < 0 || c >= n) {
            if (c < 0)  c = -c;
            if (c >= n) c = 2 * (n - 1) - c;
        }
        return c;
    default:
        return -1;
    }
}

/* ================================================================== */
/*  Convolution                                                         */
/* ================================================================== */

ImageReelle *convolution_reelle(const ImageReelle *img, const Noyau *k, ModeBord bord)
{
    ImageReelle *dst = image_reelle_creer(img->largeur, img->hauteur);
    int cx = k->largeur / 2, cy = k->hauteur / 2;   /* centre du noyau */

    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            double somme = 0, poids = 0, poids_total = 0;
            for (int v = 0; v < k->hauteur; v++)
                for (int u = 0; u < k->largeur; u++) {
                    double c = k->coef[v * k->largeur + u];
                    poids_total += c;
                    /* VRAIE convolution : I(x-u', y-v') K(u',v') avec u' = u - cx.
                     * Pour les noyaux symetriques (moyenne, gauss) c'est
                     * identique a la correlation. */
                    int xi = coord_bord(x - (u - cx), img->largeur, bord);
                    int yi = coord_bord(y - (v - cy), img->hauteur, bord);
                    if (xi < 0 || yi < 0) continue;          /* pixel absent */
                    somme += c * PIX(img, xi, yi);
                    poids += c;
                }
            /* Convolution partielle : on renormalise par la portion du noyau utilisee */
            if (bord == BORD_PARTIEL && fabs(poids) > 1e-12 && fabs(poids_total) > 1e-12)
                somme *= poids_total / poids;
            PIX(dst, x, y) = (float)somme;
        }
    return dst;
}

ImageGris *convolution(const ImageGris *img, const Noyau *k, ModeBord bord)
{
    ImageReelle *r = gris_vers_reelle(img);
    ImageReelle *c = convolution_reelle(r, k, bord);
    ImageGris *dst = reelle_vers_gris_sature(c, 0);   /* saturation dans [0,255] */
    image_reelle_liberer(r);
    image_reelle_liberer(c);
    return dst;
}

ImageReelle *convolution_separable(const ImageReelle *img, const double *kx, int nx,
                                   const double *ky, int ny, ModeBord bord)
{
    Noyau *kl = noyau_depuis_tableau(nx, 1, kx);   /* noyau ligne   1 x nx */
    Noyau *kc = noyau_depuis_tableau(1, ny, ky);   /* noyau colonne ny x 1 */
    ImageReelle *tmp = convolution_reelle(img, kl, bord);
    ImageReelle *dst = convolution_reelle(tmp, kc, bord);
    image_reelle_liberer(tmp);
    noyau_liberer(kl);
    noyau_liberer(kc);
    return dst;
}

/* ================================================================== */
/*  Filtres lineaires                                                   */
/* ================================================================== */

ImageGris *filtre_moyenneur(const ImageGris *img, int taille)
{
    Noyau *k = noyau_moyenneur(taille);
    ImageGris *d = convolution(img, k, BORD_MIROIR);
    noyau_liberer(k);
    return d;
}

ImageGris *filtre_gaussien(const ImageGris *img, int taille, double sigma)
{
    Noyau *k = noyau_gaussien(taille, sigma);
    ImageGris *d = convolution(img, k, BORD_MIROIR);
    noyau_liberer(k);
    return d;
}

ImageGris *filtre_rehaussement(const ImageGris *img, double alpha)
{
    ImageGris *flou = filtre_gaussien(img, 5, 1.0);
    size_t n = (size_t)img->largeur * img->hauteur;
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    for (size_t i = 0; i < n; i++) {
        /* (I - flou) = hautes frequences (details) ; on les ajoute a l'image */
        double ph = (double)img->pixels[i] - flou->pixels[i];
        d->pixels[i] = sature(img->pixels[i] + alpha * ph);
    }
    image_gris_liberer(flou);
    return d;
}

/* ================================================================== */
/*  Filtres non lineaires (ordre)                                       */
/* ================================================================== */

/* Comparaison pour qsort */
static int cmp_uc(const void *a, const void *b)
{
    return (int)*(const unsigned char *)a - (int)*(const unsigned char *)b;
}

/**
 * Filtre d'ordre generique : trie les valeurs du voisinage et garde celle
 * de rang `quel` (0 = min, 1 = mediane, 2 = max).
 */
static ImageGris *filtre_ordre(const ImageGris *img, int taille, int quel)
{
    int r = taille / 2;
    unsigned char *v = malloc((size_t)taille * taille);
    ImageGris *dst = image_gris_creer(img->largeur, img->hauteur);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            int n = 0;
            for (int j = -r; j <= r; j++)
                for (int i = -r; i <= r; i++) {
                    int xi = coord_bord(x + i, img->largeur, BORD_MIROIR);
                    int yj = coord_bord(y + j, img->hauteur, BORD_MIROIR);
                    v[n++] = PIX(img, xi, yj);
                }
            qsort(v, (size_t)n, 1, cmp_uc);               /* tri des voisins */
            PIX(dst, x, y) = quel == 0 ? v[0] : quel == 2 ? v[n - 1] : v[n / 2];
        }
    free(v);
    return dst;
}

ImageGris *filtre_median(const ImageGris *img, int taille) { return filtre_ordre(img, taille, 1); }
ImageGris *filtre_min(const ImageGris *img, int taille)    { return filtre_ordre(img, taille, 0); }
ImageGris *filtre_max(const ImageGris *img, int taille)    { return filtre_ordre(img, taille, 2); }

/* ================================================================== */
/*  Bruit                                                               */
/* ================================================================== */

/* Les bruits utilisent le generateur reproductible de alea.h : avec la meme
 * graine, on obtient exactement la meme image bruitee sur toutes les machines. */

ImageGris *bruit_poivre_sel(const ImageGris *img, double p, unsigned graine)
{
    Alea g;
    alea_init(&g, graine);
    ImageGris *d = image_gris_copier(img);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        double t = alea_uniforme(&g);
        if (t < p / 2)      d->pixels[i] = 0;     /* poivre (moitie des pixels touches) */
        else if (t < p)     d->pixels[i] = 255;   /* sel    (l'autre moitie)            */
    }
    return d;
}

ImageGris *bruit_gaussien(const ImageGris *img, double sigma, unsigned graine)
{
    Alea g;
    alea_init(&g, graine);
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++)
        d->pixels[i] = sature(img->pixels[i] + sigma * alea_gauss(&g));   /* I + N(0, sigma^2) */
    return d;
}
