/**
 * @file photos.c
 * @brief Applique les fonctions du cours a de vraies photos (dossier images/,
 *        domaine public, voir images/SOURCES.md) et ecrit les resultats en PNG.
 *
 * Usage : photos [dossier_images] [dossier_resultats]
 *         par defaut : images  et  resultats/photos
 *
 * Chaque section illustre un ou plusieurs chapitres du cours :
 *   einstein.jpg     -> histogramme, egalisation, gamma, contours (ch. 2, 3, 5)
 *   lune.jpg         -> transformee de Fourier et filtrage frequentiel (ch. 4)
 *   capitole.jpg     -> Canny et transformee de Hough (ch. 5)
 *   constitution.jpg -> seuillage global / adaptatif (ch. 6)
 *   globules.jpg     -> segmentation, morphologie, etiquetage, comptage (ch. 6, 8, 10)
 *   terre.jpg        -> espaces couleur, segmentation par teinte (ch. 7)
 *   vague.jpg        -> k-moyennes couleur (ch. 6, 7)
 *   zebre.png        -> morphologie et texture (ch. 8, 9)
 */
#include "traitement_images.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Taille maximale de travail : les photos sont reduites pour aller vite. */
#define COTE_MAX 512

/* Parametres reglés pour ces photos (a ajuster pour d'autres images) */
#define RAYON_OUVERTURE_GLOBULES 3   /* supprime les petites excroissances       */
#define RAYON_MARQUEURS_GLOBULES 18  /* erosion qui isole un noyau par cellule   */
#define LUMINANCE_MIN_TEINTE     40  /* sous ce niveau, la teinte n'a pas de sens */
#define SEUIL_PASSAGE_ZERO       0.6 /* force minimale d'un passage par zero     */

static const char *dossier_images = "images";
static const char *dossier_sortie = "resultats/photos";

/* ------------------------------------------------------------------ */
/*  Petits utilitaires                                                 */
/* ------------------------------------------------------------------ */

/** Construit "dossier/nom" dans `chemin`. */
static void chemin_de(char *chemin, size_t taille, const char *dossier, const char *nom)
{
    snprintf(chemin, taille, "%s/%s", dossier, nom);
}

/** Charge une photo en niveaux de gris, reduite a COTE_MAX. */
static ImageGris *charger_gris(const char *nom)
{
    char chemin[512];
    chemin_de(chemin, sizeof chemin, dossier_images, nom);
    ImageGris *brute = image_charger_gris(chemin);
    if (!brute) return NULL;
    ImageGris *img = image_reduire_gris(brute, COTE_MAX);
    image_gris_liberer(brute);
    return img;
}

/** Charge une photo couleur, reduite a COTE_MAX. */
static ImageRVB *charger_rvb(const char *nom)
{
    char chemin[512];
    chemin_de(chemin, sizeof chemin, dossier_images, nom);
    ImageRVB *brute = image_charger_rvb(chemin);
    if (!brute) return NULL;
    ImageRVB *img = image_reduire_rvb(brute, COTE_MAX);
    image_rvb_liberer(brute);
    return img;
}

/** Enregistre une image de gris en PNG puis la libere. */
static void sauver(const char *nom, ImageGris *img)
{
    char chemin[512];
    chemin_de(chemin, sizeof chemin, dossier_sortie, nom);
    if (img) image_sauver_gris(chemin, img);
    image_gris_liberer(img);
}

/** Enregistre une image binaire 0/1 (affichee en noir et blanc) puis la libere. */
static void sauver_binaire(const char *nom, ImageGris *bin)
{
    sauver(nom, binaire_vers_affichage(bin));
    image_gris_liberer(bin);
}

/** Enregistre une image couleur en PNG puis la libere. */
static void sauver_rvb(const char *nom, ImageRVB *img)
{
    char chemin[512];
    chemin_de(chemin, sizeof chemin, dossier_sortie, nom);
    if (img) image_sauver_rvb(chemin, img);
    image_rvb_liberer(img);
}

/** Remplace chaque pixel par la couleur du centre de son groupe (resultat des k-moyennes RVB). */
static ImageRVB *kmoyennes_reconstruire_rvb(const ImageEntiere *etiq, const double *centres)
{
    ImageRVB *r = image_rvb_creer(etiq->largeur, etiq->hauteur);
    size_t n = (size_t)etiq->largeur * etiq->hauteur;
    for (size_t i = 0; i < n; i++)
        for (int c = 0; c < 3; c++)
            r->pixels[3 * i + c] = sature(centres[3 * etiq->pixels[i] + c]);
    return r;
}

