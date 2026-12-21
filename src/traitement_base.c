/**
 * @file traitement_base.c
 * @brief Chapitre 2 - Implementation des traitements ponctuels de base.
 *
 * Rappel : une transformation PONCTUELLE calcule la nouvelle valeur d'un
 * pixel uniquement a partir de son ancienne valeur : g(x,y) = T[f(x,y)].
 * Comme il n'y a que 256 valeurs possibles, on pre-calcule T dans une LUT.
 */
#include "traitement_base.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/*  Histogramme                                                         */
/* ================================================================== */

void histogramme(const ImageGris *img, long H[256])
{
    memset(H, 0, 256 * sizeof(long));
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) H[img->pixels[i]]++;   /* on compte chaque valeur */
}

void histogramme_normalise(const ImageGris *img, double Hn[256])
{
    long H[256];
    histogramme(img, H);
    double nbp = (double)img->largeur * img->hauteur;     /* Nbp : nombre de pixels */
    for (int k = 0; k < 256; k++) Hn[k] = H[k] / nbp;
}

void histogramme_cumule(const ImageGris *img, double C[256])
{
    double Hn[256];
    histogramme_normalise(img, Hn);
    double somme = 0.0;
    for (int k = 0; k < 256; k++) {     /* C(i) = somme_{j=0}^{i} Hn(j) */
        somme += Hn[k];
        C[k] = somme;
    }
}

void dynamique(const ImageGris *img, int *vmin, int *vmax)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    int mn = 255, mx = 0;
    for (size_t i = 0; i < n; i++) {
        if (img->pixels[i] < mn) mn = img->pixels[i];
        if (img->pixels[i] > mx) mx = img->pixels[i];
    }
    *vmin = mn;
    *vmax = mx;
}

ImageGris *histogramme_en_image(const ImageGris *img, int hauteur)
{
    long H[256], hmax = 1;
    histogramme(img, H);
    for (int k = 0; k < 256; k++) if (H[k] > hmax) hmax = H[k];
    ImageGris *dst = image_gris_creer(256, hauteur);
    memset(dst->pixels, 255, (size_t)256 * hauteur);               /* fond blanc */
    for (int k = 0; k < 256; k++) {
        int barre = (int)((double)H[k] / hmax * (hauteur - 1));   /* hauteur de la barre */
        for (int y = hauteur - 1; y >= hauteur - 1 - barre; y--) PIX(dst, k, y) = 0;
    }
    return dst;
}

/* ================================================================== */
/*  Luminance et contraste                                              */
/* ================================================================== */

double luminance(const ImageGris *img)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    double s = 0;
    for (size_t i = 0; i < n; i++) s += img->pixels[i];
    return s / n;
}

double contraste_ecart_type(const ImageGris *img)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    double m = luminance(img), s = 0;
    for (size_t i = 0; i < n; i++) {
        double d = img->pixels[i] - m;
        s += d * d;
    }
    return sqrt(s / n);     /* ecart-type = racine de la variance */
}

double contraste_min_max(const ImageGris *img)
{
    int mn, mx;
    dynamique(img, &mn, &mx);
    return (mx + mn) ? (double)(mx - mn) / (mx + mn) : 0.0;
}

/* ================================================================== */
/*  LUT                                                                 */
/* ================================================================== */

ImageGris *appliquer_lut(const ImageGris *img, const unsigned char lut[256])
{
    size_t n = (size_t)img->largeur * img->hauteur;
    ImageGris *dst = image_gris_creer(img->largeur, img->hauteur);
    for (size_t i = 0; i < n; i++) dst->pixels[i] = lut[img->pixels[i]];
    return dst;
}

/* ================================================================== */
/*  Amelioration du contraste                                           */
/* ================================================================== */

ImageGris *etirement_lineaire(const ImageGris *img)
{
    int mn, mx;
    dynamique(img, &mn, &mx);
    unsigned char lut[256];
    /* Initialisation de la LUT (256 calculs au lieu de largeur*hauteur) */
    for (int i = 0; i < 256; i++)
        lut[i] = (mx > mn) ? sature(255.0 * (i - mn) / (mx - mn)) : (unsigned char)i;
    return appliquer_lut(img, lut);
}

ImageGris *etirement_sature(const ImageGris *img, int smin, int smax)
{
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) {
        if (i <= smin)       lut[i] = 0;           /* tout ce qui est sous Smin -> noir */
        else if (i >= smax)  lut[i] = 255;         /* tout ce qui est au-dessus de Smax -> blanc */
        else                 lut[i] = sature(255.0 * (i - smin) / (smax - smin));
    }
    return appliquer_lut(img, lut);
}

