/**
 * @file fourier.c
 * @brief Chapitre 4 - FFT 1D/2D (Cooley-Tukey radix 2) et filtres frequentiels.
 *
 * Transformation GLOBALE : chaque coefficient F(u,v) depend de TOUS les pixels.
 */
#include "fourier.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

ImageComplexe *image_complexe_creer(int largeur, int hauteur)
{
    ImageComplexe *c = malloc(sizeof *c);
    c->largeur = largeur;
    c->hauteur = hauteur;
    c->pixels = calloc((size_t)largeur * hauteur, sizeof(Complexe));
    return c;
}

void image_complexe_liberer(ImageComplexe *img) { if (img) { free(img->pixels); free(img); } }

int puissance2_superieure(int n)
{
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

/* ================================================================== */
/*  FFT 1D                                                              */
/* ================================================================== */

void fft_1d(Complexe *x, int n, int sens)
{
    /* 1) Permutation "bit-reversal" : on range les echantillons dans l'ordre
     *    des indices dont les bits sont inverses (ex. n=8 : 1=001 <-> 4=100). */
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { Complexe t = x[i]; x[i] = x[j]; x[j] = t; }
    }
    /* 2) Papillons : on combine des TF de taille 2, 4, 8, ..., n.
     *    X[k]       = E[k] + W^k O[k]
     *    X[k + n/2] = E[k] - W^k O[k]     avec W = exp(sens * 2 i pi / taille) */
    for (int taille = 2; taille <= n; taille <<= 1) {
        double angle = sens * 2 * M_PI / taille;
        Complexe w_pas = { cos(angle), sin(angle) };
        for (int debut = 0; debut < n; debut += taille) {
            Complexe w = { 1, 0 };
            for (int k = 0; k < taille / 2; k++) {
                Complexe *a = &x[debut + k], *b = &x[debut + k + taille / 2];
                Complexe t = { w.re * b->re - w.im * b->im, w.re * b->im + w.im * b->re };
                b->re = a->re - t.re;  b->im = a->im - t.im;
                a->re += t.re;         a->im += t.im;
                /* w <- w * w_pas */
                double wr = w.re * w_pas.re - w.im * w_pas.im;
                w.im = w.re * w_pas.im + w.im * w_pas.re;
                w.re = wr;
            }
        }
    }
}

void dft_1d(const Complexe *x, Complexe *X, int n, int sens)
{
    for (int k = 0; k < n; k++) {
        double sr = 0, si = 0;
        for (int t = 0; t < n; t++) {
            double a = sens * 2 * M_PI * k * t / n;
            sr += x[t].re * cos(a) - x[t].im * sin(a);
            si += x[t].re * sin(a) + x[t].im * cos(a);
        }
        X[k].re = sr;
        X[k].im = si;
    }
}

/* ================================================================== */
/*  FFT 2D : FFT 1D sur chaque ligne, puis sur chaque colonne           */
/* ================================================================== */

static void fft_2d_en_place(ImageComplexe *F, int sens)
{
    int L = F->largeur, H = F->hauteur;
    /* lignes */
    for (int y = 0; y < H; y++) fft_1d(&F->pixels[(size_t)y * L], L, sens);
    /* colonnes (copie dans un tampon contigu) */
    Complexe *col = malloc((size_t)H * sizeof(Complexe));
    for (int x = 0; x < L; x++) {
        for (int y = 0; y < H; y++) col[y] = F->pixels[(size_t)y * L + x];
        fft_1d(col, H, sens);
        for (int y = 0; y < H; y++) F->pixels[(size_t)y * L + x] = col[y];
    }
    free(col);
}

ImageComplexe *fft_2d(const ImageGris *img)
{
    /* Pre-traitement : tailles en puissance de 2, on complete avec des zeros */
    int L = puissance2_superieure(img->largeur), H = puissance2_superieure(img->hauteur);
    ImageComplexe *F = image_complexe_creer(L, H);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++)
            F->pixels[(size_t)y * L + x].re = PIX(img, x, y);
    fft_2d_en_place(F, -1);
    return F;
}

