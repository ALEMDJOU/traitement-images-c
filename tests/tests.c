/**
 * @file tests.c
 * @brief Tests unitaires : verifient sur des cas simples (calculables a la main)
 *        que les fonctions donnent les resultats attendus par le cours.
 */
#include "traitement_images.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int nb_tests = 0, nb_echecs = 0;

/* Macro de verification : affiche OK ou ECHEC avec la condition testee */
#define VERIFIE(cond, msg) do {                                        \
        nb_tests++;                                                    \
        if (cond) printf("  [OK]    %s\n", msg);                       \
        else { nb_echecs++; printf("  [ECHEC] %s  (%s)\n", msg, #cond); } \
    } while (0)

/* Cree une petite image a partir d'un tableau */
static ImageGris *depuis(int l, int h, const unsigned char *v)
{
    ImageGris *img = image_gris_creer(l, h);
    memcpy(img->pixels, v, (size_t)l * h);
    return img;
}

static void test_ch1(void)
{
    printf("Chapitre 1\n");
    VERIFIE(taille_en_bits(512, 512, 8) == 2097152, "b = M x N x K = 512*512*8");
    unsigned char v[4] = { 0, 100, 200, 255 };
    ImageGris *img = depuis(4, 1, v), *q = quantifier(img, 1);
    VERIFIE(q->pixels[0] == 0 && q->pixels[1] == 0 && q->pixels[2] == 255 && q->pixels[3] == 255, "quantification 1 bit");
    image_gris_liberer(q);
    pgm_ecrire("test_tmp.pgm", img);
    ImageGris *r = pgm_lire("test_tmp.pgm");
    VERIFIE(r && memcmp(r->pixels, v, 4) == 0, "ecriture puis relecture PGM identiques");
    image_gris_liberer(r);
    remove("test_tmp.pgm");
    ImageGris *z = image_gris_extraire(img, 2, 0, 3, 1);
    VERIFIE(z->pixels[0] == 200 && z->pixels[1] == 255 && z->pixels[2] == 0, "extraction de zone (hors image = 0)");
    image_gris_liberer(z);
    image_gris_liberer(img);
    /* generateur pseudo-aleatoire : meme graine -> meme suite */
    Alea a, b;
    alea_init(&a, 42);
    alea_init(&b, 42);
    int identiques = 1;
    for (int i = 0; i < 100; i++) identiques &= alea_uniforme(&a) == alea_uniforme(&b);
    VERIFIE(identiques, "generateur aleatoire reproductible");
}

static void test_ch2(void)
{
    printf("Chapitre 2\n");
    unsigned char v[4] = { 50, 100, 100, 150 };
    ImageGris *img = depuis(2, 2, v);
    long H[256];
    histogramme(img, H);
    VERIFIE(H[100] == 2 && H[50] == 1 && H[150] == 1, "histogramme H(100)=2");
    VERIFIE(fabs(luminance(img) - 100) < 1e-9, "luminance = 100");
    VERIFIE(fabs(contraste_ecart_type(img) - sqrt(1250)) < 1e-9, "ecart-type = sqrt(1250)");
    ImageGris *e = etirement_lineaire(img);
    VERIFIE(e->pixels[0] == 0 && e->pixels[3] == 255 && e->pixels[1] == 128, "etirement : 50->0, 100->128, 150->255");
    image_gris_liberer(e);
    ImageGris *eq = egalisation_histogramme(img);
    VERIFIE(eq->pixels[0] == 64 && eq->pixels[1] == 191 && eq->pixels[3] == 255, "egalisation : C(50)=0.25 -> 64, C(100)=0.75 -> 191");
    image_gris_liberer(eq);
    ImageGris *a = image_addition(img, img);
    VERIFIE(a->pixels[3] == 255 && a->pixels[0] == 100, "addition saturee min(f+g,255)");
    image_gris_liberer(a);
    ImageGris *z = zoom_plus_proche_voisin(img, 2);
    VERIFIE(z->largeur == 4 && PIX(z, 1, 1) == 50 && PIX(z, 2, 0) == 100, "zoom PPV x2 (copie des lignes/colonnes)");
    image_gris_liberer(z);
    double x[4] = { 12, 14, 15, 17 }, y[8];
    interpolation_1d_x2(x, 4, y, 0);
    VERIFIE(fabs(y[1] - 13) < 1e-9 && fabs(y[7] - 18) < 1e-9, "interpolation lineaire 1D (+ extrapolation 2xN - xN-1)");
    image_gris_liberer(img);
}

static void test_ch3(void)
{
    printf("Chapitre 3\n");
    unsigned char v[9] = { 30, 10, 20, 10, 250, 20, 25, 10, 30 };
    ImageGris *img = depuis(3, 3, v);
    ImageGris *m = filtre_median(img, 3);
    VERIFIE(PIX(m, 1, 1) == 20, "mediane du voisinage du cours = 20");
    image_gris_liberer(m);
    Noyau *k = noyau_moyenneur(3);
    ImageGris *c = convolution(img, k, BORD_MIROIR);
    VERIFIE(PIX(c, 1, 1) == 45, "moyenne du voisinage du cours = 45");
    image_gris_liberer(c);
    noyau_liberer(k);
    Noyau *g = noyau_gaussien_cours_5x5();
    double s = 0;
    for (int i = 0; i < 25; i++) s += g->coef[i];
    VERIFIE(fabs(s - 1) < 1e-9 && fabs(g->coef[12] - 10.0 / 98) < 1e-12, "noyau gaussien du cours normalise par 98");
    noyau_liberer(g);
    image_gris_liberer(img);
}

static void test_ch4(void)
{
    printf("Chapitre 4\n");
    Complexe x[8], X[8], Y[8];
    for (int i = 0; i < 8; i++) { x[i].re = i * i - 3; x[i].im = 0; }
    dft_1d(x, X, 8, -1);
    memcpy(Y, x, sizeof Y);
    fft_1d(Y, 8, -1);
    double err = 0;
    for (int i = 0; i < 8; i++) err += fabs(X[i].re - Y[i].re) + fabs(X[i].im - Y[i].im);
    VERIFIE(err < 1e-9, "FFT 1D = DFT naive");
    ImageGris *img = generer_formes(64, 64, 10, 3);
    ImageComplexe *F = fft_2d(img);
    double s = 0;
    for (int i = 0; i < 64 * 64; i++) s += img->pixels[i];
    VERIFIE(fabs(F->pixels[0].re - s) < 1e-6, "F(0,0) = somme des pixels (composante continue)");
    ImageReelle *r = fft_2d_inverse(F, 64, 64);
    double e = 0;
    for (int i = 0; i < 64 * 64; i++) e = fmax(e, fabs(r->pixels[i] - img->pixels[i]));
    VERIFIE(e < 1e-3, "FFT inverse(FFT(image)) = image");
    image_reelle_liberer(r);
    image_complexe_liberer(F);
    image_gris_liberer(img);
}

static void test_ch5(void)
{
    printf("Chapitre 5\n");
    /* marche verticale : gauche 0, droite 100 */
    ImageGris *img = image_gris_creer(8, 8);
    for (int y = 0; y < 8; y++) for (int x = 4; x < 8; x++) PIX(img, x, y) = 100;
    Gradient g = gradient(img, GRAD_SOBEL);
    VERIFIE(fabs(PIX(g.gx, 4, 4) - 400) < 1e-6 && fabs(PIX(g.gy, 4, 4)) < 1e-6, "Sobel : gx = 4*100 sur une marche verticale, gy = 0");
    VERIFIE(fabs(PIX(g.direction, 4, 4)) < 1e-6, "direction du gradient = 0 (horizontale)");
    gradient_liberer(&g);
    ImageReelle *lap = laplacien(img, 0);
    VERIFIE(PIX(lap, 3, 4) > 0 && PIX(lap, 4, 4) < 0, "Laplacien change de signe sur le contour");
    image_reelle_liberer(lap);
    image_gris_liberer(img);
    /* rampe lisse (aucun contour net) : le LoG calcule en reels ne doit pas creer de faux contours */
    ImageGris *rampe = image_gris_creer(64, 64);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) PIX(rampe, x, y) = (unsigned char)(x * 3);
    ImageReelle *lr = laplacien_de_gaussienne(rampe, 2.0);
    ImageGris *pz = passages_par_zero(lr, 0.5);
    long nb = 0;
    for (int y = 8; y < 56; y++) for (int x = 8; x < 56; x++) nb += PIX(pz, x, y) != 0;
    VERIFIE(nb == 0, "LoG : aucun faux passage par zero sur une rampe lisse");
    image_gris_liberer(pz);
    image_reelle_liberer(lr);
    image_gris_liberer(rampe);
    ImageGris *d = image_gris_creer(50, 50);
    for (int x = 0; x < 50; x++) PIX(d, x, 20) = 255;   /* droite y = 20 */
    Hough *h = hough_droites(d, 180);
    Droite dr;
    hough_meilleures_droites(h, &dr, 1, 10);
    VERIFIE(fabs(fabs(dr.rho) - 20) < 1.01 && fabs(fabs(dr.theta) - M_PI / 2) < 0.05, "Hough retrouve y = 20 (rho=20, theta=90)");
    hough_liberer(h);
    image_gris_liberer(d);
}

