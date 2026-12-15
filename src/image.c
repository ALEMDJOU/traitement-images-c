/**
 * @file image.c
 * @brief Chapitre 1 - Implementation des structures d'images, des E/S PGM/PPM,
 *        de l'echantillonnage, de la quantification et des profils d'intensite.
 */
#include "image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <float.h>

/* ================================================================== */
/*  Creation / destruction                                              */
/* ================================================================== */

ImageGris *image_gris_creer(int largeur, int hauteur)
{
    ImageGris *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    /* calloc : tous les pixels sont initialises a 0 (noir) */
    img->pixels = calloc((size_t)largeur * hauteur, 1);
    if (!img->pixels) { free(img); return NULL; }
    return img;
}

ImageRVB *image_rvb_creer(int largeur, int hauteur)
{
    ImageRVB *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->pixels = calloc((size_t)largeur * hauteur * 3, 1);
    if (!img->pixels) { free(img); return NULL; }
    return img;
}

ImageReelle *image_reelle_creer(int largeur, int hauteur)
{
    ImageReelle *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->pixels = calloc((size_t)largeur * hauteur, sizeof(float));
    if (!img->pixels) { free(img); return NULL; }
    return img;
}

ImageEntiere *image_entiere_creer(int largeur, int hauteur)
{
    ImageEntiere *img = malloc(sizeof *img);
    if (!img) return NULL;
    img->largeur = largeur;
    img->hauteur = hauteur;
    img->pixels = calloc((size_t)largeur * hauteur, sizeof(int));
    if (!img->pixels) { free(img); return NULL; }
    return img;
}

void image_gris_liberer(ImageGris *img)      { if (img) { free(img->pixels); free(img); } }
void image_rvb_liberer(ImageRVB *img)        { if (img) { free(img->pixels); free(img); } }
void image_reelle_liberer(ImageReelle *img)  { if (img) { free(img->pixels); free(img); } }
void image_entiere_liberer(ImageEntiere *img){ if (img) { free(img->pixels); free(img); } }

ImageGris *image_gris_copier(const ImageGris *src)
{
    ImageGris *dst = image_gris_creer(src->largeur, src->hauteur);
    if (dst) memcpy(dst->pixels, src->pixels, (size_t)src->largeur * src->hauteur);
    return dst;
}

ImageRVB *image_rvb_copier(const ImageRVB *src)
{
    ImageRVB *dst = image_rvb_creer(src->largeur, src->hauteur);
    if (dst) memcpy(dst->pixels, src->pixels, (size_t)src->largeur * src->hauteur * 3);
    return dst;
}

ImageGris *image_gris_extraire(const ImageGris *src, int x0, int y0, int largeur, int hauteur)
{
    ImageGris *dst = image_gris_creer(largeur, hauteur);
    if (!dst) return NULL;
    for (int y = 0; y < hauteur; y++)
        for (int x = 0; x < largeur; x++) {
            int xs = x0 + x, ys = y0 + y;
            if (xs >= 0 && ys >= 0 && xs < src->largeur && ys < src->hauteur)
                PIX(dst, x, y) = PIX(src, xs, ys);   /* sinon reste a 0 (calloc) */
        }
    return dst;
}

/* ================================================================== */
/*  Lecture d'entete PNM (commun a PGM et PPM)                          */
/* ================================================================== */

/**
 * Lit le prochain entier de l'entete en sautant les espaces et les
 * commentaires (lignes commencant par '#').
 */
static int pnm_lire_entier(FILE *f, int *val)
{
    int c;
    for (;;) {
        c = fgetc(f);
        if (c == EOF) return 0;
        if (c == '#') {                 /* commentaire : on saute jusqu'a la fin de ligne */
            while (c != '\n' && c != EOF) c = fgetc(f);
        } else if (!isspace(c)) {
            break;
        }
    }
    ungetc(c, f);
    return fscanf(f, "%d", val) == 1;
}

/**
 * Lit l'entete "Px largeur hauteur maxval" et retourne le numero du format
 * (2,3,5,6) ou 0 en cas d'erreur.
 */
