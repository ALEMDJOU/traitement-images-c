/**
 * @file segmentation.c
 * @brief Chapitre 6 - Implementation des methodes de segmentation.
 */
#include "segmentation.h"
#include "traitement_base.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

/* ================================================================== */
/*  Seuillage                                                           */
/* ================================================================== */

ImageGris *seuillage(const ImageGris *img, int T)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) d->pixels[i] = img->pixels[i] >= T ? 1 : 0;
    return d;
}

ImageGris *multi_seuillage(const ImageGris *img, const int *seuils, int n)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    size_t np = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < np; i++) {
        int c = 0;
        while (c < n && img->pixels[i] >= seuils[c]) c++;   /* nombre de seuils depasses */
        d->pixels[i] = (unsigned char)c;
    }
    return d;
}

int seuil_moyenne(const ImageGris *img) { return (int)(luminance(img) + 0.5); }

int seuil_milieu_dynamique(const ImageGris *img)
{
    int mn, mx;
    dynamique(img, &mn, &mx);
    return (mn + mx) / 2;
}

int seuil_iteratif(const ImageGris *img)
{
    long H[256];
    histogramme(img, H);
    double T = luminance(img), ancien = -1;
    while (fabs(T - ancien) > 0.5) {         /* jusqu'a stabilisation */
        ancien = T;
        double s1 = 0, n1 = 0, s2 = 0, n2 = 0;
        for (int k = 0; k < 256; k++) {
            if (k < T) { s1 += (double)k * H[k]; n1 += H[k]; }
            else       { s2 += (double)k * H[k]; n2 += H[k]; }
        }
        double m1 = n1 ? s1 / n1 : 0, m2 = n2 ? s2 / n2 : 255;
        T = (m1 + m2) / 2;                    /* nouveau seuil = milieu des deux moyennes */
    }
    return (int)(T + 0.5);
}

int seuil_otsu_histogramme(const long H[256])
{
    double N = 0;
    for (int k = 0; k < 256; k++) N += H[k];
    if (N == 0) return 128;
    int meilleur = 0, dernier = 0;
    double sigma_w_min = DBL_MAX;
    /* On balaie toutes les valeurs de seuil T possibles */
    for (int T = 1; T < 256; T++) {
        double n1 = 0, s1 = 0, q1 = 0, n2 = 0, s2 = 0, q2 = 0;
        for (int k = 0; k < T; k++)   { n1 += H[k]; s1 += (double)k * H[k]; q1 += (double)k * k * H[k]; }
        for (int k = T; k < 256; k++) { n2 += H[k]; s2 += (double)k * H[k]; q2 += (double)k * k * H[k]; }
        if (n1 == 0 || n2 == 0) continue;
        double m1 = s1 / n1, m2 = s2 / n2;               /* moyennes mu1, mu2      */
        double v1 = q1 / n1 - m1 * m1;                    /* variances sigma1^2     */
        double v2 = q2 / n2 - m2 * m2;                    /* sigma2^2               */
        double P1 = n1 / N, P2 = n2 / N;                  /* proportions P1, P2     */
        double sigma_w = P1 * v1 + P2 * v2;               /* variance intra-classes */
        if (sigma_w < sigma_w_min - 1e-9) { sigma_w_min = sigma_w; meilleur = dernier = T; }
        else if (sigma_w <= sigma_w_min + 1e-9) dernier = T;   /* meme minimum : plateau */
    }
    /* Si les deux modes sont bien separes, tous les seuils situes dans le "creux"
     * vide de l'histogramme donnent le meme minimum : on prend le milieu du plateau. */
    return (meilleur + dernier) / 2;
}

int seuil_otsu(const ImageGris *img)
{
    long H[256];
    histogramme(img, H);
    return seuil_otsu_histogramme(H);
}

ImageGris *seuillage_adaptatif_blocs(const ImageGris *img, int tb, double variance_min)
{
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    int T_global = seuil_otsu(img);
    for (int by = 0; by < img->hauteur; by += tb)
        for (int bx = 0; bx < img->largeur; bx += tb) {
            int xf = bx + tb < img->largeur ? bx + tb : img->largeur;
            int yf = by + tb < img->hauteur ? by + tb : img->hauteur;
            /* statistiques du bloc */
            long H[256] = {0};
            double s = 0, q = 0, n = 0;
            for (int y = by; y < yf; y++)
                for (int x = bx; x < xf; x++) {
                    int v = PIX(img, x, y);
                    H[v]++; s += v; q += (double)v * v; n++;
                }
            double m = s / n, var = q / n - m * m;
            int T;
            if (var > variance_min) T = seuil_otsu_histogramme(H);   /* bloc bimodal : seuil propre */
            else T = (m >= T_global) ? 0 : 256;                       /* bloc uniforme : tout objet ou tout fond */
            for (int y = by; y < yf; y++)
                for (int x = bx; x < xf; x++) PIX(d, x, y) = PIX(img, x, y) >= T ? 1 : 0;
        }
    return d;
}