static void test_ch6(void)
{
    printf("Chapitre 6\n");
    ImageGris *bi = generer_bimodale(100, 100, 60, 180, 10, 1);
    int T = seuil_otsu(bi);
    VERIFIE(T > 90 && T < 150, "Otsu entre les deux modes (60 et 180)");
    int Ti = seuil_iteratif(bi);
    VERIFIE(abs(Ti - T) < 15, "seuil iteratif proche d'Otsu");
    ImageEntiere *e = image_entiere_creer(100, 100);
    double c[2];
    kmoyennes_gris(bi, 2, e, c, 100);
    double lo = fmin(c[0], c[1]), hi = fmax(c[0], c[1]);
    VERIFIE(fabs(lo - 60) < 5 && fabs(hi - 180) < 5, "k-moyennes (k=2) : centres ~ 60 et 180");
    image_entiere_liberer(e);
    ImageGris *m = image_gris_creer(100, 100);
    long n = croissance_region(bi, 50, 50, 40, m);
    long attendu = 0;
    for (int y = 0; y < 100; y++) for (int x = 0; x < 100; x++) attendu += (x - 50) * (x - 50) + (y - 50) * (y - 50) < 900;
    VERIFIE(labs(n - attendu) < attendu / 20, "croissance de region ~ aire du disque");
    image_gris_liberer(m);
    image_gris_liberer(bi);
}

