/**
 * @file demo.c
 * @brief Demonstration de TOUTES les fonctions du cours, chapitre par chapitre.
 *
 * Le programme genere des images synthetiques (aucune image externe n'est
 * necessaire) et ecrit les resultats en PNG dans le dossier passe en argument
 * (par defaut "resultats/demo", cree automatiquement).
 *
 * Usage :  demo [dossier_sortie] [image_entree]   (PNG, JPEG, BMP, PGM...)
 */
#include "traitement_images.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static char dossier[512] = "resultats/demo";

/* Ecrit une image de gris dans le dossier de sortie puis la libere. */
static void sauver(const char *nom, ImageGris *img)
{
    char chemin[1024];
    snprintf(chemin, sizeof chemin, "%s/%s.png", dossier, nom);
    image_sauver_gris(chemin, img);
    image_gris_liberer(img);
}
/* Idem pour une image binaire 0/1 (convertie en 0/255). */
static void sauver_bin(const char *nom, ImageGris *bin)
{
    sauver(nom, binaire_vers_affichage(bin));
    image_gris_liberer(bin);
}
static void sauver_rvb(const char *nom, ImageRVB *img)
{
    char chemin[1024];
    snprintf(chemin, sizeof chemin, "%s/%s.png", dossier, nom);
    image_sauver_rvb(chemin, img);
    image_rvb_liberer(img);
}
static void titre(const char *t) { printf("\n==== %s ====\n", t); }

/* ------------------------------------------------------------------ */
static void demo_ch1(const ImageGris *img)
{
    titre("Chapitre 1 : Introduction");
    printf("Taille %dx%d, 8 bits -> b = M x N x K = %ld bits (%ld octets)\n",
           img->largeur, img->hauteur, taille_en_bits(img->hauteur, img->largeur, 8),
           taille_en_bits(img->hauteur, img->largeur, 8) / 8);
    sauver("ch1_original", image_gris_copier(img));
    sauver("ch1_echantillonnage_pas8", echantillonner(img, 8));
    sauver("ch1_quantification_2bits", quantifier(img, 2));
    sauver("ch1_quantification_1bit", quantifier(img, 1));
    int profil[4096];
    int n = profil_ligne(img, img->hauteur * 7 / 10, profil);
    printf("Profil d'intensite (ligne %d, 1 valeur sur 16) :", img->hauteur * 7 / 10);
    for (int i = 0; i < n; i += 16) printf(" %d", profil[i]);
    printf("\n");
}