ImageGris *seuillage_local_moyenne(const ImageGris *img, int taille, int C)
{
    int L = img->largeur, H = img->hauteur, r = taille / 2;
    /* Image integrale : S(x,y) = somme des pixels du rectangle [0,x[ x [0,y[ ;
     * la somme d'une fenetre se calcule alors en 4 acces (O(1)). */
    double *S = calloc((size_t)(L + 1) * (H + 1), sizeof(double));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++)
            S[(y + 1) * (L + 1) + x + 1] = PIX(img, x, y) + S[y * (L + 1) + x + 1]
                                         + S[(y + 1) * (L + 1) + x] - S[y * (L + 1) + x];
    ImageGris *d = image_gris_creer(L, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            int x0 = x - r < 0 ? 0 : x - r, x1 = x + r + 1 > L ? L : x + r + 1;
            int y0 = y - r < 0 ? 0 : y - r, y1 = y + r + 1 > H ? H : y + r + 1;
            double somme = S[y1 * (L + 1) + x1] - S[y0 * (L + 1) + x1] - S[y1 * (L + 1) + x0] + S[y0 * (L + 1) + x0];
            double moy = somme / ((x1 - x0) * (y1 - y0));
            PIX(d, x, y) = PIX(img, x, y) >= moy - C ? 1 : 0;
        }
    free(S);
    return d;
}

/* ================================================================== */
/*  k-moyennes                                                          */
/* ================================================================== */

int kmoyennes_gris(const ImageGris *img, int k, ImageEntiere *etiq, double *centres, int iter_max)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    /* 1. Initialisation : centres repartis uniformement dans la dynamique */
    int mn, mx;
    dynamique(img, &mn, &mx);
    for (int c = 0; c < k; c++) centres[c] = mn + (mx - mn) * (c + 0.5) / k;

    double *somme = malloc(k * sizeof(double));
    long *compte = malloc(k * sizeof(long));
    int it;
    for (it = 0; it < iter_max; it++) {
        int change = 0;
        /* 3. Affectation de chaque pixel au centre le plus proche */
        for (size_t i = 0; i < n; i++) {
            int best = 0;
            double dmin = fabs(img->pixels[i] - centres[0]);
            for (int c = 1; c < k; c++) {
                double dd = fabs(img->pixels[i] - centres[c]);
                if (dd < dmin) { dmin = dd; best = c; }
            }
            if (etiq->pixels[i] != best) { change++; etiq->pixels[i] = best; }
        }
        /* 2. Recalcul des centres = moyenne des pixels de chaque groupe */
        memset(somme, 0, k * sizeof(double));
        memset(compte, 0, k * sizeof(long));
        for (size_t i = 0; i < n; i++) { somme[etiq->pixels[i]] += img->pixels[i]; compte[etiq->pixels[i]]++; }
        for (int c = 0; c < k; c++) if (compte[c]) centres[c] = somme[c] / compte[c];
        /* 4. Arret lorsque les groupes sont constants */
        if (it > 0 && change == 0) break;
    }
    free(somme);
    free(compte);
    return it + 1;
}

int kmoyennes_rvb(const ImageRVB *img, int k, ImageEntiere *etiq, double *centres, int iter_max)
{
    size_t n = (size_t)img->largeur * img->hauteur;
    /* Initialisation : k pixels pris regulierement dans l'image */
    for (int c = 0; c < k; c++) {
        size_t p = (size_t)((c + 0.5) * n / k);
        for (int j = 0; j < 3; j++) centres[3 * c + j] = img->pixels[3 * p + j];
    }
    double *somme = malloc(3 * k * sizeof(double));
    long *compte = malloc(k * sizeof(long));
    int it;
    for (it = 0; it < iter_max; it++) {
        long change = 0;
        for (size_t i = 0; i < n; i++) {
            int best = 0;
            double dmin = DBL_MAX;
            for (int c = 0; c < k; c++) {
                double d = 0;
                for (int j = 0; j < 3; j++) {      /* distance euclidienne au carre dans RVB */
                    double e = img->pixels[3 * i + j] - centres[3 * c + j];
                    d += e * e;
                }
                if (d < dmin) { dmin = d; best = c; }
            }
            if (etiq->pixels[i] != best) { change++; etiq->pixels[i] = best; }
        }
        memset(somme, 0, 3 * k * sizeof(double));
        memset(compte, 0, k * sizeof(long));
        for (size_t i = 0; i < n; i++) {
            int c = etiq->pixels[i];
            for (int j = 0; j < 3; j++) somme[3 * c + j] += img->pixels[3 * i + j];
            compte[c]++;
        }
        for (int c = 0; c < k; c++)
            if (compte[c]) for (int j = 0; j < 3; j++) centres[3 * c + j] = somme[3 * c + j] / compte[c];
        if (it > 0 && change == 0) break;
    }
    free(somme);
    free(compte);
    return it + 1;
}