/** Colorie un masque binaire en rouge par-dessus une image de gris (visualisation). */
static ImageRVB *superposer_masque(const ImageGris *fond, const ImageGris *masque)
{
    ImageRVB *r = gris_vers_rvb(fond);
    size_t n = (size_t)fond->largeur * fond->hauteur;
    for (size_t i = 0; i < n; i++)
        if (masque->pixels[i]) {
            r->pixels[3 * i] = 255;
            r->pixels[3 * i + 1] /= 3;
            r->pixels[3 * i + 2] /= 3;
        }
    return r;
}

/**
 * Affiche une image d'etiquettes en couleurs : chaque composante recoit une
 * teinte differente (repartie sur le cercle TSV), le fond (0) reste noir.
 */
static ImageRVB *colorer_etiquettes(const ImageEntiere *etiq)
{
    ImageRVB *r = image_rvb_creer(etiq->largeur, etiq->hauteur);
    size_t np = (size_t)etiq->largeur * etiq->hauteur;
    for (size_t i = 0; i < np; i++) {
        int e = etiq->pixels[i];
        if (!e) continue;
        /* angle d'or (~137.5 deg) : deux etiquettes voisines ont des teintes tres differentes */
        double teinte = fmod(e * 137.508, 360.0);
        tsv_vers_rvb(teinte, 0.85, 1.0, &r->pixels[3 * i], &r->pixels[3 * i + 1], &r->pixels[3 * i + 2]);
    }
    return r;
}

static void titre(const char *t) { printf("\n== %s ==\n", t); }

