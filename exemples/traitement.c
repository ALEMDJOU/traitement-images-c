/**
 * @file traitement.c
 * @brief Outil en ligne de commande pour appliquer une fonction du cours a
 *        VOTRE image PGM (niveaux de gris) ou PPM (couleur).
 *
 * Usage : ./traitement <commande> entree.pgm sortie.pgm [parametres]
 * Lancer ./traitement sans argument pour la liste des commandes.
 *
 * Astuce : pour convertir une photo JPEG/PNG en PGM, utiliser par exemple
 *   magick photo.jpg -colorspace gray image.pgm   (ImageMagick)
 * ou GIMP : Fichier > Exporter sous > .pgm
 */
#include "traitement_images.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void aide(void)
{
    puts("Usage : traitement <commande> entree sortie [parametres]\n"
         "  Ch.1 : echantillonner <pas> | quantifier <k_bits>\n"
         "  Ch.2 : histo | etirer | saturer <smin> <smax> | gamma <g> | negatif | egaliser\n"
         "         egaliser_local <taille> | zoom_ppv <f> | zoom_bilineaire <f> | zoom_bicubique <f>\n"
         "  Ch.3 : moyenne <t> | gauss <t> <sigma> | median <t> | min <t> | max <t>\n"
         "         poivre_sel <p> | rehausser <alpha>\n"
         "  Ch.4 : spectre | passe_bas <rayon> | passe_haut <rayon> | pb_gauss <d0> | ph_gauss <d0>\n"
         "  Ch.5 : roberts | prewitt | sobel | sobel_seuil <s> | laplacien | log <sigma> <seuil> | canny <sb> <sh>\n"
         "  Ch.6 : seuil <T> | otsu | adaptatif <bloc> | kmoyennes <k> | division_fusion <s_div> <s_fus>\n"
         "         croissance <x> <y> <seuil>\n"
         "  Ch.7 : (entree PPM) gris | plan <0|1|2> | teinte <tmin> <tmax> <smin>\n"
         "  Ch.8 : (binaire = image seuillee par Otsu) erosion <t> | dilatation <t> | ouverture <t>\n"
         "         fermeture <t> | etiquettes | grad_morpho | distance\n"
         "  Ch.10: chaine <aire_min>");
}

/* Lecture d'un parametre optionnel */
static double P(int argc, char **argv, int i, double defaut) { return argc > i ? atof(argv[i]) : defaut; }