static void test_ch7(void)
{
    printf("Chapitre 7\n");
    double t, s, v;
    rvb_vers_tsv(0, 255, 0, &t, &s, &v);
    VERIFIE(fabs(t - 120) < 1e-9 && fabs(s - 1) < 1e-9 && fabs(v - 1) < 1e-9, "vert pur -> T=120, S=1, V=1");
    unsigned char r, g, b;
    tsv_vers_rvb(30, 0.5, 0.8, &r, &g, &b);
    rvb_vers_tsv(r, g, b, &t, &s, &v);
    VERIFIE(fabs(t - 30) < 1.5 && fabs(s - 0.5) < 0.01, "TSV -> RVB -> TSV (aller-retour)");
    double L, a, bb;
    rvb_vers_lab(255, 255, 255, &L, &a, &bb);
    VERIFIE(fabs(L - 100) < 0.1 && fabs(a) < 0.1 && fabs(bb) < 0.1, "blanc -> Lab(100,0,0)");
}

static void test_ch8(void)
{
    printf("Chapitre 8\n");
    VERIFIE(distance_d4(0, 0, 3, 2) == 5 && distance_d8(0, 0, 3, 2) == 3, "D4 = 5, D8 = 3");
    /* deux carres qui se touchent par un coin : 2 objets en 4-connexite, 1 en 8 */
    unsigned char v[16] = { 1, 1, 0, 0,  1, 1, 0, 0,  0, 0, 1, 1,  0, 0, 1, 1 };
    ImageGris *b = depuis(4, 4, v);
    ImageEntiere *e = image_entiere_creer(4, 4);
    VERIFIE(etiquetage_parcours(b, 4, e) == 2, "etiquetage 4-connexite : 2 objets");
    VERIFIE(etiquetage_parcours(b, 8, e) == 1, "etiquetage 8-connexite : 1 objet");
    VERIFIE(etiquetage_union_find(b, 4, e) == 2 && etiquetage_union_find(b, 8, e) == 1, "union-find : memes resultats");
    image_entiere_liberer(e);
    image_gris_liberer(b);
    /* spirale : l'etiquetage doit trouver 1 seul objet */
    ImageGris *sp = image_gris_creer(9, 9);
    const char *dessin[9] = { "#########", "........#", "######..#", "#....#..#", "#.##.#..#",
                              "#..#....#", "####.####", "........#", "#########" };
    for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) PIX(sp, x, y) = dessin[y][x] == '#';
    e = image_entiere_creer(9, 9);
    int n1 = etiquetage_parcours(sp, 4, e), n2 = etiquetage_union_find(sp, 4, e);
    VERIFIE(n1 == n2, "spirale : parcours iteratifs = union-find");
    image_entiere_liberer(e);
    image_gris_liberer(sp);
    /* carre 2x2 : Freeman = 0,6,4,2 (E,S,O,N sens horaire) */
    ImageGris *c = image_gris_creer(4, 4);
    PIX(c, 1, 1) = PIX(c, 2, 1) = PIX(c, 1, 2) = PIX(c, 2, 2) = 1;
    int codes[16], x0, y0, n = code_freeman(c, &x0, &y0, codes, 16);
    VERIFIE(n == 4 && codes[0] == 0 && codes[1] == 6 && codes[2] == 4 && codes[3] == 2, "Freeman d'un carre 2x2 = 0 6 4 2");
    ElementStructurant *croix = es_croix();
    ImageGris *er = erosion(c, croix), *di = dilatation(c, croix);
    long ner = 0, ndi = 0;
    for (int i = 0; i < 16; i++) { ner += er->pixels[i]; ndi += di->pixels[i]; }
    VERIFIE(ner == 0 && ndi == 12, "erosion du carre 2x2 (croix) = vide ; dilatation = 12 pixels");
    image_gris_liberer(er);
    image_gris_liberer(di);
    es_liberer(croix);
    image_gris_liberer(c);

    /* deux disques de rayon 12 qui se chevauchent : 1 composante, mais 2 objets apres separation */
    ImageGris *d = image_gris_creer(60, 30);
    for (int y = 0; y < 30; y++)
        for (int x = 0; x < 60; x++) {
            int d1 = (x - 18) * (x - 18) + (y - 15) * (y - 15);
            int d2 = (x - 40) * (x - 40) + (y - 15) * (y - 15);
            PIX(d, x, y) = (d1 <= 144 || d2 <= 144);
        }
    ImageEntiere *ed = image_entiere_creer(60, 30);
    ElementStructurant *disque = es_disque(7);
    VERIFIE(etiquetage_union_find(d, 8, ed) == 1, "deux disques qui se touchent : 1 composante connexe");
    int ns = separer_par_marqueurs(d, disque, ed);
    VERIFIE(ns == 2 && PIX(ed, 18, 15) != PIX(ed, 40, 15) && PIX(ed, 8, 15) == PIX(ed, 18, 15),
            "separation par marqueurs : 2 objets, chaque disque entierement etiquete");
    es_liberer(disque);
    image_entiere_liberer(ed);
    image_gris_liberer(d);
}