static void demo_ch2(const ImageGris *img)
{
    titre("Chapitre 2 : Traitements de base");
    ImageGris *faible = generer_peu_contrastee(img->largeur, img->hauteur, 80, 150);
    int mn, mx;
    dynamique(faible, &mn, &mx);
    printf("Image peu contrastee : dynamique [%d,%d], luminance %.1f, contraste (ecart-type) %.1f\n",
           mn, mx, luminance(faible), contraste_ecart_type(faible));
    ImageGris *et = etirement_lineaire(faible);
    dynamique(et, &mn, &mx);
    printf("Apres etirement lineaire : dynamique [%d,%d], contraste %.1f\n", mn, mx, contraste_ecart_type(et));
    sauver("ch2_peu_contrastee", image_gris_copier(faible));
    sauver("ch2_histo_peu_contrastee", histogramme_en_image(faible, 128));
    sauver("ch2_etirement_lineaire", et);
    sauver("ch2_etirement_sature", etirement_sature(faible, 90, 140));
    sauver("ch2_par_morceaux", etirement_par_morceaux(img, 60, 20, 180, 230));
    sauver("ch2_gamma_0_5", correction_gamma(img, 0.5));
    sauver("ch2_gamma_2_2", correction_gamma(img, 2.2));
    sauver("ch2_negatif", negatif(img));
    sauver("ch2_log", transformation_log(img));
    ImageGris *eg = egalisation_histogramme(faible);
    sauver("ch2_histo_egalise", histogramme_en_image(eg, 128));
    sauver("ch2_egalisation", eg);
    sauver("ch2_egalisation_locale_7x7", egalisation_locale(img, 7));
    /* operations entre images */
    ImageGris *dam = generer_damier(img->largeur, img->hauteur, 32);
    sauver("ch2_et", image_et(img, dam));
    sauver("ch2_ou", image_ou(img, dam));
    sauver("ch2_addition", image_addition(img, img));
    sauver("ch2_soustraction", image_soustraction(img, dam));
    sauver("ch2_difference_absolue", image_difference_absolue(img, dam));
    sauver("ch2_multiplication_x1_5", image_multiplication(img, 1.5));
    sauver("ch2_melange", image_melange(img, dam, 0.5));
    image_gris_liberer(dam);
    /* moyenne d'une serie d'images bruitees */
    ImageGris *serie[8];
    for (int k = 0; k < 8; k++) serie[k] = generer_formes(img->largeur, img->hauteur, 40, 100 + k);
    sauver("ch2_une_image_bruitee", image_gris_copier(serie[0]));
    sauver("ch2_moyenne_8_images", image_moyenne_serie(serie, 8));
    for (int k = 0; k < 8; k++) image_gris_liberer(serie[k]);
    /* interpolation */
    /* zoom x8 d'une zone 32x32 contenant le coin du carre */
    ImageGris *zone = image_gris_extraire(img, img->largeur / 8 - 8, img->hauteur / 8 - 8, 32, 32);
    sauver("ch2_zoom8_ppv", zoom_plus_proche_voisin(zone, 8));
    sauver("ch2_zoom8_bilineaire", zoom_bilineaire(zone, 8));
    sauver("ch2_zoom8_bicubique", zoom_bicubique(zone, 8));
    image_gris_liberer(zone);
    double x1[4] = { 12, 14, 15, 17 }, y1[8];
    interpolation_1d_x2(x1, 4, y1, 0);
    printf("Interpolation 1D lineaire x2 de {12,14,15,17} :");
    for (int i = 0; i < 8; i++) printf(" %.2f", y1[i]);
    interpolation_1d_x2(x1, 4, y1, 1);
    printf("\nInterpolation 1D cubique  x2 de {12,14,15,17} :");
    for (int i = 0; i < 8; i++) printf(" %.2f", y1[i]);
    printf("\n");
    image_gris_liberer(faible);
}

static void demo_ch3(const ImageGris *img)
{
    titre("Chapitre 3 : Convolution et filtrage");
    ImageGris *ps = bruit_poivre_sel(img, 0.08, 42);
    sauver("ch3_poivre_sel", image_gris_copier(ps));
    sauver("ch3_moyenne3", filtre_moyenneur(ps, 3));
    sauver("ch3_moyenne7", filtre_moyenneur(ps, 7));
    sauver("ch3_median3", filtre_median(ps, 3));
    sauver("ch3_min3", filtre_min(ps, 3));
    sauver("ch3_max3", filtre_max(ps, 3));
    ImageGris *g = bruit_gaussien(img, 20, 3);
    sauver("ch3_bruit_gaussien", image_gris_copier(g));
    sauver("ch3_gauss5", filtre_gaussien(g, 5, 1.0));
    Noyau *k = noyau_gaussien_cours_5x5();
    sauver("ch3_gauss_cours_5x5", convolution(g, k, BORD_MIROIR));
    noyau_liberer(k);
    sauver("ch3_rehaussement", filtre_rehaussement(img, 1.5));
    /* comparaison des modes de bord */
    Noyau *m = noyau_moyenneur(15);
    sauver("ch3_bord_zero", convolution(img, m, BORD_ZERO));
    sauver("ch3_bord_miroir", convolution(img, m, BORD_MIROIR));
    sauver("ch3_bord_partiel", convolution(img, m, BORD_PARTIEL));
    noyau_liberer(m);
    /* exemple du cours : mediane des 9 valeurs */
    printf("Voisinage {30,10,20,10,250,20,25,10,30} : moyenne = 45, mediane = 20 (le 250 est rejete)\n");
    image_gris_liberer(ps);
    image_gris_liberer(g);
}

