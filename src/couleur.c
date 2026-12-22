/**
 * @file couleur.c
 * @brief Chapitre 7 - Implementation des espaces couleur et traitements couleur.
 */
#include "couleur.h"
#include "traitement_base.h"

#include <math.h>
#include <stdlib.h>

/* ================================================================== */
/*  Plans RVB et niveaux de gris                                        */
/* ================================================================== */

ImageGris *extraire_plan(const ImageRVB *img, int plan)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) d->pixels[i] = img->pixels[3 * i + plan];
    return d;
}

ImageRVB *composer_rvb(const ImageGris *r, const ImageGris *v, const ImageGris *b)
{
    ImageRVB *d = image_rvb_creer(r->largeur, r->hauteur);
    size_t n = (size_t)r->largeur * r->hauteur;
    for (size_t i = 0; i < n; i++) {
        d->pixels[3 * i]     = r->pixels[i];
        d->pixels[3 * i + 1] = v->pixels[i];
        d->pixels[3 * i + 2] = b->pixels[i];
    }
    return d;
}

ImageGris *rvb_vers_gris_moyenne(const ImageRVB *img)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++)
        d->pixels[i] = (unsigned char)((img->pixels[3*i] + img->pixels[3*i+1] + img->pixels[3*i+2]) / 3);
    return d;
}

ImageGris *rvb_vers_gris_luminance(const ImageRVB *img)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    /* L'oeil est plus sensible au vert, puis au rouge, puis au bleu */
    for (size_t i = 0; i < n; i++)
        d->pixels[i] = sature(0.299 * img->pixels[3*i] + 0.587 * img->pixels[3*i+1] + 0.114 * img->pixels[3*i+2]);
    return d;
}

ImageRVB *gris_vers_rvb(const ImageGris *img)
{
    return composer_rvb(img, img, img);   /* teinte de gris : R = V = B */
}

void rvb_vers_cmj(unsigned char r, unsigned char v, unsigned char b,
                  unsigned char *c, unsigned char *m, unsigned char *j)
{
    *c = (unsigned char)(255 - r);   /* Cyan    = blanc - Rouge */
    *m = (unsigned char)(255 - v);   /* Magenta = blanc - Vert  */
    *j = (unsigned char)(255 - b);   /* Jaune   = blanc - Bleu  */
}

/* ================================================================== */
/*  TSV (HSV)                                                           */
/* ================================================================== */

void rvb_vers_tsv(unsigned char R, unsigned char G, unsigned char B, double *t, double *s, double *val)
{
    double r = R / 255.0, g = G / 255.0, b = B / 255.0;
    double mx = fmax(r, fmax(g, b)), mn = fmin(r, fmin(g, b)), delta = mx - mn;
    *val = mx;                                  /* V = MAX(R,V,B) */
    *s = mx > 0 ? delta / mx : 0;               /* S = 0 : gris ; S = 1 : couleur pure */
    if (delta < 1e-12)       *t = 0;            /* teinte indefinie pour un gris */
    else if (mx == r)        *t = 60 * fmod((g - b) / delta, 6.0);
    else if (mx == g)        *t = 60 * ((b - r) / delta + 2);
    else                     *t = 60 * ((r - g) / delta + 4);
    if (*t < 0) *t += 360;                      /* angle dans [0,360[ */
}

