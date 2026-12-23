/**
 * @file contours.c
 * @brief Chapitre 5 - Implementation de la detection de contours et de Hough.
 */
#include "contours.h"
#include "convolution.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/*  Masques de derivation (ecrits en CORRELATION, ligne par ligne)      */
/* ================================================================== */

/* Difference simple : Dx = I(x+1) - I(x) */
static const double DIFF_X[9] = { 0, 0, 0,   0, -1, 1,   0, 0, 0 };
static const double DIFF_Y[9] = { 0, 0, 0,   0, -1, 0,   0, 1, 0 };

/* Roberts (1965) : derivees selon les diagonales (masques 2x2 places dans un 3x3) */
static const double ROBERTS_X[9] = { 0, 0, 0,   0, 1, 0,   0, 0, -1 };
static const double ROBERTS_Y[9] = { 0, 0, 0,   0, 0, 1,   0, -1, 0 };

/* Prewitt = moyenneur [1 1 1] x derivee [-1 0 1] */
static const double PREWITT_X[9] = { -1, 0, 1,   -1, 0, 1,   -1, 0, 1 };
static const double PREWITT_Y[9] = { -1, -1, -1,   0, 0, 0,   1, 1, 1 };

/* Sobel = gaussienne [1 2 1] x derivee [-1 0 1] */
static const double SOBEL_X[9] = { -1, 0, 1,   -2, 0, 2,   -1, 0, 1 };
static const double SOBEL_Y[9] = { -1, -2, -1,   0, 0, 0,   1, 2, 1 };

/* Isotropique (Frei-Chen) : poids sqrt(2) au centre */
#define R2 1.41421356237
static const double ISO_X[9] = { -1, 0, 1,   -R2, 0, R2,   -1, 0, 1 };
static const double ISO_Y[9] = { -1, -R2, -1,   0, 0, 0,   1, R2, 1 };

/**
 * Correlation 3x3 (= convolution avec le noyau retourne). On l'ecrit
 * directement ici pour que le signe des derivees soit intuitif :
 * gx > 0 quand l'intensite augmente vers la droite.
 */
static ImageReelle *correlation3x3(const ImageGris *img, const double m[9])
{
    ImageReelle *r = image_reelle_creer(img->largeur, img->hauteur);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            double s = 0;
            for (int j = -1; j <= 1; j++)
                for (int i = -1; i <= 1; i++) {
                    int xi = x + i, yj = y + j;
                    /* bord replique */
                    if (xi < 0) xi = 0;
                    if (yj < 0) yj = 0;
                    if (xi >= img->largeur) xi = img->largeur - 1;
                    if (yj >= img->hauteur) yj = img->hauteur - 1;
                    s += m[(j + 1) * 3 + (i + 1)] * PIX(img, xi, yj);
                }
            PIX(r, x, y) = (float)s;
        }
    return r;
}

/* ================================================================== */
/*  Gradient                                                            */
/* ================================================================== */

Gradient gradient(const ImageGris *img, TypeGradient type)
{
    const double *mx, *my;
    switch (type) {
    case GRAD_DIFF_SIMPLE: mx = DIFF_X;    my = DIFF_Y;    break;
    case GRAD_ROBERTS:     mx = ROBERTS_X; my = ROBERTS_Y; break;
    case GRAD_PREWITT:     mx = PREWITT_X; my = PREWITT_Y; break;
    case GRAD_ISOTROPIQUE: mx = ISO_X;     my = ISO_Y;     break;
    default:               mx = SOBEL_X;   my = SOBEL_Y;   break;
    }
    Gradient g;
    g.gx = correlation3x3(img, mx);
    g.gy = correlation3x3(img, my);
    g.norme = image_reelle_creer(img->largeur, img->hauteur);
    g.direction = image_reelle_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        double gx = g.gx->pixels[i], gy = g.gy->pixels[i];
        g.norme->pixels[i] = (float)sqrt(gx * gx + gy * gy);   /* |G| */
        g.direction->pixels[i] = (float)atan2(gy, gx);         /* theta = arctan(Gy/Gx) */
    }
    return g;
}