ImageGris *kmoyennes_reconstruire(const ImageEntiere *etiq, const double *centres)
{
    ImageGris *d = image_gris_creer(etiq->largeur, etiq->hauteur);
    size_t n = (size_t)etiq->largeur * etiq->hauteur;
    for (size_t i = 0; i < n; i++) d->pixels[i] = sature(centres[etiq->pixels[i]]);
    return d;
}

/* ================================================================== */
/*  Division - fusion (quadtree)                                        */
/* ================================================================== */

/** Feuille du quadtree : un bloc homogene. */
typedef struct { int x, y, l, h; double moyenne; long n; } Bloc;

typedef struct { Bloc *t; int n, cap; } ListeBlocs;

static void ajouter_bloc(ListeBlocs *lb, Bloc b)
{
    if (lb->n == lb->cap) { lb->cap = lb->cap ? 2 * lb->cap : 64; lb->t = realloc(lb->t, lb->cap * sizeof(Bloc)); }
    lb->t[lb->n++] = b;
}

/* Phase 1 : DIVISION recursive (split) */
static void diviser(const ImageGris *img, int x, int y, int l, int h, double seuil, int tmin, ListeBlocs *lb)
{
    double s = 0, q = 0;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + l; i++) { double v = PIX(img, i, j); s += v; q += v * v; }
    long n = (long)l * h;
    double m = s / n, et = sqrt(fmax(0, q / n - m * m));
    /* Predicat d'homogeneite : ecart-type <= seuil (ou bloc trop petit pour etre divise) */
    if (et <= seuil || l <= tmin || h <= tmin) {
        Bloc b = { x, y, l, h, m, n };
        ajouter_bloc(lb, b);
        return;
    }
    int l2 = l / 2, h2 = h / 2;           /* division en 4 sous-blocs */
    diviser(img, x,      y,      l2,     h2,     seuil, tmin, lb);
    diviser(img, x + l2, y,      l - l2, h2,     seuil, tmin, lb);
    diviser(img, x,      y + h2, l2,     h - h2, seuil, tmin, lb);
    diviser(img, x + l2, y + h2, l - l2, h - h2, seuil, tmin, lb);
}

/* Union-Find (ensembles disjoints) pour la fusion des regions */
static int uf_trouver(int *p, int i) { while (p[i] != i) { p[i] = p[p[i]]; i = p[i]; } return i; }

int division_fusion(const ImageGris *img, double seuil_div, double seuil_fus, int tmin, ImageEntiere *etiq)
{
    ListeBlocs lb = { NULL, 0, 0 };
    diviser(img, 0, 0, img->largeur, img->hauteur, seuil_div, tmin, &lb);

    /* carte : numero de bloc de chaque pixel */
    for (int b = 0; b < lb.n; b++)
        for (int j = lb.t[b].y; j < lb.t[b].y + lb.t[b].h; j++)
            for (int i = lb.t[b].x; i < lb.t[b].x + lb.t[b].l; i++) PIX(etiq, i, j) = b;

    /* Phase 2 : FUSION (merge) - regions = ensembles de blocs ; on memorise la
     * somme et le nombre de pixels de chaque region pour calculer sa moyenne. */
    int *parent = malloc(lb.n * sizeof(int));
    double *somme = malloc(lb.n * sizeof(double));
    long *nb = malloc(lb.n * sizeof(long));
    for (int b = 0; b < lb.n; b++) { parent[b] = b; somme[b] = lb.t[b].moyenne * lb.t[b].n; nb[b] = lb.t[b].n; }

    int fusion = 1;
    while (fusion) {                     /* on repete tant qu'on fusionne quelque chose */
        fusion = 0;
        for (int y = 0; y < img->hauteur; y++)
            for (int x = 0; x < img->largeur; x++) {
                int a = uf_trouver(parent, PIX(etiq, x, y));
                int voisins[2][2] = { { x + 1, y }, { x, y + 1 } };     /* adjacence 4 */
                for (int v = 0; v < 2; v++) {
                    int xv = voisins[v][0], yv = voisins[v][1];
                    if (xv >= img->largeur || yv >= img->hauteur) continue;
                    int b = uf_trouver(parent, PIX(etiq, xv, yv));
                    if (a == b) continue;
                    double ma = somme[a] / nb[a], mb = somme[b] / nb[b];
                    if (fabs(ma - mb) < seuil_fus) {            /* regions adjacentes semblables */
                        parent[b] = a;
                        somme[a] += somme[b];
                        nb[a] += nb[b];
                        fusion = 1;
                    }
                }
            }
    }
    /* renumerotation compacte des regions 0..R-1 */
    int *num = malloc(lb.n * sizeof(int));
    for (int b = 0; b < lb.n; b++) num[b] = -1;
    int R = 0;
    size_t n = (size_t)img->largeur * img->hauteur;
    for (size_t i = 0; i < n; i++) {
        int r = uf_trouver(parent, etiq->pixels[i]);
        if (num[r] < 0) num[r] = R++;
        etiq->pixels[i] = num[r];
    }
    free(num); free(parent); free(somme); free(nb); free(lb.t);
    return R;
}