static int pnm_lire_entete(FILE *f, int *l, int *h, int *maxval)
{
    char magique[3] = {0};
    if (fread(magique, 1, 2, f) != 2 || magique[0] != 'P') return 0;
    int type = magique[1] - '0';
    if (!pnm_lire_entier(f, l) || !pnm_lire_entier(f, h) || !pnm_lire_entier(f, maxval))
        return 0;
    if (*l <= 0 || *h <= 0 || *maxval <= 0 || *maxval > 255) return 0;
    fgetc(f); /* un seul caractere blanc separe l'entete des donnees binaires */
    return type;
}

/* ================================================================== */
/*  PGM                                                                 */
/* ================================================================== */

ImageGris *pgm_lire(const char *chemin)
{
    FILE *f = fopen(chemin, "rb");
    if (!f) { fprintf(stderr, "pgm_lire: impossible d'ouvrir %s\n", chemin); return NULL; }

    int l, h, maxval;
    int type = pnm_lire_entete(f, &l, &h, &maxval);
    if (type != 2 && type != 5) {
        fprintf(stderr, "pgm_lire: %s n'est pas un PGM (P2/P5) valide\n", chemin);
        fclose(f);
        return NULL;
    }

    ImageGris *img = image_gris_creer(l, h);
    size_t n = (size_t)l * h;
    if (type == 5) {                     /* binaire : 1 octet par pixel */
        if (fread(img->pixels, 1, n, f) != n) {
            fprintf(stderr, "pgm_lire: donnees tronquees\n");
        }
    } else {                             /* texte : entiers separes par des blancs */
        for (size_t i = 0; i < n; i++) {
            int v = 0;
            pnm_lire_entier(f, &v);
            img->pixels[i] = (unsigned char)v;
        }
    }
    /* Remise a l'echelle si maxval != 255 */
    if (maxval != 255)
        for (size_t i = 0; i < n; i++)
            img->pixels[i] = (unsigned char)(img->pixels[i] * 255 / maxval);

    fclose(f);
    return img;
}

int pgm_ecrire(const char *chemin, const ImageGris *img)
{
    FILE *f = fopen(chemin, "wb");
    if (!f) { fprintf(stderr, "pgm_ecrire: impossible de creer %s\n", chemin); return -1; }
    fprintf(f, "P5\n# Cree par Code_C (cours de traitement d'images)\n%d %d\n255\n",
            img->largeur, img->hauteur);
    fwrite(img->pixels, 1, (size_t)img->largeur * img->hauteur, f);
    fclose(f);
    return 0;
}

/* ================================================================== */
/*  PPM                                                                 */
/* ================================================================== */

ImageRVB *ppm_lire(const char *chemin)
{
    FILE *f = fopen(chemin, "rb");
    if (!f) { fprintf(stderr, "ppm_lire: impossible d'ouvrir %s\n", chemin); return NULL; }

    int l, h, maxval;
    int type = pnm_lire_entete(f, &l, &h, &maxval);
    if (type != 3 && type != 6) {
        fprintf(stderr, "ppm_lire: %s n'est pas un PPM (P3/P6) valide\n", chemin);
        fclose(f);
        return NULL;
    }
    ImageRVB *img = image_rvb_creer(l, h);
    size_t n = (size_t)l * h * 3;
    if (type == 6) {
        if (fread(img->pixels, 1, n, f) != n) fprintf(stderr, "ppm_lire: donnees tronquees\n");
    } else {
        for (size_t i = 0; i < n; i++) {
            int v = 0;
            pnm_lire_entier(f, &v);
            img->pixels[i] = (unsigned char)v;
        }
    }
    if (maxval != 255)
        for (size_t i = 0; i < n; i++)
            img->pixels[i] = (unsigned char)(img->pixels[i] * 255 / maxval);
    fclose(f);
    return img;
}

int ppm_ecrire(const char *chemin, const ImageRVB *img)
{
    FILE *f = fopen(chemin, "wb");
    if (!f) { fprintf(stderr, "ppm_ecrire: impossible de creer %s\n", chemin); return -1; }
    fprintf(f, "P6\n%d %d\n255\n", img->largeur, img->hauteur);
    fwrite(img->pixels, 1, (size_t)img->largeur * img->hauteur * 3, f);
    fclose(f);
    return 0;
}

/* ================================================================== */
/*  Conversions                                                         */
/* ================================================================== */