static void demo_ch4(const ImageGris *img)
{
    titre("Chapitre 4 : Transformee de Fourier");
    ImageComplexe *F = fft_2d(img);
    printf("F(0,0) = %.0f = somme des pixels -> moyenne = %.2f\n",
           F->pixels[0].re, F->pixels[0].re / (img->largeur * img->hauteur));
    sauver("ch4_spectre", fft_spectre_affichable(F));
    ImageComplexe *Fc = image_complexe_creer(F->largeur, F->hauteur);
    memcpy(Fc->pixels, F->pixels, sizeof(Complexe) * F->largeur * F->hauteur);
    fft_recentrer(Fc);
    for (int r = 2; r <= 32; r *= 2) printf("Energie dans le disque de rayon %2d : %.3f %%\n", r, energie_dans_rayon(Fc, r));
    image_complexe_liberer(Fc);
    ImageReelle *inv = fft_2d_inverse(F, img->largeur, img->hauteur);
    sauver("ch4_fft_inverse", reelle_vers_gris_sature(inv, 0));
    image_reelle_liberer(inv);
    image_complexe_liberer(F);

    ImageGris *s = generer_sinus(img->largeur, img->hauteur, 16, 30);
    ImageComplexe *Fs = fft_2d(s);
    sauver("ch4_sinus", s);
    sauver("ch4_spectre_sinus", fft_spectre_affichable(Fs));
    image_complexe_liberer(Fs);

    sauver("ch4_passe_bas_ideal_r20", filtrage_frequentiel(img, 0, 20));
    sauver("ch4_passe_haut_ideal_r10", filtrage_frequentiel(img, 1, 10));
    sauver("ch4_passe_bas_gauss_d15", filtrage_frequentiel(img, 2, 15));
    sauver("ch4_passe_haut_gauss_d10", filtrage_frequentiel(img, 3, 10));
    sauver("ch4_rehaussement", rehaussement_frequentiel(img, 20, 1.5));

    /* Bruit periodique + filtre notch */
    ImageGris *b = image_gris_copier(img);
    for (int y = 0; y < b->hauteur; y++)
        for (int x = 0; x < b->largeur; x++) PIX(b, x, y) = sature(PIX(b, x, y) * 0.8 + 40 * sin(2 * M_PI * x / 8.0));
    sauver("ch4_bruit_periodique", image_gris_copier(b));
    ImageComplexe *Fb = fft_2d(b);
    sauver("ch4_spectre_bruit_periodique", fft_spectre_affichable(Fb));
    fft_recentrer(Fb);
    filtre_notch(Fb, Fb->largeur / 2 + Fb->largeur / 8, Fb->hauteur / 2, 3);   /* pic en u = N/8 */
    fft_recentrer(Fb);
    ImageReelle *rb = fft_2d_inverse(Fb, b->largeur, b->hauteur);
    sauver("ch4_notch_filtre", reelle_vers_gris_sature(rb, 0));
    image_reelle_liberer(rb);
    image_complexe_liberer(Fb);
    image_gris_liberer(b);
}