ImageGris *etirement_par_morceaux(const ImageGris *img, int x1, int y1, int x2, int y2)
{
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) {
        double v;
        if (i < x1)       v = x1 ? (double)y1 * i / x1 : y1;                          /* segment 1 */
        else if (i < x2)  v = y1 + (double)(y2 - y1) * (i - x1) / (x2 - x1);         /* segment 2 */
        else              v = (x2 < 255) ? y2 + (double)(255 - y2) * (i - x2) / (255 - x2) : 255; /* segment 3 */
        lut[i] = sature(v);
    }
    return appliquer_lut(img, lut);
}

ImageGris *correction_gamma(const ImageGris *img, double gamma)
{
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) lut[i] = sature(255.0 * pow(i / 255.0, 1.0 / gamma));
    return appliquer_lut(img, lut);
}

ImageGris *negatif(const ImageGris *img)
{
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) lut[i] = (unsigned char)(255 - i);
    return appliquer_lut(img, lut);
}

ImageGris *transformation_log(const ImageGris *img)
{
    unsigned char lut[256];
    double c = 255.0 / log(256.0);   /* c choisi pour que 255 -> 255 */
    for (int i = 0; i < 256; i++) lut[i] = sature(c * log(1.0 + i));
    return appliquer_lut(img, lut);
}

ImageGris *egalisation_histogramme(const ImageGris *img)
{
    /* Etapes 1-3 du cours : histogramme, normalisation, cumul */
    double C[256];
    histogramme_cumule(img, C);
    /* Etape 4 : f'(x,y) = C(f(x,y)) * 255 */
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) lut[i] = sature(C[i] * 255.0);
    return appliquer_lut(img, lut);
}

ImageGris *egalisation_locale(const ImageGris *img, int taille)
{
    int r = taille / 2;
    ImageGris *dst = image_gris_creer(img->largeur, img->hauteur);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            /* rang du pixel central dans sa fenetre = valeur cumulee locale */
            int v = PIX(img, x, y), inferieurs = 0, total = 0;
            for (int j = y - r; j <= y + r; j++)
                for (int i = x - r; i <= x + r; i++) {
                    if (i < 0 || j < 0 || i >= img->largeur || j >= img->hauteur) continue;
                    total++;
                    if (PIX(img, i, j) <= v) inferieurs++;
                }
            PIX(dst, x, y) = sature(255.0 * inferieurs / total);
        }
    return dst;
}

/* ================================================================== */
/*  Operations entre images (les deux images doivent avoir la meme taille) */
/* ================================================================== */

/* Petite macro pour factoriser les operations pixel a pixel */
#define OPERATION_BINAIRE(NOM, EXPR)                                         \
    ImageGris *NOM(const ImageGris *f, const ImageGris *g)                   \
    {                                                                        \
        if (f->largeur != g->largeur || f->hauteur != g->hauteur) return NULL; \
        size_t n = (size_t)f->largeur * f->hauteur;                          \
        ImageGris *r = image_gris_creer(f->largeur, f->hauteur);             \
        for (size_t i = 0; i < n; i++) {                                     \
            int a = f->pixels[i], b = g->pixels[i];                          \
            r->pixels[i] = (unsigned char)(EXPR);                            \
        }                                                                    \
        return r;                                                            \
    }

OPERATION_BINAIRE(image_et,                 a & b)
OPERATION_BINAIRE(image_ou,                 a | b)
OPERATION_BINAIRE(image_xor,                a ^ b)
OPERATION_BINAIRE(image_addition,           (a + b > 255) ? 255 : a + b)   /* R = Min(f+g ; 255) */
OPERATION_BINAIRE(image_soustraction,       (a - b < 0) ? 0 : a - b)       /* S = Max(f-g ; 0)   */
OPERATION_BINAIRE(image_difference_absolue, abs(a - b))

ImageGris *image_non(const ImageGris *f) { return negatif(f); }

ImageGris *image_multiplication(const ImageGris *f, double ratio)
{
    unsigned char lut[256];
    for (int i = 0; i < 256; i++) lut[i] = sature(i * ratio);  /* S = Min(f*ratio ; 255) */
    return appliquer_lut(f, lut);
}

ImageGris *image_melange(const ImageGris *f, const ImageGris *g, double a)
{
    size_t n = (size_t)f->largeur * f->hauteur;
    ImageGris *r = image_gris_creer(f->largeur, f->hauteur);
    for (size_t i = 0; i < n; i++) r->pixels[i] = sature(a * f->pixels[i] + (1 - a) * g->pixels[i]);
    return r;
}

ImageGris *image_moyenne_serie(ImageGris *const *serie, int n)
{
    size_t np = (size_t)serie[0]->largeur * serie[0]->hauteur;
    ImageGris *r = image_gris_creer(serie[0]->largeur, serie[0]->hauteur);
    for (size_t i = 0; i < np; i++) {
        double s = 0;
        for (int k = 0; k < n; k++) s += serie[k]->pixels[i];
        r->pixels[i] = sature(s / n);    /* le bruit (moyenne nulle) s'attenue en 1/sqrt(n) */
    }
    return r;
}