void gradient_liberer(Gradient *g)
{
    image_reelle_liberer(g->gx);
    image_reelle_liberer(g->gy);
    image_reelle_liberer(g->norme);
    image_reelle_liberer(g->direction);
}

ImageReelle *norme_gradient_l1(const Gradient *g)
{
    ImageReelle *r = image_reelle_creer(g->gx->largeur, g->gx->hauteur);
    size_t n = (size_t)r->largeur * r->hauteur;
    for (size_t i = 0; i < n; i++) r->pixels[i] = fabsf(g->gx->pixels[i]) + fabsf(g->gy->pixels[i]);
    return r;
}

ImageGris *seuillage_gradient(const ImageReelle *norme, double seuil)
{
    ImageGris *d = image_gris_creer(norme->largeur, norme->hauteur);
    size_t n = (size_t)norme->largeur * norme->hauteur;
    for (size_t i = 0; i < n; i++) d->pixels[i] = norme->pixels[i] > seuil ? 255 : 0;
    return d;
}

ImageReelle *suppression_non_maxima(const Gradient *g)
{
    int L = g->norme->largeur, H = g->norme->hauteur;
    ImageReelle *r = image_reelle_creer(L, H);
    for (int y = 1; y < H - 1; y++)
        for (int x = 1; x < L - 1; x++) {
            double a = PIX(g->direction, x, y) * 180.0 / M_PI;
            if (a < 0) a += 180;                      /* direction modulo 180 degres */
            int dx, dy;                               /* voisin dans la direction du gradient */
            if (a < 22.5 || a >= 157.5) { dx = 1; dy = 0; }
            else if (a < 67.5)          { dx = 1; dy = 1; }
            else if (a < 112.5)         { dx = 0; dy = 1; }
            else                        { dx = -1; dy = 1; }
            float v = PIX(g->norme, x, y);
            if (v >= PIX(g->norme, x + dx, y + dy) && v >= PIX(g->norme, x - dx, y - dy))
                PIX(r, x, y) = v;                    /* maximum local : on le garde */
        }
    return r;
}

/* ================================================================== */
/*  Laplacien et passages par zero                                      */
/* ================================================================== */

ImageReelle *laplacien(const ImageGris *img, int huit_voisins)
{
    static const double L4[9] = { 0, 1, 0,   1, -4, 1,   0, 1, 0 };
    static const double L8[9] = { 1, 1, 1,   1, -8, 1,   1, 1, 1 };
    return correlation3x3(img, huit_voisins ? L8 : L4);
}

ImageReelle *laplacien_de_gaussienne(const ImageGris *img, double sigma)
{
    /* Tout le calcul se fait en nombres reels : si l'on arrondissait l'image
     * lissee sur 8 bits, le Laplacien (derivee seconde) amplifierait les
     * petites marches d'arrondi et creerait de faux passages par zero. */
    static const double L4[9] = { 0, 1, 0,   1, -4, 1,   0, 1, 0 };
    int taille = (int)(2 * ceil(3 * sigma) + 1);   /* +/- 3 sigma couvre 99.7% de la gaussienne */
    Noyau *gauss = noyau_gaussien(taille, sigma);
    Noyau *lapl = noyau_depuis_tableau(3, 3, L4);
    ImageReelle *reelle = gris_vers_reelle(img);
    ImageReelle *lisse = convolution_reelle(reelle, gauss, BORD_MIROIR);
    ImageReelle *lap = convolution_reelle(lisse, lapl, BORD_MIROIR);   /* noyau symetrique */
    image_reelle_liberer(lisse);
    image_reelle_liberer(reelle);
    noyau_liberer(lapl);
    noyau_liberer(gauss);
    return lap;
}

