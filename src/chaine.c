/**
 * @file chaine.c
 * @brief Chapitre 10 - Chaine complete et generateurs d'images de test.
 */
#include "chaine.h"
#include "traitement_base.h"
#include "convolution.h"
#include "segmentation.h"
#include "binaire.h"
#include "alea.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================================================================== */
/*  Chaine complete                                                     */
/* ================================================================== */

ResultatChaine chaine_complete(const ImageGris *img, int objets_clairs, long aire_min, void *rapport)
{
    FILE *out = (FILE *)rapport;
    ResultatChaine r;
    memset(&r, 0, sizeof r);

    /* 2. Pre-traitement : median 3x3 (bruit impulsionnel) puis etirement de la dynamique */
    ImageGris *med = filtre_median(img, 3);
    r.pretraitee = etirement_lineaire(med);
    image_gris_liberer(med);

    /* 3. Segmentation : seuil automatique d'Otsu */
    r.seuil = seuil_otsu(r.pretraitee);
    r.segmentee = seuillage(r.pretraitee, r.seuil);
    if (!objets_clairs) {                    /* objets sombres : on inverse le masque */
        size_t n = (size_t)img->largeur * img->hauteur;
        for (size_t i = 0; i < n; i++) r.segmentee->pixels[i] = !r.segmentee->pixels[i];
    }

    /* 4. Post-traitement : ouverture (retire les points isoles), fermeture
     *    (bouche les petits trous), suppression des petites composantes */
    ElementStructurant *es = es_croix();
    ImageGris *ouv = ouverture(r.segmentee, es);
    ImageGris *fer = fermeture(ouv, es);
    r.nettoyee = supprimer_petites_composantes(fer, aire_min, 8);
    image_gris_liberer(ouv);
    image_gris_liberer(fer);
    es_liberer(es);

    /* 5. Analyse : etiquetage + mesures */
    r.etiquettes = image_entiere_creer(img->largeur, img->hauteur);
    r.nb_objets = etiquetage_union_find(r.nettoyee, 8, r.etiquettes);
    if (out) {
        Composante *c = malloc(sizeof(Composante) * (r.nb_objets + 1));
        composantes_mesurer(r.etiquettes, r.nb_objets, c);
        fprintf(out, "Seuil d'Otsu = %d ; %d objet(s) detecte(s)\n", r.seuil, r.nb_objets);
        for (int i = 1; i <= r.nb_objets; i++)
            fprintf(out, "  objet %2d : aire = %6ld px, centre = (%.1f, %.1f), boite = [%d,%d]-[%d,%d]\n",
                    i, c[i].aire, c[i].cx, c[i].cy, c[i].xmin, c[i].ymin, c[i].xmax, c[i].ymax);
        free(c);
    }
    return r;
}

void chaine_liberer(ResultatChaine *r)
{
    image_gris_liberer(r->pretraitee);
    image_gris_liberer(r->segmentee);
    image_gris_liberer(r->nettoyee);
    image_entiere_liberer(r->etiquettes);
}

/* ================================================================== */
/*  Generateurs                                                         */
/* ================================================================== */


ImageGris *generer_formes(int l, int h, double bruit, unsigned graine)
{
    Alea g;
    alea_init(&g, graine);
    ImageGris *img = image_gris_creer(l, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++) {
            double v = 40 + 30.0 * x / l;                                  /* fond degrade sombre */
            if (x > l / 8 && x < 3 * l / 8 && y > h / 8 && y < 3 * h / 8) v = 200;   /* carre */
            double dx = x - 0.7 * l, dy = y - 0.3 * h;
            if (dx * dx + dy * dy < (0.12 * l) * (0.12 * l)) v = 170;      /* disque */
            if (x > l / 5 && x < 4 * l / 5 && y > 0.65 * h && y < 0.8 * h) v = 230;  /* barre */
            v += bruit * alea_gauss(&g);                                         /* bruit gaussien */
            PIX(img, x, y) = sature(v);
        }
    return img;
}

ImageGris *generer_bimodale(int l, int h, int m1, int m2, double sigma, unsigned graine)
{
    Alea g;
    alea_init(&g, graine);
    ImageGris *img = image_gris_creer(l, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++) {
            double dx = x - l / 2.0, dy = y - h / 2.0;
            int objet = dx * dx + dy * dy < (0.3 * l) * (0.3 * l);
            PIX(img, x, y) = sature((objet ? m2 : m1) + sigma * alea_gauss(&g));
        }
    return img;
}

ImageGris *generer_sinus(int l, int h, double periode, double angle)
{
    ImageGris *img = image_gris_creer(l, h);
    double a = angle * M_PI / 180;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++)
            PIX(img, x, y) = sature(127.5 + 127.5 * sin(2 * M_PI * (x * cos(a) + y * sin(a)) / periode));
    return img;
}

ImageGris *generer_damier(int l, int h, int c)
{
    ImageGris *img = image_gris_creer(l, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++) PIX(img, x, y) = ((x / c + y / c) % 2) ? 255 : 0;
    return img;
}

ImageGris *generer_eclairage_non_uniforme(int l, int h)
{
    ImageGris *img = image_gris_creer(l, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++) {
            double ecl = 0.25 + 0.75 * x / l;                /* eclairage : sombre a gauche */
            int objet = ((x / 16) % 2 == 0) && ((y / 16) % 2 == 0) && (x % 16 > 3) && (y % 16 > 3);
            PIX(img, x, y) = sature((objet ? 200 : 90) * ecl);
        }
    return img;
}

ImageRVB *generer_couleur(int l, int h)
{
    ImageRVB *img = image_rvb_creer(l, h);
    const unsigned char coul[4][3] = { { 220, 30, 30 }, { 30, 200, 40 }, { 40, 60, 220 }, { 230, 220, 40 } };
    const double cx[4] = { 0.25, 0.75, 0.25, 0.75 }, cy[4] = { 0.25, 0.25, 0.75, 0.75 };
    for (int y = 0; y < h; y++)
        for (int x = 0; x < l; x++) {
            unsigned char c[3] = { 128, 128, 128 };
            for (int k = 0; k < 4; k++) {
                double dx = x - cx[k] * l, dy = y - cy[k] * h;
                if (dx * dx + dy * dy < (0.18 * l) * (0.18 * l)) memcpy(c, coul[k], 3);
            }
            for (int j = 0; j < 3; j++) PIXC(img, x, y, j) = c[j];
        }
    return img;
}

ImageGris *generer_droites(int l, int h)
{
    ImageGris *img = image_gris_creer(l, h);
    for (int x = 0; x < l; x++) {
        int y1 = h / 4 + x / 3;                     /* droite oblique */
        if (y1 < h) PIX(img, x, y1) = 255;
        PIX(img, x, 3 * h / 4) = 255;               /* droite horizontale */
    }
    for (int y = 0; y < h; y++) PIX(img, l / 3, y) = 255;   /* droite verticale */
    return img;
}

ImageGris *generer_peu_contrastee(int l, int h, int lo, int hi)
{
    ImageGris *f = generer_formes(l, h, 5, 7);
    ImageGris *img = image_gris_creer(l, h);
    for (int i = 0; i < l * h; i++) img->pixels[i] = (unsigned char)(lo + (hi - lo) * f->pixels[i] / 255);
    image_gris_liberer(f);
    return img;
}