static void demo_ch5(const ImageGris *img)
{
    titre("Chapitre 5 : Contours");
    const char *noms[] = { "diff", "roberts", "prewitt", "sobel", "isotropique" };
    for (int t = 0; t <= GRAD_ISOTROPIQUE; t++) {
        Gradient g = gradient(img, (TypeGradient)t);
        char nom[64];
        snprintf(nom, sizeof nom, "ch5_norme_%s", noms[t]);
        sauver(nom, reelle_vers_gris_normalise(g.norme));
        if (t == GRAD_SOBEL) {
            sauver("ch5_sobel_gx", reelle_vers_gris_sature(g.gx, 1));
            sauver("ch5_sobel_gy", reelle_vers_gris_sature(g.gy, 1));
            sauver("ch5_sobel_seuil60", seuillage_gradient(g.norme, 60));
            sauver("ch5_sobel_seuil200", seuillage_gradient(g.norme, 200));
            ImageReelle *nm = suppression_non_maxima(&g);
            sauver("ch5_non_maxima", reelle_vers_gris_normalise(nm));
            image_reelle_liberer(nm);
        }
        gradient_liberer(&g);
    }
    ImageReelle *lap = laplacien(img, 0);
    sauver("ch5_laplacien", reelle_vers_gris_normalise(lap));
    image_reelle_liberer(lap);
    ImageReelle *log_ = laplacien_de_gaussienne(img, 2.0);
    sauver("ch5_passages_par_zero", passages_par_zero(log_, 4));
    image_reelle_liberer(log_);
    sauver("ch5_canny", canny(img, 1.4, 30, 90));

    ImageGris *dr = generer_droites(128, 128);
    Hough *h = hough_droites(dr, 180);
    sauver("ch5_hough_accumulateur", hough_en_image(h));
    Droite d[5];
    int n = hough_meilleures_droites(h, d, 5, 40);
    ImageGris *trace = image_gris_creer(128, 128);
    for (int i = 0; i < n; i++) {
        printf("Droite %d : rho = %6.1f, theta = %6.1f deg, %d votes\n", i + 1, d[i].rho, d[i].theta * 180 / M_PI, d[i].votes);
        dessiner_droite(trace, d[i], 255);
    }
    sauver("ch5_hough_entree", dr);
    sauver("ch5_hough_droites", trace);
    hough_liberer(h);
    int xs[5] = { 0, 1, 2, 3, 4 }, ys[5] = { 1, 3, 5, 7, 9 };   /* y = 2x + 1 */
    double a, b;
    int v = hough_ab(xs, ys, 5, -5, 5, 101, -10, 10, 201, &a, &b);
    printf("Hough (a,b) sur 5 points de y=2x+1 : a = %.2f, b = %.2f (%d votes)\n", a, b, v);
}

static void demo_ch6(const ImageGris *img)
{
    titre("Chapitre 6 : Segmentation");
    ImageGris *bi = generer_bimodale(128, 128, 70, 170, 20, 5);
    printf("Image bimodale (70/170) : seuil moyenne = %d, milieu = %d, iteratif = %d, Otsu = %d\n",
           seuil_moyenne(bi), seuil_milieu_dynamique(bi), seuil_iteratif(bi), seuil_otsu(bi));
    sauver("ch6_bimodale", image_gris_copier(bi));
    sauver_bin("ch6_seuil_otsu", seuillage(bi, seuil_otsu(bi)));
    image_gris_liberer(bi);

    int seuils[2] = { 100, 190 };
    ImageGris *ms = multi_seuillage(img, seuils, 2);
    for (int i = 0; i < ms->largeur * ms->hauteur; i++) ms->pixels[i] *= 127;
    sauver("ch6_multi_seuils", ms);

    ImageGris *ecl = generer_eclairage_non_uniforme(256, 256);
    sauver("ch6_eclairage", image_gris_copier(ecl));
    sauver_bin("ch6_eclairage_otsu_global", seuillage(ecl, seuil_otsu(ecl)));
    sauver_bin("ch6_eclairage_adaptatif", seuillage_adaptatif_blocs(ecl, 32, 100));
    sauver_bin("ch6_eclairage_local", seuillage_local_moyenne(ecl, 31, -5));
    image_gris_liberer(ecl);

    ImageEntiere *e = image_entiere_creer(img->largeur, img->hauteur);
    double c[4];
    int it = kmoyennes_gris(img, 3, e, c, 50);
    printf("k-moyennes (k=3) : %d iterations, centres = %.1f %.1f %.1f\n", it, c[0], c[1], c[2]);
    sauver("ch6_kmoyennes3", kmoyennes_reconstruire(e, c));

    int R = division_fusion(img, 8, 25, 4, e);
    printf("Division-fusion : %d regions\n", R);
    sauver("ch6_division_fusion", etiquettes_moyenne(e, img));

    ImageGris *m = image_gris_creer(img->largeur, img->hauteur);
    long n = croissance_region(img, img->largeur / 4, img->hauteur / 4, 25, m);
    printf("Croissance de region depuis (%d,%d) : %ld pixels\n", img->largeur / 4, img->hauteur / 4, n);
    sauver_bin("ch6_croissance", m);
    int gx[3] = { img->largeur / 4, (int)(0.7 * img->largeur), 5 }, gy[3] = { img->hauteur / 4, (int)(0.3 * img->hauteur), 5 };
    croissance_multi_germes(img, gx, gy, 3, 25, e);
    sauver("ch6_croissance_3_germes", etiquettes_en_image(e));
    image_entiere_liberer(e);
}