ImageReelle *fft_2d_inverse(const ImageComplexe *F, int largeur, int hauteur)
{
    ImageComplexe *G = image_complexe_creer(F->largeur, F->hauteur);
    memcpy(G->pixels, F->pixels, (size_t)F->largeur * F->hauteur * sizeof(Complexe));
    fft_2d_en_place(G, +1);
    double norm = (double)F->largeur * F->hauteur;      /* normalisation 1/(N.M) */
    ImageReelle *r = image_reelle_creer(largeur, hauteur);
    for (int y = 0; y < hauteur; y++)
        for (int x = 0; x < largeur; x++)
            PIX(r, x, y) = (float)(G->pixels[(size_t)y * G->largeur + x].re / norm);
    image_complexe_liberer(G);
    return r;
}

void fft_recentrer(ImageComplexe *F)
{
    /* Echange des quadrants : (x,y) <-> (x + L/2, y + H/2) */
    int L = F->largeur, H = F->hauteur;
    for (int y = 0; y < H / 2; y++)
        for (int x = 0; x < L; x++) {
            int x2 = (x + L / 2) % L, y2 = y + H / 2;
            Complexe t = F->pixels[(size_t)y * L + x];
            F->pixels[(size_t)y * L + x] = F->pixels[(size_t)y2 * L + x2];
            F->pixels[(size_t)y2 * L + x2] = t;
        }
}

ImageReelle *fft_module(const ImageComplexe *F)
{
    ImageReelle *m = image_reelle_creer(F->largeur, F->hauteur);
    size_t n = (size_t)F->largeur * F->hauteur;
    for (size_t i = 0; i < n; i++)
        m->pixels[i] = (float)hypot(F->pixels[i].re, F->pixels[i].im);  /* sqrt(Re^2+Im^2) */
    return m;
}

ImageReelle *fft_phase(const ImageComplexe *F)
{
    ImageReelle *p = image_reelle_creer(F->largeur, F->hauteur);
    size_t n = (size_t)F->largeur * F->hauteur;
    for (size_t i = 0; i < n; i++) p->pixels[i] = (float)atan2(F->pixels[i].im, F->pixels[i].re);
    return p;
}

ImageGris *fft_spectre_affichable(const ImageComplexe *F)
{
    ImageComplexe *G = image_complexe_creer(F->largeur, F->hauteur);
    memcpy(G->pixels, F->pixels, (size_t)F->largeur * F->hauteur * sizeof(Complexe));
    fft_recentrer(G);                                  /* frequence 0 au centre */
    ImageReelle *m = fft_module(G);
    size_t n = (size_t)m->largeur * m->hauteur;
    for (size_t i = 0; i < n; i++) m->pixels[i] = (float)log(1.0 + m->pixels[i]); /* rehaussement */
    ImageGris *s = reelle_vers_gris_normalise(m);
    image_reelle_liberer(m);
    image_complexe_liberer(G);
    return s;
}

/* ================================================================== */
/*  Filtres frequentiels (spectre recentre)                             */
/* ================================================================== */

/* Distance a la frequence nulle (centre du spectre recentre) */
static double distance_centre(const ImageComplexe *F, int x, int y)
{
    double dx = x - F->largeur / 2.0, dy = y - F->hauteur / 2.0;
    return sqrt(dx * dx + dy * dy);
}

/* Multiplie chaque coefficient par H(x,y) : le filtrage frequentiel est une MULTIPLICATION */
static void appliquer_gain(ImageComplexe *F, double (*H)(double D, double p1, int p2), double p1, int p2)
{
    for (int y = 0; y < F->hauteur; y++)
        for (int x = 0; x < F->largeur; x++) {
            double g = H(distance_centre(F, x, y), p1, p2);
            F->pixels[(size_t)y * F->largeur + x].re *= g;
            F->pixels[(size_t)y * F->largeur + x].im *= g;
        }
}

static double H_pb_ideal(double D, double r, int p)  { (void)p; return D <= r ? 1.0 : 0.0; }
static double H_ph_ideal(double D, double r, int g)  { return (D < r && !(g && D < 0.5)) ? 0.0 : 1.0; }
static double H_pb_gauss(double D, double d0, int p) { (void)p; return exp(-D * D / (2 * d0 * d0)); }
static double H_ph_gauss(double D, double d0, int p) { (void)p; return 1.0 - exp(-D * D / (2 * d0 * d0)); }