/* ================================================================== */
/*  Croissance de regions                                               */
/* ================================================================== */

long croissance_region(const ImageGris *img, int x0, int y0, double seuil, ImageGris *masque)
{
    int L = img->largeur, H = img->hauteur;
    memset(masque->pixels, 0, (size_t)L * H);
    int *file = malloc(sizeof(int) * (size_t)L * H);    /* file FIFO des pixels a examiner */
    int debut = 0, fin = 0;
    file[fin++] = y0 * L + x0;
    PIX(masque, x0, y0) = 1;
    double somme = PIX(img, x0, y0);
    long n = 1;
    static const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (debut < fin) {
        int p = file[debut++], x = p % L, y = p / L;
        for (int v = 0; v < 4; v++) {
            int xv = x + dx[v], yv = y + dy[v];
            if (xv < 0 || yv < 0 || xv >= L || yv >= H || PIX(masque, xv, yv)) continue;
            /* critere d'appartenance : proche de la moyenne courante de la region */
            if (fabs(PIX(img, xv, yv) - somme / n) <= seuil) {
                PIX(masque, xv, yv) = 1;
                somme += PIX(img, xv, yv);
                n++;
                file[fin++] = yv * L + xv;
            }
        }
    }
    free(file);
    return n;
}

void croissance_multi_germes(const ImageGris *img, const int *gx, const int *gy, int n,
                             double seuil, ImageEntiere *etiq)
{
    size_t np = (size_t)img->largeur * img->hauteur;
    memset(etiq->pixels, 0, np * sizeof(int));
    ImageGris *m = image_gris_creer(img->largeur, img->hauteur);
    for (int g = 0; g < n; g++) {
        croissance_region(img, gx[g], gy[g], seuil, m);
        for (size_t i = 0; i < np; i++)
            if (m->pixels[i] && etiq->pixels[i] == 0) etiq->pixels[i] = g + 1;  /* premier arrive, premier servi */
    }
    image_gris_liberer(m);
}

/* ================================================================== */
/*  Affichage des etiquettes                                            */
/* ================================================================== */

ImageGris *etiquettes_en_image(const ImageEntiere *etiq)
{
    size_t n = (size_t)etiq->largeur * etiq->hauteur;
    int mx = 0;
    for (size_t i = 0; i < n; i++) if (etiq->pixels[i] > mx) mx = etiq->pixels[i];
    ImageGris *d = image_gris_creer(etiq->largeur, etiq->hauteur);
    for (size_t i = 0; i < n; i++) d->pixels[i] = mx ? (unsigned char)(etiq->pixels[i] * 255 / mx) : 0;
    return d;
}

ImageGris *etiquettes_moyenne(const ImageEntiere *etiq, const ImageGris *img)
{
    size_t n = (size_t)etiq->largeur * etiq->hauteur;
    int mx = 0;
    for (size_t i = 0; i < n; i++) if (etiq->pixels[i] > mx) mx = etiq->pixels[i];
    double *s = calloc(mx + 1, sizeof(double));
    long *c = calloc(mx + 1, sizeof(long));
    for (size_t i = 0; i < n; i++) { s[etiq->pixels[i]] += img->pixels[i]; c[etiq->pixels[i]]++; }
    ImageGris *d = image_gris_creer(etiq->largeur, etiq->hauteur);
    for (size_t i = 0; i < n; i++) d->pixels[i] = sature(s[etiq->pixels[i]] / c[etiq->pixels[i]]);
    free(s);
    free(c);
    return d;
}