static void demo_ch7(void)
{
    titre("Chapitre 7 : Couleur");
    ImageRVB *c = generer_couleur(256, 256);
    sauver_rvb("ch7_couleur", c);
    c = generer_couleur(256, 256);
    sauver("ch7_plan_R", extraire_plan(c, 0));
    sauver("ch7_plan_V", extraire_plan(c, 1));
    sauver("ch7_plan_B", extraire_plan(c, 2));
    sauver("ch7_gris_moyenne", rvb_vers_gris_moyenne(c));
    sauver("ch7_gris_luminance", rvb_vers_gris_luminance(c));
    sauver_bin("ch7_segmentation_rouge", segmentation_teinte(c, 340, 20, 0.4));
    sauver_bin("ch7_segmentation_vert", segmentation_teinte(c, 90, 150, 0.4));
    sauver_rvb("ch7_saturation_moins20", modifier_saturation(c, 0.8));
    sauver_rvb("ch7_saturation_plus20", modifier_saturation(c, 1.2));
    unsigned char tests[4][3] = { { 255, 0, 0 }, { 0, 255, 0 }, { 255, 255, 0 }, { 128, 128, 128 } };
    for (int i = 0; i < 4; i++) {
        double t, s, v, L, a, b;
        unsigned char C, M, J;
        rvb_vers_tsv(tests[i][0], tests[i][1], tests[i][2], &t, &s, &v);
        rvb_vers_lab(tests[i][0], tests[i][1], tests[i][2], &L, &a, &b);
        rvb_vers_cmj(tests[i][0], tests[i][1], tests[i][2], &C, &M, &J);
        printf("RVB(%3d,%3d,%3d) -> TSV(%5.1f, %.2f, %.2f)  Lab(%5.1f, %6.1f, %6.1f)  CMJ(%3d,%3d,%3d)\n",
               tests[i][0], tests[i][1], tests[i][2], t, s, v, L, a, b, C, M, J);
    }
    long *h3 = histogramme_3d(c, 8);
    long nonvides = 0;
    for (int i = 0; i < 512; i++) nonvides += h3[i] > 0;
    printf("Histogramme 3D 8x8x8 : %ld cases non vides (5 couleurs dans l'image)\n", nonvides);
    free(h3);
    ImageEntiere *e = image_entiere_creer(256, 256);
    double cent[15];
    int it = kmoyennes_rvb(c, 5, e, cent, 50);
    printf("k-moyennes couleur (k=5) : %d iterations\n", it);
    image_entiere_liberer(e);
    image_rvb_liberer(c);
}