ImageGris *passages_par_zero(const ImageReelle *lap, double seuil)
{
    ImageGris *d = image_gris_creer(lap->largeur, lap->hauteur);
    for (int y = 0; y < lap->hauteur - 1; y++)
        for (int x = 0; x < lap->largeur - 1; x++) {
            float v = PIX(lap, x, y), vd = PIX(lap, x + 1, y), vb = PIX(lap, x, y + 1);
            /* changement de signe avec le voisin de droite ou du bas, assez fort */
            if ((v * vd < 0 && fabsf(v - vd) > seuil) || (v * vb < 0 && fabsf(v - vb) > seuil))
                PIX(d, x, y) = 255;
        }
    return d;
}

/* ================================================================== */
/*  Canny (simplifie)                                                   */
/* ================================================================== */

ImageGris *canny(const ImageGris *img, double sigma, double seuil_bas, double seuil_haut)
{
    int taille = (int)(2 * ceil(2.5 * sigma) + 1);
    ImageGris *lisse = filtre_gaussien(img, taille, sigma);   /* 1. lissage */
    Gradient g = gradient(lisse, GRAD_SOBEL);                 /* 2. gradient */
    ImageReelle *nm = suppression_non_maxima(&g);             /* 3. affinage */
    int L = img->largeur, H = img->hauteur;
    ImageGris *d = image_gris_creer(L, H);
    /* 4. hysteresis : germes = pixels > seuil haut, propagation tant que > seuil bas */
    int *pile = malloc(sizeof(int) * (size_t)L * H), sommet = 0;
    for (int i = 0; i < L * H; i++)
        if (nm->pixels[i] > seuil_haut) { d->pixels[i] = 255; pile[sommet++] = i; }
    while (sommet > 0) {
        int p = pile[--sommet], x = p % L, y = p / L;
        for (int j = -1; j <= 1; j++)
            for (int i = -1; i <= 1; i++) {
                int xi = x + i, yj = y + j;
                if (xi < 0 || yj < 0 || xi >= L || yj >= H) continue;
                int q = yj * L + xi;
                if (!d->pixels[q] && nm->pixels[q] > seuil_bas) { d->pixels[q] = 255; pile[sommet++] = q; }
            }
    }
    free(pile);
    image_reelle_liberer(nm);
    gradient_liberer(&g);
    image_gris_liberer(lisse);
    return d;
}

/* ================================================================== */
/*  Transformee de Hough                                                */
/* ================================================================== */

Hough *hough_droites(const ImageGris *contours, int n_theta)
{
    Hough *h = malloc(sizeof *h);
    h->n_theta = n_theta;
    /* rho est borne par la diagonale de l'image */
    h->rho_max = sqrt((double)contours->largeur * contours->largeur +
                      (double)contours->hauteur * contours->hauteur);
    h->n_rho = (int)(2 * h->rho_max) + 1;
    h->votes = calloc((size_t)h->n_rho * n_theta, sizeof(int));

    /* tables de cos/sin pre-calculees */
    double *c = malloc(n_theta * sizeof(double)), *s = malloc(n_theta * sizeof(double));
    for (int t = 0; t < n_theta; t++) {
        double th = -M_PI / 2 + M_PI * t / n_theta;     /* theta dans [-90, 90[ */
        c[t] = cos(th);
        s[t] = sin(th);
    }
    /* Chaque pixel de contour VOTE pour toutes les droites qui passent par lui :
     * dans le plan (rho, theta) cela dessine une sinusoide rho = x cos t + y sin t */
    for (int y = 0; y < contours->hauteur; y++)
        for (int x = 0; x < contours->largeur; x++) {
            if (!PIX(contours, x, y)) continue;
            for (int t = 0; t < n_theta; t++) {
                double rho = x * c[t] + y * s[t];
                int r = (int)lround(rho + h->rho_max);
                h->votes[(size_t)r * n_theta + t]++;
            }
        }
    free(c);
    free(s);
    return h;
}

