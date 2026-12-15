/**
 * @file fichiers.c
 * @brief Lecture / ecriture PNG, JPEG, BMP... via stb_image et stb_image_write.
 */
#include "fichiers.h"
#include "stb_image.h"          /* declarations seulement : l'implementation est dans stb_impl.c */
#include "stb_image_write.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>             /* _mkdir */
#endif

/* Qualite des fichiers JPEG ecrits (1..100). */
#define QUALITE_JPEG 92

/* ================================================================== */
/*  Outils internes                                                     */
/* ================================================================== */

/** Extension du fichier en minuscules (sans le point), copiee dans `ext`. */
static void extension(const char *chemin, char *ext, size_t taille)
{
    const char *point = strrchr(chemin, '.');
    ext[0] = '\0';
    if (!point) return;
    size_t i = 0;
    for (point++; *point && i + 1 < taille; point++, i++)
        ext[i] = (char)tolower((unsigned char)*point);
    ext[i] = '\0';
}

/**
 * Ecriture commune : `donnees` contient `canaux` octets par pixel (1 = gris, 3 = RVB).
 * Les formats PGM/PPM sont ecrits par nos propres fonctions (chapitre 1).
 */
static int sauver(const char *chemin, int l, int h, int canaux, const unsigned char *donnees)
{
    char ext[8];
    extension(chemin, ext, sizeof ext);
    int ok = 0;
    if (!strcmp(ext, "png"))
        ok = stbi_write_png(chemin, l, h, canaux, donnees, l * canaux);
    else if (!strcmp(ext, "jpg") || !strcmp(ext, "jpeg"))
        ok = stbi_write_jpg(chemin, l, h, canaux, donnees, QUALITE_JPEG);
    else if (!strcmp(ext, "bmp"))
        ok = stbi_write_bmp(chemin, l, h, canaux, donnees);
    else if (!strcmp(ext, "tga"))
        ok = stbi_write_tga(chemin, l, h, canaux, donnees);
    else {
        fprintf(stderr, "image_sauver: extension non geree pour %s\n", chemin);
        return -1;
    }
    if (!ok) fprintf(stderr, "image_sauver: echec de l'ecriture de %s\n", chemin);
    return ok ? 0 : -1;
}

/* ================================================================== */
/*  Lecture                                                             */
/* ================================================================== */

ImageGris *image_charger_gris(const char *chemin)
{
    int l, h, n;
    /* 1 canal demande : stb convertit lui-meme la couleur en luminance */
    unsigned char *donnees = stbi_load(chemin, &l, &h, &n, 1);
    if (!donnees) {
        fprintf(stderr, "image_charger_gris: %s : %s\n", chemin, stbi_failure_reason());
        return NULL;
    }
    ImageGris *img = image_gris_creer(l, h);
    if (img) memcpy(img->pixels, donnees, (size_t)l * h);
    stbi_image_free(donnees);
    return img;
}

ImageRVB *image_charger_rvb(const char *chemin)
{
    int l, h, n;
    unsigned char *donnees = stbi_load(chemin, &l, &h, &n, 3);   /* 3 canaux : R, V, B */
    if (!donnees) {
        fprintf(stderr, "image_charger_rvb: %s : %s\n", chemin, stbi_failure_reason());
        return NULL;
    }
    ImageRVB *img = image_rvb_creer(l, h);
    if (img) memcpy(img->pixels, donnees, (size_t)l * h * 3);
    stbi_image_free(donnees);
    return img;
}

/* ================================================================== */
/*  Ecriture                                                            */
/* ================================================================== */

int image_sauver_gris(const char *chemin, const ImageGris *img)
{
    char ext[8];
    extension(chemin, ext, sizeof ext);
    if (!strcmp(ext, "pgm")) return pgm_ecrire(chemin, img);
    return sauver(chemin, img->largeur, img->hauteur, 1, img->pixels);
}

int image_sauver_rvb(const char *chemin, const ImageRVB *img)
{
    char ext[8];
    extension(chemin, ext, sizeof ext);
    if (!strcmp(ext, "ppm")) return ppm_ecrire(chemin, img);
    return sauver(chemin, img->largeur, img->hauteur, 3, img->pixels);
}

/* ================================================================== */
/*  Reduction de taille                                                 */
/* ================================================================== */

/**
 * Reduction generique par moyenne de blocs : chaque pixel de sortie est la
 * moyenne du bloc correspondant de l'image source (filtre passe-bas + sous-
 * echantillonnage : on evite ainsi le repliement / aliasing du chapitre 1).
 */
static unsigned char *reduire(const unsigned char *src, int l, int h, int canaux,
                              int cote_max, int *nl, int *nh)
{
    int cote = l > h ? l : h;
    double f = cote > cote_max ? (double)cote / cote_max : 1.0;
    *nl = (int)(l / f);
    *nh = (int)(h / f);
    if (*nl < 1) *nl = 1;
    if (*nh < 1) *nh = 1;
    unsigned char *dst = malloc((size_t)*nl * *nh * canaux);
    if (!dst) return NULL;
    for (int y = 0; y < *nh; y++)
        for (int x = 0; x < *nl; x++) {
            int x0 = (int)(x * f), x1 = (int)((x + 1) * f), y0 = (int)(y * f), y1 = (int)((y + 1) * f);
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            if (x1 > l) x1 = l;
            if (y1 > h) y1 = h;
            for (int c = 0; c < canaux; c++) {
                double s = 0;
                for (int j = y0; j < y1; j++)
                    for (int i = x0; i < x1; i++) s += src[((size_t)j * l + i) * canaux + c];
                dst[((size_t)y * *nl + x) * canaux + c] = sature(s / ((x1 - x0) * (y1 - y0)));
            }
        }
    return dst;
}

ImageGris *image_reduire_gris(const ImageGris *img, int cote_max)
{
    int nl, nh;
    unsigned char *p = reduire(img->pixels, img->largeur, img->hauteur, 1, cote_max, &nl, &nh);
    if (!p) return NULL;
    ImageGris *r = image_gris_creer(nl, nh);
    if (r) memcpy(r->pixels, p, (size_t)nl * nh);
    free(p);
    return r;
}

ImageRVB *image_reduire_rvb(const ImageRVB *img, int cote_max)
{
    int nl, nh;
    unsigned char *p = reduire(img->pixels, img->largeur, img->hauteur, 3, cote_max, &nl, &nh);
    if (!p) return NULL;
    ImageRVB *r = image_rvb_creer(nl, nh);
    if (r) memcpy(r->pixels, p, (size_t)nl * nh * 3);
    free(p);
    return r;
}

/* ================================================================== */
/*  Dossiers                                                            */
/* ================================================================== */

int dossier_creer(const char *chemin)
{
#ifdef _WIN32
    int r = _mkdir(chemin);
#else
    int r = mkdir(chemin, 0755);
#endif
    if (r == 0 || errno == EEXIST) return 0;
    fprintf(stderr, "dossier_creer: impossible de creer %s\n", chemin);
    return -1;
}