ImageGris *reelle_vers_gris_normalise(const ImageReelle *src)
{
    size_t n = (size_t)src->largeur * src->hauteur;
    float mn = FLT_MAX, mx = -FLT_MAX;
    for (size_t i = 0; i < n; i++) {           /* recherche de la dynamique [min,max] */
        if (src->pixels[i] < mn) mn = src->pixels[i];
        if (src->pixels[i] > mx) mx = src->pixels[i];
    }
    ImageGris *dst = image_gris_creer(src->largeur, src->hauteur);
    float etendue = (mx - mn) > 1e-12f ? (mx - mn) : 1.0f;
    for (size_t i = 0; i < n; i++)              /* transformation lineaire -> [0,255] */
        dst->pixels[i] = sature(255.0 * (src->pixels[i] - mn) / etendue);
    return dst;
}

ImageGris *reelle_vers_gris_sature(const ImageReelle *src, int valeur_absolue)
{
    size_t n = (size_t)src->largeur * src->hauteur;
    ImageGris *dst = image_gris_creer(src->largeur, src->hauteur);
    for (size_t i = 0; i < n; i++) {
        float v = src->pixels[i];
        if (valeur_absolue && v < 0) v = -v;
        dst->pixels[i] = sature(v);
    }
    return dst;
}

ImageReelle *gris_vers_reelle(const ImageGris *src)
{
    size_t n = (size_t)src->largeur * src->hauteur;
    ImageReelle *dst = image_reelle_creer(src->largeur, src->hauteur);
    for (size_t i = 0; i < n; i++) dst->pixels[i] = (float)src->pixels[i];
    return dst;
}

ImageGris *binaire_vers_affichage(const ImageGris *bin)
{
    size_t n = (size_t)bin->largeur * bin->hauteur;
    ImageGris *dst = image_gris_creer(bin->largeur, bin->hauteur);
    for (size_t i = 0; i < n; i++) dst->pixels[i] = bin->pixels[i] ? 255 : 0;
    return dst;
}

ImageGris *affichage_vers_binaire(const ImageGris *img)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    ImageGris *dst = image_gris_creer(img->largeur, img->hauteur);
    for (size_t i = 0; i < n; i++) dst->pixels[i] = img->pixels[i] >= 128 ? 1 : 0;
    return dst;
}

/* ================================================================== */
/*  Echantillonnage et quantification                                   */
/* ================================================================== */

ImageGris *echantillonner(const ImageGris *src, int pas)
{
    if (pas < 1) pas = 1;
    ImageGris *dst = image_gris_creer(src->largeur, src->hauteur);
    for (int y = 0; y < src->hauteur; y++)
        for (int x = 0; x < src->largeur; x++) {
            /* coin superieur gauche du "gros pixel" contenant (x,y) */
            int xs = (x / pas) * pas;
            int ys = (y / pas) * pas;
            PIX(dst, x, y) = PIX(src, xs, ys);
        }
    return dst;
}

ImageGris *quantifier(const ImageGris *src, int k)
{
    if (k < 1) k = 1;
    if (k > 8) k = 8;
    int L = 1 << k;            /* nombre de niveaux : L = 2^k */
    int pas = 256 / L;         /* largeur d'un intervalle de quantification */
    size_t n = (size_t)src->largeur * src->hauteur;
    ImageGris *dst = image_gris_creer(src->largeur, src->hauteur);
    for (size_t i = 0; i < n; i++) {
        int niveau = src->pixels[i] / pas;              /* indice du niveau 0..L-1 */
        /* on reaffiche le niveau sur [0,255] pour pouvoir le visualiser */
        dst->pixels[i] = (L > 1) ? (unsigned char)(niveau * 255 / (L - 1)) : 0;
    }
    return dst;
}

long taille_en_bits(int M, int N, int K)
{
    return (long)M * N * K;    /* b = M x N x K */
}

/* ================================================================== */
/*  Profils d'intensite                                                 */
/* ================================================================== */

int profil_ligne(const ImageGris *img, int y, int *profil)
{
    if (y < 0 || y >= img->hauteur) return 0;
    for (int x = 0; x < img->largeur; x++) profil[x] = PIX(img, x, y);
    return img->largeur;
}

int profil_segment(const ImageGris *img, int x0, int y0, int x1, int y1, int *profil, int max)
{
    /* Algorithme de Bresenham : parcourt les pixels du segment discret */
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, n = 0;
    for (;;) {
        if (n >= max) break;
        if (x0 >= 0 && x0 < img->largeur && y0 >= 0 && y0 < img->hauteur)
            profil[n++] = PIX(img, x0, y0);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
    return n;
}
