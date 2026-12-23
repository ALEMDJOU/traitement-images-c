/**
 * @file texture.c
 * @brief Chapitre 9 - Implementation de l'analyse de texture.
 */
#include "texture.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

/* ================================================================== */
/*  Statistiques du premier ordre                                       */
/* ================================================================== */

StatsPremierOrdre stats_premier_ordre(const ImageGris *img, int x0, int y0, int l, int h)
{
    if (l <= 0 || h <= 0) { x0 = 0; y0 = 0; l = img->largeur; h = img->hauteur; }
    double hist[256] = {0}, n = 0;
    for (int y = y0; y < y0 + h && y < img->hauteur; y++)
        for (int x = x0; x < x0 + l && x < img->largeur; x++) { hist[PIX(img, x, y)]++; n++; }

    StatsPremierOrdre s = {0};
    for (int k = 0; k < 256; k++) { hist[k] /= n; s.moyenne += k * hist[k]; }   /* p(k) et moyenne */
    double m2 = 0, m3 = 0, m4 = 0;
    for (int k = 0; k < 256; k++) {
        double d = k - s.moyenne, p = hist[k];
        m2 += d * d * p;                 /* moments centres d'ordre 2, 3, 4 */
        m3 += d * d * d * p;
        m4 += d * d * d * d * p;
        s.energie += p * p;
        if (p > 0) s.entropie -= p * log2(p);
    }
    s.variance = m2;
    double sigma = sqrt(m2);
    s.skewness = sigma > 0 ? m3 / (sigma * sigma * sigma) : 0;
    s.kurtosis = sigma > 0 ? m4 / (m2 * m2) - 3.0 : 0;   /* 0 pour une gaussienne */
    return s;
}

double distance_chi2(const double *h1, const double *h2, int n)
{
    double d = 0;
    for (int k = 0; k < n; k++) {
        double s = h1[k] + h2[k];
        if (s > 0) d += (h1[k] - h2[k]) * (h1[k] - h2[k]) / s;
    }
    return 0.5 * d;
}

/* ================================================================== */
/*  Matrices de co-occurrence                                           */
/* ================================================================== */

/* Vecteur de deplacement (dx,dy) associe a une direction ; y vers le bas, donc
 * 45 degres = vers le haut a droite : (d, -d). */
static void deplacement(int d, int angle, int *dx, int *dy)
{
    switch (angle) {
    case 45:  *dx = d;  *dy = -d; break;
    case 90:  *dx = 0;  *dy = -d; break;
    case 135: *dx = -d; *dy = -d; break;
    default:  *dx = d;  *dy = 0;  break;   /* 0 degre */
    }
}

void cooccurrence_comptes(const ImageGris *img, int Ng, int dx, int dy, long *M)
{
    memset(M, 0, sizeof(long) * Ng * Ng);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            int x2 = x + dx, y2 = y + dy;
            if (x2 < 0 || y2 < 0 || x2 >= img->largeur || y2 >= img->hauteur) continue;
            /* reduction des niveaux : 256 -> Ng (si Ng = 256, aucune reduction) */
            int i = PIX(img, x, y) * Ng / 256, j = PIX(img, x2, y2) * Ng / 256;
            M[i * Ng + j]++;          /* couple (i,j) observe : +1 */
        }
}

Cooccurrence *cooccurrence(const ImageGris *img, int Ng, int distance, int angle, int symetrique)
{
    int dx, dy;
    deplacement(distance, angle, &dx, &dy);
    long *M = malloc(sizeof(long) * Ng * Ng);
    cooccurrence_comptes(img, Ng, dx, dy, M);
    Cooccurrence *c = malloc(sizeof *c);
    c->Ng = Ng;
    c->p = calloc((size_t)Ng * Ng, sizeof(double));
    double total = 0;
    for (int i = 0; i < Ng; i++)
        for (int j = 0; j < Ng; j++) {
            double v = M[i * Ng + j] + (symetrique ? M[j * Ng + i] : 0);
            c->p[i * Ng + j] = v;
            total += v;
        }
    for (int k = 0; k < Ng * Ng; k++) c->p[k] /= total > 0 ? total : 1;   /* normalisation */
    free(M);
    return c;
}

void cooccurrence_liberer(Cooccurrence *c) { if (c) { free(c->p); free(c); } }

ParamsHaralick haralick(const Cooccurrence *c)
{
    ParamsHaralick r = {0};
    int Ng = c->Ng;
    double mi = 0, mj = 0, vi = 0, vj = 0;
    for (int i = 0; i < Ng; i++)
        for (int j = 0; j < Ng; j++) {
            double p = c->p[i * Ng + j];
            mi += i * p;
            mj += j * p;
        }
    for (int i = 0; i < Ng; i++)
        for (int j = 0; j < Ng; j++) {
            double p = c->p[i * Ng + j];
            vi += (i - mi) * (i - mi) * p;
            vj += (j - mj) * (j - mj) * p;
            r.energie    += p * p;                          /* homogeneite globale        */
            r.contraste  += (double)(i - j) * (i - j) * p;  /* inertie : grandes variations */
            if (p > 0) r.entropie -= p * log(p);            /* desordre                    */
            r.mdi        += p / (1.0 + (double)(i - j) * (i - j)); /* homogeneite locale    */
            r.correlation += (i - mi) * (j - mj) * p;
        }
    r.moyenne = mi;
    r.variance = vi;
    r.correlation = (vi > 0 && vj > 0) ? r.correlation / sqrt(vi * vj) : 0;
    return r;
}