static void test_ch9(void)
{
    printf("Chapitre 9\n");
    unsigned char v[16] = { 0, 0, 1, 1,  0, 0, 1, 1,  0, 2, 2, 2,  2, 2, 3, 3 };
    for (int i = 0; i < 16; i++) v[i] *= 64;
    ImageGris *img = depuis(4, 4, v);
    long M[16];
    cooccurrence_comptes(img, 4, 1, 0, M);
    VERIFIE(M[0] == 2 && M[1] == 2 && M[2 * 4 + 2] == 3 && M[2 * 4 + 3] == 1 && M[3 * 4 + 3] == 1,
            "co-occurrence d=1, 0 deg de l'exemple classique 4x4");
    Cooccurrence *c = cooccurrence(img, 4, 1, 0, 0);
    ParamsHaralick p = haralick(c);
    VERIFIE(p.energie > 0 && p.energie <= 1 && p.mdi > 0 && p.mdi <= 1, "parametres de Haralick dans les bornes");
    cooccurrence_liberer(c);
    StatsPremierOrdre s = stats_premier_ordre(img, 0, 0, 0, 0);
    VERIFIE(s.variance > 0, "variance > 0");
    double h1[3] = { 0.5, 0.5, 0 }, h2[3] = { 0.5, 0.5, 0 };
    VERIFIE(distance_chi2(h1, h2, 3) == 0, "Chi2 d'histogrammes identiques = 0");
    image_gris_liberer(img);
}

static void test_ch10(void)
{
    printf("Chapitre 10\n");
    ImageGris *img = generer_formes(128, 128, 15, 4);
    ResultatChaine r = chaine_complete(img, 1, 30, NULL);
    VERIFIE(r.nb_objets == 3, "chaine complete : 3 objets (carre, disque, barre)");
    chaine_liberer(&r);
    image_gris_liberer(img);
}

int main(void)
{
    test_ch1(); test_ch2(); test_ch3(); test_ch4(); test_ch5();
    test_ch6(); test_ch7(); test_ch8(); test_ch9(); test_ch10();
    printf("\n%d tests, %d echec(s)\n", nb_tests, nb_echecs);
    return nb_echecs ? 1 : 0;
}