/* ------------------------------------------------------------------ */
/*  Chapitres 2, 3, 5 : portrait d'Einstein                            */
/* ------------------------------------------------------------------ */
static void portrait(void)
{
    titre("einstein.jpg : histogramme, contraste, filtrage, contours");
    ImageGris *img = charger_gris("einstein.jpg");
    if (!img) return;
    int mn, mx;
    dynamique(img, &mn, &mx);
    printf("Taille %dx%d, dynamique [%d,%d], luminance %.1f, contraste %.1f\n",
           img->largeur, img->hauteur, mn, mx, luminance(img), contraste_ecart_type(img));

    sauver("einstein_0_original.png", image_gris_copier(img));
    sauver("einstein_1_histogramme.png", histogramme_en_image(img, 200));
    ImageGris *eg = egalisation_histogramme(img);
    sauver("einstein_2_histogramme_egalise.png", histogramme_en_image(eg, 200));
    sauver("einstein_2_egalisation.png", eg);
    sauver("einstein_3_gamma_0_5.png", correction_gamma(img, 0.5));

    ImageGris *bruit = bruit_poivre_sel(img, 0.05, 1);
    sauver("einstein_4_poivre_sel.png", image_gris_copier(bruit));
    sauver("einstein_4_moyenne_5x5.png", filtre_moyenneur(bruit, 5));
    sauver("einstein_4_median_3x3.png", filtre_median(bruit, 3));
    image_gris_liberer(bruit);

    Gradient g = gradient(img, GRAD_SOBEL);
    sauver("einstein_5_sobel.png", reelle_vers_gris_normalise(g.norme));
    gradient_liberer(&g);
    sauver("einstein_5_canny.png", canny(img, 1.5, 20, 50));
    /* LoG : le lissage (sigma = 3) et un seuil sur la "force" du passage par
     * zero evitent de garder les innombrables passages dus au bruit */
    ImageReelle *log_ = laplacien_de_gaussienne(img, 3.0);
    sauver("einstein_5_passages_par_zero.png", passages_par_zero(log_, SEUIL_PASSAGE_ZERO));
    image_reelle_liberer(log_);
    image_gris_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitre 4 : la Lune dans le domaine frequentiel                    */
/* ------------------------------------------------------------------ */
static void lune(void)
{
    titre("lune.jpg : transformee de Fourier");
    ImageGris *img = charger_gris("lune.jpg");
    if (!img) return;
    ImageComplexe *F = fft_2d(img);
    sauver("lune_0_original.png", image_gris_copier(img));
    sauver("lune_1_spectre.png", fft_spectre_affichable(F));
    image_complexe_liberer(F);
    sauver("lune_2_passe_bas_gaussien.png", filtrage_frequentiel(img, 2, 20));
    sauver("lune_3_passe_haut_gaussien.png", filtrage_frequentiel(img, 3, 15));
    sauver("lune_4_rehaussement.png", rehaussement_frequentiel(img, 30, 1.5));
    image_gris_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitre 5 : droites du Capitole (Hough)                            */
/* ------------------------------------------------------------------ */
static void capitole(void)
{
    titre("capitole.jpg : Canny + transformee de Hough");
    ImageGris *img = charger_gris("capitole.jpg");
    if (!img) return;
    ImageGris *bords = canny(img, 2.0, 30, 80);
    Hough *h = hough_droites(bords, 180);
    Droite droites[8];
    int n = hough_meilleures_droites(h, droites, 8, 60);
    printf("%d droites detectees\n", n);

    /* on trace les droites dans un masque, superpose en rouge sur la photo */
    ImageGris *trace = image_gris_creer(img->largeur, img->hauteur);
    for (int i = 0; i < n; i++) dessiner_droite(trace, droites[i], 1);

    sauver("capitole_0_original.png", image_gris_copier(img));
    sauver("capitole_1_canny.png", bords);
    sauver("capitole_2_accumulateur.png", hough_en_image(h));
    sauver_rvb("capitole_3_droites.png", superposer_masque(img, trace));
    image_gris_liberer(trace);
    hough_liberer(h);
    image_gris_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitre 6 : document ancien, seuillage global ou adaptatif         */
/* ------------------------------------------------------------------ */
static void document(void)
{
    titre("constitution.jpg : seuillage global et adaptatif");
    ImageGris *img = charger_gris("constitution.jpg");
    if (!img) return;
    int T = seuil_otsu(img);
    printf("Seuil d'Otsu global : %d\n", T);
    sauver("constitution_0_original.png", image_gris_copier(img));
    sauver_binaire("constitution_1_otsu_global.png", seuillage(img, T));
    sauver_binaire("constitution_2_seuillage_local.png", seuillage_local_moyenne(img, 25, 8));
    sauver_binaire("constitution_3_adaptatif_blocs.png", seuillage_adaptatif_blocs(img, 64, 100));
    image_gris_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitres 6, 8, 10 : comptage de cellules                           */
/* ------------------------------------------------------------------ */
static void globules(void)
{
    titre("globules.jpg : segmentation et comptage des cellules");
    ImageGris *img = charger_gris("globules.jpg");
    if (!img) return;

    /* 1. Pre-traitement : lissage gaussien pour attenuer la texture des membranes */
    ImageGris *lisse = filtre_gaussien(img, 7, 2.0);

    /* 2. Segmentation : les cellules sont claires sur un fond sombre (Otsu) */
    int T = seuil_otsu(lisse);
    ImageGris *bin = seuillage(lisse, T);

    /* 3. Post-traitement : une ouverture par un petit disque lisse les bords,
     *    puis on bouche les trous et on retire les petits fragments. */
    ElementStructurant *disque = es_disque(RAYON_OUVERTURE_GLOBULES);
    ImageGris *ouvert = ouverture(bin, disque);
    ImageGris *pleins = boucher_trous(ouvert);
    ImageGris *propre = supprimer_petites_composantes(pleins, 300, 8);

    /* 4. Separation : les cellules se touchent encore. Une forte erosion n'en
     *    garde qu'un noyau (marqueur) par cellule, puis chaque marqueur est
     *    etendu a l'interieur du masque : on obtient une etiquette par cellule. */
    ElementStructurant *noyau = es_disque(RAYON_MARQUEURS_GLOBULES);
    ImageEntiere *etiq = image_entiere_creer(img->largeur, img->hauteur);
    int n = separer_par_marqueurs(propre, noyau, etiq);
    es_liberer(noyau);

    /* 5. Analyse : mesures de chaque cellule */
    Composante *c = malloc(sizeof(Composante) * (size_t)(n + 1));
    composantes_mesurer(etiq, n, c);
    printf("Seuil d'Otsu = %d ; %d cellule(s) detectee(s)\n", T, n);
    for (int i = 1; i <= n; i++)
        printf("  cellule %d : aire %6ld px, centre (%5.1f, %5.1f), diametre equivalent %.0f px\n",
               i, c[i].aire, c[i].cx, c[i].cy, 2.0 * sqrt(c[i].aire / M_PI));

    sauver("globules_0_original.png", image_gris_copier(img));
    sauver_binaire("globules_1_otsu.png", bin);
    sauver_binaire("globules_2_nettoye.png", image_gris_copier(propre));
    sauver_rvb("globules_3_etiquettes.png", colorer_etiquettes(etiq));
    sauver_rvb("globules_4_superposition.png", superposer_masque(img, propre));

    free(c);
    image_entiere_liberer(etiq);
    image_gris_liberer(propre);
    image_gris_liberer(pleins);
    image_gris_liberer(ouvert);
    es_liberer(disque);
    image_gris_liberer(lisse);
    image_gris_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitre 7 : la Terre, segmentation par teinte                      */
/* ------------------------------------------------------------------ */
static void terre(void)
{
    titre("terre.jpg : TSV, segmentation par teinte");
    ImageRVB *img = charger_rvb("terre.jpg");
    if (!img) return;
    sauver_rvb("terre_0_original.png", image_rvb_copier(img));
    sauver("terre_1_plan_rouge.png", extraire_plan(img, 0));
    sauver("terre_1_plan_bleu.png", extraire_plan(img, 2));
    sauver("terre_2_luminance.png", rvb_vers_gris_luminance(img));
    /* oceans : teinte bleue (190 a 250 degres) assez saturee. Dans le noir de
     * l'espace, la teinte n'a plus de sens (pixels quasi noirs, bruites) : on
     * exige en plus une luminance suffisante. */
    ImageGris *oceans = segmentation_teinte(img, 190, 250, 0.25);
    ImageGris *gris = rvb_vers_gris_luminance(img);
    size_t np = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < np; i++)
        if (gris->pixels[i] < LUMINANCE_MIN_TEINTE) oceans->pixels[i] = 0;
    sauver_rvb("terre_3_oceans.png", superposer_masque(gris, oceans));
    image_gris_liberer(gris);
    image_gris_liberer(oceans);
    sauver_rvb("terre_4_saturation_plus_50.png", modifier_saturation(img, 1.5));
    image_rvb_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitres 6, 7 : k-moyennes sur la Grande Vague d'Hokusai           */
/* ------------------------------------------------------------------ */
static void vague(void)
{
    titre("vague.jpg : k-moyennes couleur");
    ImageRVB *img = charger_rvb("vague.jpg");
    if (!img) return;
    sauver_rvb("vague_0_original.png", image_rvb_copier(img));
    ImageEntiere *etiq = image_entiere_creer(img->largeur, img->hauteur);
    const int ks[2] = { 4, 8 };
    for (int i = 0; i < 2; i++) {
        double centres[3 * 8];
        int it = kmoyennes_rvb(img, ks[i], etiq, centres, 50);
        printf("k = %d : %d iteration(s)\n", ks[i], it);
        char nom[64];
        snprintf(nom, sizeof nom, "vague_%d_kmoyennes_k%d.png", i + 1, ks[i]);
        sauver_rvb(nom, kmoyennes_reconstruire_rvb(etiq, centres));
    }
    image_entiere_liberer(etiq);
    image_rvb_liberer(img);
}

/* ------------------------------------------------------------------ */
/*  Chapitres 8, 9 : le zebre (morphologie et texture)                  */
/* ------------------------------------------------------------------ */
static void zebre(void)
{
    titre("zebre.png : morphologie et texture");
    ImageGris *img = charger_gris("zebre.png");
    if (!img) return;
    /* les rayures sont sombres : objet = pixel sous le seuil */
    ImageGris *bin = seuillage(img, seuil_otsu(img));
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) bin->pixels[i] = !bin->pixels[i];

    ElementStructurant *es = es_disque(2);
    sauver("zebre_0_original.png", image_gris_copier(img));
    sauver_binaire("zebre_1_binaire.png", image_gris_copier(bin));
    sauver_binaire("zebre_2_erosion.png", erosion(bin, es));
    sauver_binaire("zebre_3_dilatation.png", dilatation(bin, es));
    sauver_binaire("zebre_4_fermeture.png", fermeture(bin, es));
    sauver_binaire("zebre_5_gradient_morpho.png", gradient_morphologique(bin, es));
    es_liberer(es);
    image_gris_liberer(bin);

    /* Texture : on compare une zone de rayures (corps) et une zone de fond */
    int l = img->largeur, h = img->hauteur;
    ImageGris *corps = image_gris_extraire(img, l / 2 - 40, h / 2 - 40, 80, 80);
    ImageGris *fond  = image_gris_extraire(img, 5, 5, 80, 80);
    ImageGris *zones[2] = { corps, fond };
    const char *noms[2] = { "corps (rayures)", "fond" };
    for (int z = 0; z < 2; z++) {
        StatsPremierOrdre s = stats_premier_ordre(zones[z], 0, 0, 0, 0);
        double contraste_dir[2];
        for (int a = 0; a < 2; a++) {              /* directions 0 et 90 degres */
            Cooccurrence *c = cooccurrence(zones[z], 16, 2, a * 90, 1);
            contraste_dir[a] = haralick(c).contraste;
            cooccurrence_liberer(c);
        }
        printf("%-16s variance %7.1f  entropie %.2f  contraste co-occ. 0deg %6.2f / 90deg %6.2f\n",
               noms[z], s.variance, s.entropie, contraste_dir[0], contraste_dir[1]);
    }
    sauver("zebre_6_zone_corps.png", corps);
    sauver("zebre_6_zone_fond.png", fond);
    image_gris_liberer(img);
}

int main(int argc, char **argv)
{
    if (argc > 1) dossier_images = argv[1];
    if (argc > 2) dossier_sortie = argv[2];

    /* creation du dossier de sortie (et de son parent "resultats" par defaut) */
    if (argc <= 2) dossier_creer("resultats");
    if (dossier_creer(dossier_sortie) != 0) return 1;

    portrait();
    lune();
    capitole();
    document();
    globules();
    terre();
    vague();
    zebre();

    printf("\nResultats PNG ecrits dans '%s'.\n", dossier_sortie);
    return 0;
}