/* ================================================================== */
/*  Filtres de Gabor                                                    */
/* ================================================================== */

void noyau_gabor(int taille, double sigma, double theta, double f, double *re, double *im)
{
    int c = taille / 2;
    for (int y = -c; y <= c; y++)
        for (int x = -c; x <= c; x++) {
            double xp = x * cos(theta) + y * sin(theta);           /* axe tourne */
            double g = exp(-(x * x + y * y) / (2 * sigma * sigma)); /* enveloppe gaussienne */
            re[(y + c) * taille + x + c] = g * cos(2 * M_PI * f * xp);  /* pair  (cosinus) */
            im[(y + c) * taille + x + c] = g * sin(2 * M_PI * f * xp);  /* impair (sinus)  */
        }
    /* on retire la moyenne de la partie reelle : reponse nulle sur une zone uniforme */
    double s = 0, sg = 0;
    for (int k = 0; k < taille * taille; k++) s += re[k];
    for (int y = -c; y <= c; y++)
        for (int x = -c; x <= c; x++) sg += exp(-(x * x + y * y) / (2 * sigma * sigma));
    for (int y = -c; y <= c; y++)
        for (int x = -c; x <= c; x++)
            re[(y + c) * taille + x + c] -= s / sg * exp(-(x * x + y * y) / (2 * sigma * sigma));
}

ImageReelle *reponse_gabor(const ImageGris *img, double sigma, double theta, double f)
{
    int taille = 2 * (int)ceil(3 * sigma) + 1, c = taille / 2;
    double *re = malloc(sizeof(double) * taille * taille), *im = malloc(sizeof(double) * taille * taille);
    noyau_gabor(taille, sigma, theta, f, re, im);
    ImageReelle *r = image_reelle_creer(img->largeur, img->hauteur);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            double sr = 0, si = 0;
            for (int j = -c; j <= c; j++)
                for (int i = -c; i <= c; i++) {
                    int xi = x + i, yj = y + j;
                    if (xi < 0) xi = -xi;                           /* bord miroir */
                    if (yj < 0) yj = -yj;
                    if (xi >= img->largeur) xi = 2 * img->largeur - 2 - xi;
                    if (yj >= img->hauteur) yj = 2 * img->hauteur - 2 - yj;
                    double v = PIX(img, xi, yj);
                    sr += v * re[(j + c) * taille + i + c];
                    si += v * im[(j + c) * taille + i + c];
                }
            PIX(r, x, y) = (float)(sr * sr + si * si);   /* norme^2 = reel^2 + imaginaire^2 */
        }
    free(re);
    free(im);
    return r;
}

int caracteristiques_gabor(const ImageGris *img, int n_ech, int n_or, double *v)
{
    int k = 0;
    for (int e = 0; e < n_ech; e++) {
        double f = 0.25 / pow(2.0, e);       /* frequences 0.25, 0.125, ... (cycles/pixel) */
        double sigma = 0.56 / f;              /* largeur de la gaussienne ~ 1 octave de bande */
        for (int o = 0; o < n_or; o++) {
            double theta = M_PI * o / n_or;   /* orientations 0, 45, 90, 135 degres si n_or = 4 */
            ImageReelle *r = reponse_gabor(img, sigma, theta, f);
            size_t n = (size_t)r->largeur * r->hauteur;
            double s = 0, q = 0;
            for (size_t i = 0; i < n; i++) { s += r->pixels[i]; q += (double)r->pixels[i] * r->pixels[i]; }
            double m = s / n;
            v[k++] = m;                                  /* moyenne de |reponse|^2    */
            v[k++] = sqrt(fmax(0, q / n - m * m));       /* ecart-type de |reponse|^2 */
            image_reelle_liberer(r);
        }
    }
    return k;
}

double distance_euclidienne_vecteurs(const double *a, const double *b, int n)
{
    double s = 0;
    for (int i = 0; i < n; i++) s += (a[i] - b[i]) * (a[i] - b[i]);
    return sqrt(s);
}

int classer_plus_proche(const double *v, const double *refs, int n_refs, int dim)
{
    int best = 0;
    double dmin = DBL_MAX;
    for (int r = 0; r < n_refs; r++) {
        double d = distance_euclidienne_vecteurs(v, refs + (size_t)r * dim, dim);
        if (d < dmin) { dmin = d; best = r; }
    }
    return best;
}