void hough_liberer(Hough *h) { if (h) { free(h->votes); free(h); } }

ImageGris *hough_en_image(const Hough *h)
{
    ImageReelle *r = image_reelle_creer(h->n_theta, h->n_rho);
    for (int i = 0; i < h->n_theta * h->n_rho; i++) r->pixels[i] = (float)log(1.0 + h->votes[i]);
    ImageGris *g = reelle_vers_gris_normalise(r);
    image_reelle_liberer(r);
    return g;
}

int hough_meilleures_droites(const Hough *h, Droite *droites, int max, int votes_min)
{
    int *v = malloc(sizeof(int) * (size_t)h->n_rho * h->n_theta);
    memcpy(v, h->votes, sizeof(int) * (size_t)h->n_rho * h->n_theta);
    int n = 0;
    while (n < max) {
        /* on cherche le pic maximum de l'accumulateur */
        int best = -1, bv = votes_min - 1;
        for (int i = 0; i < h->n_rho * h->n_theta; i++) if (v[i] > bv) { bv = v[i]; best = i; }
        if (best < 0) break;
        int r = best / h->n_theta, t = best % h->n_theta;
        droites[n].rho = r - h->rho_max;
        droites[n].theta = -M_PI / 2 + M_PI * t / h->n_theta;
        droites[n].votes = bv;
        n++;
        /* suppression du voisinage du pic pour ne pas detecter 2 fois la meme droite */
        for (int dr = -5; dr <= 5; dr++)
            for (int dt = -5; dt <= 5; dt++) {
                int rr = r + dr, tt = t + dt;
                /* theta = -90 et theta = +90 decrivent la meme droite avec rho oppose :
                 * quand on "deborde" en theta, on replie et on inverse rho. */
                if (tt < 0 || tt >= h->n_theta) {
                    tt = (tt + h->n_theta) % h->n_theta;
                    rr = h->n_rho - 1 - rr;
                }
                if (rr >= 0 && rr < h->n_rho) v[(size_t)rr * h->n_theta + tt] = 0;
            }
    }
    free(v);
    return n;
}

void dessiner_droite(ImageGris *img, Droite d, unsigned char couleur)
{
    double c = cos(d.theta), s = sin(d.theta);
    if (fabs(s) > fabs(c)) {          /* droite plutot horizontale : on parcourt x */
        for (int x = 0; x < img->largeur; x++) {
            int y = (int)lround((d.rho - x * c) / s);
            if (y >= 0 && y < img->hauteur) PIX(img, x, y) = couleur;
        }
    } else {                          /* droite plutot verticale : on parcourt y */
        for (int y = 0; y < img->hauteur; y++) {
            int x = (int)lround((d.rho - y * s) / c);
            if (x >= 0 && x < img->largeur) PIX(img, x, y) = couleur;
        }
    }
}

int hough_ab(const int *xs, const int *ys, int n, double amin, double amax, int na,
             double bmin, double bmax, int nb, double *a_trouve, double *b_trouve)
{
    int *acc = calloc((size_t)na * nb, sizeof(int));
    for (int k = 0; k < n; k++)               /* chaque point (xi,yi) -> droite b = -xi a + yi */
        for (int ia = 0; ia < na; ia++) {
            double a = amin + (amax - amin) * ia / (na - 1);
            double b = -xs[k] * a + ys[k];
            int ib = (int)lround((b - bmin) / (bmax - bmin) * (nb - 1));
            if (ib >= 0 && ib < nb) acc[ia * nb + ib]++;
        }
    int best = 0;
    for (int i = 1; i < na * nb; i++) if (acc[i] > acc[best]) best = i;
    *a_trouve = amin + (amax - amin) * (best / nb) / (na - 1);
    *b_trouve = bmin + (bmax - bmin) * (best % nb) / (nb - 1);
    int votes = acc[best];
    free(acc);
    return votes;
}