int main(int argc, char **argv)
{
    if (argc < 4) { aide(); return 1; }
    const char *cmd = argv[1], *in = argv[2], *out = argv[3];

    /* ---------- commandes couleur (entree PPM) ---------- */
    if (!strcmp(cmd, "gris") || !strcmp(cmd, "plan") || !strcmp(cmd, "teinte")) {
        ImageRVB *c = image_charger_rvb(in);
        if (!c) return 1;
        ImageGris *r;
        if (!strcmp(cmd, "gris"))      r = rvb_vers_gris_luminance(c);
        else if (!strcmp(cmd, "plan")) r = extraire_plan(c, (int)P(argc, argv, 4, 0));
        else {
            ImageGris *m = segmentation_teinte(c, P(argc, argv, 4, 340), P(argc, argv, 5, 20), P(argc, argv, 6, 0.3));
            r = binaire_vers_affichage(m);
            image_gris_liberer(m);
        }
        image_sauver_gris(out, r);
        image_gris_liberer(r);
        image_rvb_liberer(c);
        return 0;
    }

    ImageGris *img = image_charger_gris(in);
    if (!img) return 1;
    ImageGris *r = NULL;
    ImageGris *bin = NULL;   /* image binaire (Otsu) pour le chapitre 8 */
    int t = (int)P(argc, argv, 4, 3);

    if (!strcmp(cmd, "echantillonner"))       r = echantillonner(img, (int)P(argc, argv, 4, 4));
    else if (!strcmp(cmd, "quantifier"))      r = quantifier(img, (int)P(argc, argv, 4, 2));
    else if (!strcmp(cmd, "histo"))           r = histogramme_en_image(img, 200);
    else if (!strcmp(cmd, "etirer"))          r = etirement_lineaire(img);
    else if (!strcmp(cmd, "saturer"))         r = etirement_sature(img, (int)P(argc, argv, 4, 20), (int)P(argc, argv, 5, 230));
    else if (!strcmp(cmd, "gamma"))           r = correction_gamma(img, P(argc, argv, 4, 2.2));
    else if (!strcmp(cmd, "negatif"))         r = negatif(img);
    else if (!strcmp(cmd, "egaliser"))        r = egalisation_histogramme(img);
    else if (!strcmp(cmd, "egaliser_local"))  r = egalisation_locale(img, (int)P(argc, argv, 4, 7));
    else if (!strcmp(cmd, "zoom_ppv"))        r = zoom_plus_proche_voisin(img, P(argc, argv, 4, 2));
    else if (!strcmp(cmd, "zoom_bilineaire")) r = zoom_bilineaire(img, P(argc, argv, 4, 2));
    else if (!strcmp(cmd, "zoom_bicubique"))  r = zoom_bicubique(img, P(argc, argv, 4, 2));
    else if (!strcmp(cmd, "moyenne"))         r = filtre_moyenneur(img, t);
    else if (!strcmp(cmd, "gauss"))           r = filtre_gaussien(img, t, P(argc, argv, 5, 1.0));
    else if (!strcmp(cmd, "median"))          r = filtre_median(img, t);
    else if (!strcmp(cmd, "min"))             r = filtre_min(img, t);
    else if (!strcmp(cmd, "max"))             r = filtre_max(img, t);
    else if (!strcmp(cmd, "poivre_sel"))      r = bruit_poivre_sel(img, P(argc, argv, 4, 0.05), 1);
    else if (!strcmp(cmd, "rehausser"))       r = filtre_rehaussement(img, P(argc, argv, 4, 1.0));
    else if (!strcmp(cmd, "spectre"))         { ImageComplexe *F = fft_2d(img); r = fft_spectre_affichable(F); image_complexe_liberer(F); }
    else if (!strcmp(cmd, "passe_bas"))       r = filtrage_frequentiel(img, 0, P(argc, argv, 4, 30));
    else if (!strcmp(cmd, "passe_haut"))      r = filtrage_frequentiel(img, 1, P(argc, argv, 4, 10));
    else if (!strcmp(cmd, "pb_gauss"))        r = filtrage_frequentiel(img, 2, P(argc, argv, 4, 20));
    else if (!strcmp(cmd, "ph_gauss"))        r = filtrage_frequentiel(img, 3, P(argc, argv, 4, 10));
    else if (!strcmp(cmd, "roberts") || !strcmp(cmd, "prewitt") || !strcmp(cmd, "sobel") || !strcmp(cmd, "sobel_seuil")) {
        TypeGradient tg = !strcmp(cmd, "roberts") ? GRAD_ROBERTS : !strcmp(cmd, "prewitt") ? GRAD_PREWITT : GRAD_SOBEL;
        Gradient g = gradient(img, tg);
        r = !strcmp(cmd, "sobel_seuil") ? seuillage_gradient(g.norme, P(argc, argv, 4, 100))
                                        : reelle_vers_gris_normalise(g.norme);
        gradient_liberer(&g);
    }
    else if (!strcmp(cmd, "laplacien"))  { ImageReelle *l = laplacien(img, 0); r = reelle_vers_gris_normalise(l); image_reelle_liberer(l); }
    else if (!strcmp(cmd, "log"))        { ImageReelle *l = laplacien_de_gaussienne(img, P(argc, argv, 4, 2)); r = passages_par_zero(l, P(argc, argv, 5, 1.0)); image_reelle_liberer(l); }
    else if (!strcmp(cmd, "canny"))      r = canny(img, 1.4, P(argc, argv, 4, 30), P(argc, argv, 5, 90));
    else if (!strcmp(cmd, "seuil"))      bin = seuillage(img, (int)P(argc, argv, 4, 128));
    else if (!strcmp(cmd, "otsu"))       { int T = seuil_otsu(img); printf("Seuil d'Otsu = %d\n", T); bin = seuillage(img, T); }
    else if (!strcmp(cmd, "adaptatif"))  bin = seuillage_adaptatif_blocs(img, (int)P(argc, argv, 4, 32), 100);
    else if (!strcmp(cmd, "kmoyennes")) {
        int k = (int)P(argc, argv, 4, 3);
        ImageEntiere *e = image_entiere_creer(img->largeur, img->hauteur);
        double *c = malloc(sizeof(double) * k);
        kmoyennes_gris(img, k, e, c, 100);
        r = kmoyennes_reconstruire(e, c);
        free(c);
        image_entiere_liberer(e);
    }
    else if (!strcmp(cmd, "division_fusion")) {
        ImageEntiere *e = image_entiere_creer(img->largeur, img->hauteur);
        int n = division_fusion(img, P(argc, argv, 4, 10), P(argc, argv, 5, 20), 2, e);
        printf("%d regions\n", n);
        r = etiquettes_moyenne(e, img);
        image_entiere_liberer(e);
    }
    else if (!strcmp(cmd, "croissance")) {
        bin = image_gris_creer(img->largeur, img->hauteur);
        long n = croissance_region(img, (int)P(argc, argv, 4, 0), (int)P(argc, argv, 5, 0), P(argc, argv, 6, 20), bin);
        printf("Region : %ld pixels\n", n);
    }
    else if (!strcmp(cmd, "chaine")) {
        ResultatChaine rc = chaine_complete(img, 1, (long)P(argc, argv, 4, 50), stdout);
        r = etiquettes_en_image(rc.etiquettes);
        chaine_liberer(&rc);
    }
    else {
        /* ---------- chapitre 8 : operations sur l'image binarisee par Otsu ---------- */
        ImageGris *b = seuillage(img, seuil_otsu(img));
        ElementStructurant *es = es_carre(t);
        if (!strcmp(cmd, "erosion"))           bin = erosion(b, es);
        else if (!strcmp(cmd, "dilatation"))   bin = dilatation(b, es);
        else if (!strcmp(cmd, "ouverture"))    bin = ouverture(b, es);
        else if (!strcmp(cmd, "fermeture"))    bin = fermeture(b, es);
        else if (!strcmp(cmd, "grad_morpho"))  bin = gradient_morphologique(b, es);
        else if (!strcmp(cmd, "etiquettes")) {
            ImageEntiere *e = image_entiere_creer(img->largeur, img->hauteur);
            printf("%d composantes connexes\n", etiquetage_union_find(b, 8, e));
            r = etiquettes_en_image(e);
            image_entiere_liberer(e);
        } else if (!strcmp(cmd, "distance")) {
            ImageEntiere *e = transformee_distance(b, 8);
            ImageReelle *f = image_reelle_creer(e->largeur, e->hauteur);
            for (int i = 0; i < e->largeur * e->hauteur; i++) f->pixels[i] = (float)e->pixels[i];
            r = reelle_vers_gris_normalise(f);
            image_reelle_liberer(f);
            image_entiere_liberer(e);
        } else {
            fprintf(stderr, "Commande inconnue : %s\n", cmd);
            aide();
        }
        es_liberer(es);
        image_gris_liberer(b);
    }

    if (bin) { r = binaire_vers_affichage(bin); image_gris_liberer(bin); }
    if (r) { image_sauver_gris(out, r); image_gris_liberer(r); }
    image_gris_liberer(img);
    return r ? 0 : 1;
}