static void demo_ch8(const ImageGris *img)
{
    titre("Chapitre 8 : Images binaires");
    printf("p=(0,0), q=(3,2) : D4 = %d, D8 = %d, Euclide = %.3f\n",
           distance_d4(0, 0, 3, 2), distance_d8(0, 0, 3, 2), distance_euclidienne(0, 0, 3, 2));
    ImageGris *bin = seuillage(img, seuil_otsu(img));
    sauver_bin("ch8_binaire", image_gris_copier(bin));
    ImageEntiere *e = image_entiere_creer(bin->largeur, bin->hauteur);
    int n1 = etiquetage_parcours(bin, 4, e);
    int n2 = etiquetage_union_find(bin, 8, e);
    printf("Etiquetage : %d composantes (4-connexite, parcours) ; %d (8-connexite, union-find)\n", n1, n2);
    sauver("ch8_etiquettes", etiquettes_en_image(e));
    Composante *c = malloc(sizeof(Composante) * (n2 + 1));
    composantes_mesurer(e, n2, c);
    for (int i = 1; i <= n2; i++) printf("  composante %d : aire %ld, centre (%.1f,%.1f)\n", i, c[i].aire, c[i].cx, c[i].cy);
    free(c);
    image_entiere_liberer(e);

    int codes[8192], x0, y0;
    int n = code_freeman(bin, &x0, &y0, codes, 8192);
    printf("Freeman : depart (%d,%d), %d codes, perimetre ~ %.1f ; debut :", x0, y0, n, freeman_perimetre(codes, n));
    for (int i = 0; i < 20 && i < n; i++) printf("%d", codes[i]);
    printf("...\n");
    ImageGris *fr = image_gris_creer(bin->largeur, bin->hauteur);
    freeman_dessiner(fr, x0, y0, codes, n, 255);
    sauver("ch8_freeman", fr);

    ImageEntiere *dt = transformee_distance(bin, 8);
    ImageReelle *dr = image_reelle_creer(dt->largeur, dt->hauteur);
    for (int i = 0; i < dt->largeur * dt->hauteur; i++) dr->pixels[i] = (float)dt->pixels[i];
    sauver("ch8_transformee_distance", reelle_vers_gris_normalise(dr));
    image_reelle_liberer(dr);
    image_entiere_liberer(dt);

    ElementStructurant *croix = es_croix(), *carre = es_carre(5);
    ImageGris *bruite = bruit_poivre_sel(bin, 0.05, 9);    /* bruit sur l'image binaire */
    for (int i = 0; i < bruite->largeur * bruite->hauteur; i++) bruite->pixels[i] = bruite->pixels[i] ? 1 : 0;
    sauver_bin("ch8_binaire_bruitee", image_gris_copier(bruite));
    sauver_bin("ch8_erosion", erosion(bin, carre));
    sauver_bin("ch8_dilatation", dilatation(bin, carre));
    sauver_bin("ch8_ouverture", ouverture(bruite, croix));
    sauver_bin("ch8_fermeture", fermeture(bruite, croix));
    sauver_bin("ch8_gradient_interne", gradient_interne(bin, croix));
    sauver_bin("ch8_gradient_externe", gradient_externe(bin, croix));
    sauver_bin("ch8_gradient_morpho", gradient_morphologique(bin, croix));
    sauver_bin("ch8_sans_petites", supprimer_petites_composantes(bruite, 30, 8));
    sauver_bin("ch8_trous_bouches", boucher_trous(bruite));
    sauver("ch8_erosion_gris", erosion_gris(img, carre));
    Gradient g = gradient(img, GRAD_SOBEL);
    sauver_bin("ch8_hysteresis", seuillage_hysteresis(g.norme, 60, 200));
    gradient_liberer(&g);
    es_liberer(croix);
    es_liberer(carre);
    image_gris_liberer(bruite);
    image_gris_liberer(bin);
}