void tsv_vers_rvb(double t, double s, double val, unsigned char *R, unsigned char *G, unsigned char *B)
{
    double c = val * s;                              /* chroma */
    double hp = fmod(t, 360.0) / 60.0;
    double x = c * (1 - fabs(fmod(hp, 2.0) - 1));
    double r = 0, g = 0, b = 0;
    if      (hp < 1) { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else             { r = c; b = x; }
    double m = val - c;
    *R = sature((r + m) * 255);
    *G = sature((g + m) * 255);
    *B = sature((b + m) * 255);
}

/* ================================================================== */
/*  XYZ et Lab                                                          */
/* ================================================================== */

/* Linearisation sRGB (suppression de la correction gamma de l'ecran) */
static double srgb_lineaire(double c)
{
    return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}

void rvb_vers_xyz(unsigned char R, unsigned char G, unsigned char B, double *X, double *Y, double *Z)
{
    double r = srgb_lineaire(R / 255.0), g = srgb_lineaire(G / 255.0), b = srgb_lineaire(B / 255.0);
    /* Matrice sRGB -> XYZ (D65) */
    *X = 0.4124 * r + 0.3576 * g + 0.1805 * b;
    *Y = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    *Z = 0.0193 * r + 0.1192 * g + 0.9505 * b;
}

static double f_lab(double t)
{
    const double e = 216.0 / 24389.0, k = 24389.0 / 27.0;
    return t > e ? cbrt(t) : (k * t + 16) / 116;
}

void rvb_vers_lab(unsigned char R, unsigned char G, unsigned char B, double *L, double *a, double *bb)
{
    double X, Y, Z;
    rvb_vers_xyz(R, G, B, &X, &Y, &Z);
    /* blanc de reference D65 */
    double fx = f_lab(X / 0.95047), fy = f_lab(Y / 1.0), fz = f_lab(Z / 1.08883);
    *L  = 116 * fy - 16;      /* luminance 0 (noir) .. 100 (blanc) */
    *a  = 500 * (fx - fy);    /* vert (-) .. rouge (+) */
    *bb = 200 * (fy - fz);    /* bleu (-) .. jaune (+) */
}

double delta_e(const double l1[3], const double l2[3])
{
    double dl = l1[0] - l2[0], da = l1[1] - l2[1], db = l1[2] - l2[2];
    return sqrt(dl * dl + da * da + db * db);
}

/* ================================================================== */
/*  Histogramme 3D                                                      */
/* ================================================================== */

long *histogramme_3d(const ImageRVB *img, int N)
{
    long *h = calloc((size_t)N * N * N, sizeof(long));
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        /* reduction 256 -> N cases par composante */
        int r = img->pixels[3*i] * N / 256, v = img->pixels[3*i+1] * N / 256, b = img->pixels[3*i+2] * N / 256;
        h[((size_t)r * N + v) * N + b]++;
    }
    return h;
}

/* ================================================================== */
/*  Segmentation et retouches                                           */
/* ================================================================== */

ImageGris *segmentation_teinte(const ImageRVB *img, double tmin, double tmax, double smin)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        double t, s, v;
        rvb_vers_tsv(img->pixels[3*i], img->pixels[3*i+1], img->pixels[3*i+2], &t, &s, &v);
        int dans;
        if (tmin <= tmax) dans = (t >= tmin && t <= tmax);
        else              dans = (t >= tmin || t <= tmax);   /* intervalle qui "passe par 0" */
        d->pixels[i] = (dans && s > smin) ? 1 : 0;           /* independant de V (eclairage) */
    }
    return d;
}

ImageRVB *modifier_saturation(const ImageRVB *img, double facteur)
{
    ImageRVB *d = image_rvb_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        double t, s, v;
        rvb_vers_tsv(img->pixels[3*i], img->pixels[3*i+1], img->pixels[3*i+2], &t, &s, &v);
        s = fmin(1.0, s * facteur);
        tsv_vers_rvb(t, s, v, &d->pixels[3*i], &d->pixels[3*i+1], &d->pixels[3*i+2]);
    }
    return d;
}

ImageRVB *egalisation_couleur_v(const ImageRVB *img)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    ImageGris *V = image_gris_creer(img->largeur, img->hauteur);
    double *T = malloc(n * sizeof(double)), *S = malloc(n * sizeof(double));
    for (size_t i = 0; i < n; i++) {
        double v;
        rvb_vers_tsv(img->pixels[3*i], img->pixels[3*i+1], img->pixels[3*i+2], &T[i], &S[i], &v);
        V->pixels[i] = sature(v * 255);
    }
    ImageGris *Ve = egalisation_histogramme(V);      /* on n'egalise que la valeur */
    ImageRVB *d = image_rvb_creer(img->largeur, img->hauteur);
    for (size_t i = 0; i < n; i++)
        tsv_vers_rvb(T[i], S[i], Ve->pixels[i] / 255.0, &d->pixels[3*i], &d->pixels[3*i+1], &d->pixels[3*i+2]);
    image_gris_liberer(V);
    image_gris_liberer(Ve);
    free(T);
    free(S);
    return d;
}

ImageGris *seuillage_couleur_vote(const ImageRVB *img, const int seuils[3], int nb_min)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        int votes = 0;
        for (int c = 0; c < 3; c++) votes += img->pixels[3*i + c] > seuils[c];
        d->pixels[i] = votes >= nb_min ? 1 : 0;   /* ex. "2 sur 3" */
    }
    return d;
}