/* ================================================================== */
/*  Interpolation                                                       */
/* ================================================================== */

/* Lecture d'un pixel avec "bord replique" (les coordonnees hors image sont ramenees au bord). */
static int pixel_borne(const ImageGris *img, int x, int y)
{
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= img->largeur) x = img->largeur - 1;
    if (y >= img->hauteur) y = img->hauteur - 1;
    return PIX(img, x, y);
}

ImageGris *zoom_plus_proche_voisin(const ImageGris *img, double facteur)
{
    int L = (int)(img->largeur * facteur), H = (int)(img->hauteur * facteur);
    ImageGris *dst = image_gris_creer(L, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++)
            /* on recopie le pixel source le plus proche : copie des lignes et des colonnes */
            PIX(dst, x, y) = pixel_borne(img, (int)(x / facteur), (int)(y / facteur));
    return dst;
}

ImageGris *zoom_bilineaire(const ImageGris *img, double facteur)
{
    int L = (int)(img->largeur * facteur), H = (int)(img->hauteur * facteur);
    ImageGris *dst = image_gris_creer(L, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            /* position (reelle) correspondante dans l'image source */
            double xs = (x + 0.5) / facteur - 0.5, ys = (y + 0.5) / facteur - 0.5;
            int x0 = (int)floor(xs), y0 = (int)floor(ys);
            double a = xs - x0, b = ys - y0;      /* poids dans [0,1[ */
            /* moyenne ponderee des 4 voisins */
            double v = (1 - a) * (1 - b) * pixel_borne(img, x0,     y0)
                     +      a  * (1 - b) * pixel_borne(img, x0 + 1, y0)
                     + (1 - a) *      b  * pixel_borne(img, x0,     y0 + 1)
                     +      a  *      b  * pixel_borne(img, x0 + 1, y0 + 1);
            PIX(dst, x, y) = sature(v);
        }
    return dst;
}

/* Noyau cubique de Keys (a = -0.5) : poids d'un voisin situe a la distance t. */
static double noyau_cubique(double t)
{
    const double a = -0.5;
    t = fabs(t);
    if (t <= 1) return (a + 2) * t * t * t - (a + 3) * t * t + 1;
    if (t < 2)  return a * t * t * t - 5 * a * t * t + 8 * a * t - 4 * a;
    return 0;
}

ImageGris *zoom_bicubique(const ImageGris *img, double facteur)
{
    int L = (int)(img->largeur * facteur), H = (int)(img->hauteur * facteur);
    ImageGris *dst = image_gris_creer(L, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            double xs = (x + 0.5) / facteur - 0.5, ys = (y + 0.5) / facteur - 0.5;
            int x0 = (int)floor(xs), y0 = (int)floor(ys);
            double v = 0;
            for (int j = -1; j <= 2; j++)          /* 4 x 4 = 16 voisins */
                for (int i = -1; i <= 2; i++)
                    v += pixel_borne(img, x0 + i, y0 + j)
                         * noyau_cubique(xs - (x0 + i)) * noyau_cubique(ys - (y0 + j));
            PIX(dst, x, y) = sature(v);
        }
    return dst;
}

/**
 * Valeur x[k] du signal, prolongee aux extremites par les extrapolations du cours :
 *   k = -1    : extrapolation parabolique  x(-1) = 3 x0 - 3 x1 + x2
 *   k = n     : extrapolation lineaire     x(n)  = 2 x(n-1) - x(n-2)
 *   k = n + 1 : extrapolation lineaire a distance 2 (on prolonge la meme droite)
 * Le signal doit contenir au moins 3 echantillons.
 */
static double echantillon_etendu(const double *x, int n, int k)
{
    if (k < 0)      return 3 * x[0] - 3 * x[1] + x[2];
    if (k == n)     return 2 * x[n - 1] - x[n - 2];
    if (k == n + 1) return 3 * x[n - 1] - 2 * x[n - 2];
    return x[k];
}

void interpolation_1d_x2(const double *x, int n, double *y, int methode)
{
    for (int i = 0; i < n; i++) {
        double xm1 = echantillon_etendu(x, n, i - 1);
        double x0  = x[i];
        double x1  = echantillon_etendu(x, n, i + 1);
        double x2  = echantillon_etendu(x, n, i + 2);
        y[2 * i] = x0;                                            /* y(i) = x(i) */
        if (methode == 0)
            y[2 * i + 1] = (x0 + x1) / 2.0;                       /* lineaire    */
        else
            y[2 * i + 1] = (-xm1 + 9 * x0 + 9 * x1 - x2) / 16.0;  /* cubique     */
    }
}