static void demo_ch9(void)
{
    titre("Chapitre 9 : Texture");
    /* exemple classique : image 4x4 a 4 niveaux */
    unsigned char ex[16] = { 0, 0, 1, 1,  0, 0, 1, 1,  0, 2, 2, 2,  2, 2, 3, 3 };
    /* On multiplie par 64 pour que la reduction 256 -> Ng=4 niveaux redonne 0..3 */
    for (int i = 0; i < 16; i++) ex[i] = (unsigned char)(ex[i] * 64);
    ImageGris petit = { 4, 4, ex };
    long M4[16];
    cooccurrence_comptes(&petit, 4, 1, 0, M4);    /* distance 1, direction 0 degre */
    printf("Co-occurrence (d=1, 0 deg) de l'image 4x4 :\n");
    for (int i = 0; i < 4; i++) printf("   %ld %ld %ld %ld\n", M4[i * 4], M4[i * 4 + 1], M4[i * 4 + 2], M4[i * 4 + 3]);

    ImageGris *t[3];
    t[0] = generer_sinus(64, 64, 8, 0);      /* rayures verticales fines */
    t[1] = generer_sinus(64, 64, 16, 90);    /* rayures horizontales larges */
    ImageGris *uni = generer_bimodale(64, 64, 128, 128, 0, 1);   /* image uniforme 128 */
    t[2] = bruit_gaussien(uni, 50, 2);                            /* texture aleatoire  */
    image_gris_liberer(uni);
    const char *noms[3] = { "rayures_verticales", "rayures_horizontales", "aleatoire" };
    double vec[3][32];
    for (int k = 0; k < 3; k++) {
        StatsPremierOrdre s = stats_premier_ordre(t[k], 0, 0, 0, 0);
        Cooccurrence *c = cooccurrence(t[k], 16, 1, 0, 1);
        ParamsHaralick p = haralick(c);
        printf("%-22s moy %.1f var %.0f skew %.2f kurt %.2f | contraste %.2f energie %.3f entropie %.2f mdi %.3f\n",
               noms[k], s.moyenne, s.variance, s.skewness, s.kurtosis, p.contraste, p.energie, p.entropie, p.mdi);
        cooccurrence_liberer(c);
        caracteristiques_gabor(t[k], 2, 4, vec[k]);
        char nom[64];
        snprintf(nom, sizeof nom, "ch9_texture_%s", noms[k]);
        sauver(nom, image_gris_copier(t[k]));
    }
    for (int a = 0; a < 3; a++)
        for (int b = a + 1; b < 3; b++)
            printf("Distance Gabor %s <-> %s : %.1f\n", noms[a], noms[b], distance_euclidienne_vecteurs(vec[a], vec[b], 16));
    ImageReelle *r = reponse_gabor(t[0], 4, 0, 0.125);
    sauver("ch9_gabor_reponse", reelle_vers_gris_normalise(r));
    image_reelle_liberer(r);
    for (int k = 0; k < 3; k++) image_gris_liberer(t[k]);
}

static void demo_ch10(const ImageGris *img)
{
    titre("Chapitre 10 : Chaine complete");
    ResultatChaine r = chaine_complete(img, 1, 50, stdout);
    sauver("ch10_pretraitee", image_gris_copier(r.pretraitee));
    sauver_bin("ch10_segmentee", image_gris_copier(r.segmentee));
    sauver_bin("ch10_nettoyee", image_gris_copier(r.nettoyee));
    sauver("ch10_objets", etiquettes_en_image(r.etiquettes));
    chaine_liberer(&r);
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        snprintf(dossier, sizeof dossier, "%s", argv[1]);
    } else {
        dossier_creer("resultats");          /* dossier parent par defaut */
    }
    if (dossier_creer(dossier) != 0) return 1;

    ImageGris *img = NULL;
    if (argc > 2) img = image_charger_gris(argv[2]);
    if (!img) img = generer_formes(256, 256, 10, 1);   /* image de test par defaut */

    demo_ch1(img);
    demo_ch2(img);
    demo_ch3(img);
    demo_ch4(img);
    demo_ch5(img);
    demo_ch6(img);
    demo_ch7();
    demo_ch8(img);
    demo_ch9();
    demo_ch10(img);

    image_gris_liberer(img);
    printf("\nResultats ecrits dans le dossier '%s'.\n", dossier);
    return 0;
}