void filtre_passe_bas_ideal(ImageComplexe *F, double rayon)            { appliquer_gain(F, H_pb_ideal, rayon, 0); }
void filtre_passe_haut_ideal(ImageComplexe *F, double rayon, int gc)   { appliquer_gain(F, H_ph_ideal, rayon, gc); }
void filtre_passe_bas_gaussien(ImageComplexe *F, double d0)            { appliquer_gain(F, H_pb_gauss, d0, 0); }
void filtre_passe_haut_gaussien(ImageComplexe *F, double d0)           { appliquer_gain(F, H_ph_gauss, d0, 0); }

void filtre_butterworth(ImageComplexe *F, double d0, int ordre, int passe_haut)
{
    for (int y = 0; y < F->hauteur; y++)
        for (int x = 0; x < F->largeur; x++) {
            double D = distance_centre(F, x, y);
            double h = 1.0 / (1.0 + pow(D / d0, 2.0 * ordre));
            if (passe_haut) h = 1.0 - h;
            F->pixels[(size_t)y * F->largeur + x].re *= h;
            F->pixels[(size_t)y * F->largeur + x].im *= h;
        }
}

void filtre_notch(ImageComplexe *F, int u, int v, double r)
{
    /* Un bruit periodique produit 2 pics symetriques par rapport au centre : on les supprime */
    int cx = F->largeur / 2, cy = F->hauteur / 2;
    int pts[2][2] = { { u, v }, { 2 * cx - u, 2 * cy - v } };
    for (int p = 0; p < 2; p++)
        for (int y = 0; y < F->hauteur; y++)
            for (int x = 0; x < F->largeur; x++) {
                double dx = x - pts[p][0], dy = y - pts[p][1];
                if (dx * dx + dy * dy <= r * r) {
                    F->pixels[(size_t)y * F->largeur + x].re = 0;
                    F->pixels[(size_t)y * F->largeur + x].im = 0;
                }
            }
}

double energie_dans_rayon(const ImageComplexe *F, double r)
{
    double total = 0, dedans = 0;
    for (int y = 0; y < F->hauteur; y++)
        for (int x = 0; x < F->largeur; x++) {
            const Complexe *c = &F->pixels[(size_t)y * F->largeur + x];
            double e = c->re * c->re + c->im * c->im;   /* energie = |F|^2 */
            total += e;
            if (distance_centre(F, x, y) <= r) dedans += e;
        }
    return total > 0 ? 100.0 * dedans / total : 0;
}

ImageGris *filtrage_frequentiel(const ImageGris *img, int type, double parametre)
{
    ImageComplexe *F = fft_2d(img);                 /* 1) domaine spatial -> frequentiel */
    fft_recentrer(F);                               /* 2) frequence nulle au centre      */
    switch (type) {                                 /* 3) multiplication par le filtre   */
    case 0: filtre_passe_bas_ideal(F, parametre); break;
    case 1: filtre_passe_haut_ideal(F, parametre, 0); break;
    case 2: filtre_passe_bas_gaussien(F, parametre); break;
    default: filtre_passe_haut_gaussien(F, parametre); break;
    }
    fft_recentrer(F);                               /* 4) on remet les quadrants         */
    ImageReelle *r = fft_2d_inverse(F, img->largeur, img->hauteur); /* 5) FFT^-1 */
    /* Passe-haut : valeurs centrees sur 0 -> normalisation pour l'affichage */
    ImageGris *dst = (type == 1 || type == 3) ? reelle_vers_gris_normalise(r)
                                              : reelle_vers_gris_sature(r, 0);
    image_reelle_liberer(r);
    image_complexe_liberer(F);
    return dst;
}

ImageGris *rehaussement_frequentiel(const ImageGris *img, double rayon, double k)
{
    ImageComplexe *F = fft_2d(img);
    fft_recentrer(F);
    filtre_passe_haut_gaussien(F, rayon);
    fft_recentrer(F);
    ImageReelle *ph = fft_2d_inverse(F, img->largeur, img->hauteur);
    ImageGris *dst = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++)   /* image originale + details (hautes frequences) */
        dst->pixels[i] = sature(img->pixels[i] + k * ph->pixels[i]);
    image_reelle_liberer(ph);
    image_complexe_liberer(F);
    return dst;
}
