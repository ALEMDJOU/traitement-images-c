/**
 * @file binaire.c
 * @brief Chapitre 8 - Implementation des traitements d'images binaires.
 */
#include "binaire.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Deplacements des 8 directions de Freeman (y vers le bas) : 0=E,1=NE,2=N,...,7=SE */
static const int FX[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
static const int FY[8] = { 0, -1, -1, -1, 0, 1, 1, 1 };

/* Lecture securisee : 0 hors de l'image */
static int val(const ImageGris *b, int x, int y)
{
    return (x >= 0 && y >= 0 && x < b->largeur && y < b->hauteur) ? PIX(b, x, y) != 0 : 0;
}

/* ================================================================== */
/*  Distances                                                           */
/* ================================================================== */

int distance_d4(int x, int y, int s, int t) { return abs(x - s) + abs(y - t); }
int distance_d8(int x, int y, int s, int t) { int a = abs(x - s), b = abs(y - t); return a > b ? a : b; }
double distance_euclidienne(int x, int y, int s, int t) { return sqrt((double)(x - s) * (x - s) + (double)(y - t) * (y - t)); }

ImageEntiere *transformee_distance(const ImageGris *bin, int connexite)
{
    int L = bin->largeur, H = bin->hauteur, INF = L + H + 1;
    ImageEntiere *d = image_entiere_creer(L, H);
    for (int i = 0; i < L * H; i++) d->pixels[i] = bin->pixels[i] ? INF : 0;
    /* passe avant (haut-gauche -> bas-droite) : voisins deja visites */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            int v = PIX(d, x, y);
            if (!v) continue;
            if (x > 0)     v = v < PIX(d, x - 1, y) + 1 ? v : PIX(d, x - 1, y) + 1;
            if (y > 0)     v = v < PIX(d, x, y - 1) + 1 ? v : PIX(d, x, y - 1) + 1;
            if (connexite == 8 && y > 0) {
                if (x > 0)     v = v < PIX(d, x - 1, y - 1) + 1 ? v : PIX(d, x - 1, y - 1) + 1;
                if (x < L - 1) v = v < PIX(d, x + 1, y - 1) + 1 ? v : PIX(d, x + 1, y - 1) + 1;
            }
            PIX(d, x, y) = v;
        }
    /* passe arriere (bas-droite -> haut-gauche) */
    for (int y = H - 1; y >= 0; y--)
        for (int x = L - 1; x >= 0; x--) {
            int v = PIX(d, x, y);
            if (!v) continue;
            if (x < L - 1) v = v < PIX(d, x + 1, y) + 1 ? v : PIX(d, x + 1, y) + 1;
            if (y < H - 1) v = v < PIX(d, x, y + 1) + 1 ? v : PIX(d, x, y + 1) + 1;
            if (connexite == 8 && y < H - 1) {
                if (x < L - 1) v = v < PIX(d, x + 1, y + 1) + 1 ? v : PIX(d, x + 1, y + 1) + 1;
                if (x > 0)     v = v < PIX(d, x - 1, y + 1) + 1 ? v : PIX(d, x - 1, y + 1) + 1;
            }
            PIX(d, x, y) = v;
        }
    return d;
}

/* ================================================================== */
/*  Codage de Freeman (suivi de contour de Moore)                       */
/* ================================================================== */

int code_freeman(const ImageGris *bin, int *xd, int *yd, int *codes, int max)
{
    /* 1) premier pixel objet en balayant de haut en bas, de gauche a droite */
    int x0 = -1, y0 = -1;
    for (int y = 0; y < bin->hauteur && x0 < 0; y++)
        for (int x = 0; x < bin->largeur; x++)
            if (PIX(bin, x, y)) { x0 = x; y0 = y; break; }
    if (x0 < 0) return 0;
    *xd = x0;
    *yd = y0;

    /* 2) Suivi de contour (algorithme de Moore), sens horaire a l'ecran.
     *    Les codes croissants tournent dans le sens trigonometrique a l'ecran
     *    (0=E, 2=N...) : pour tourner dans le sens horaire on DECREMENTE.
     *    A chaque pas, on commence la recherche un peu "a gauche" de la direction
     *    precedente (cote exterieur de l'objet), puis on balaie en sens horaire :
     *    le premier pixel objet rencontre est le suivant sur le contour. */
    int x = x0, y = y0, n = 0, premier = -1;
    int dir = 2;   /* direction fictive : la recherche debute en 3 (NO), puis 2,1,0 (E),7,... */
    for (;;) {
        int debut = (dir % 2 == 0) ? (dir + 1) % 8 : (dir + 2) % 8;
        int trouve = -1;
        for (int k = 0; k < 8; k++) {
            int d = (debut - k + 8) % 8;
            if (val(bin, x + FX[d], y + FY[d])) { trouve = d; break; }
        }
        if (trouve < 0) break;                       /* pixel isole : chaine vide */
        /* Critere d'arret (Jacob) : on est revenu au depart ET on repart dans
         * la meme direction qu'au premier pas -> le contour est boucle. */
        if (x == x0 && y == y0 && trouve == premier) break;
        if (premier < 0) premier = trouve;
        if (n < max) codes[n] = trouve;
        n++;
        x += FX[trouve];
        y += FY[trouve];
        dir = trouve;
        if (n > 4 * bin->largeur * bin->hauteur) break;   /* securite */
    }
    return n < max ? n : max;
}

void freeman_dessiner(ImageGris *img, int x, int y, const int *codes, int n, unsigned char v)
{
    if (x >= 0 && y >= 0 && x < img->largeur && y < img->hauteur) PIX(img, x, y) = v;
    for (int i = 0; i < n; i++) {
        x += FX[codes[i]];
        y += FY[codes[i]];
        if (x >= 0 && y >= 0 && x < img->largeur && y < img->hauteur) PIX(img, x, y) = v;
    }
}

double freeman_perimetre(const int *codes, int n)
{
    int pairs = 0, impairs = 0;
    for (int i = 0; i < n; i++) {
        if (codes[i] % 2) impairs++;   /* directions diagonales 1,3,5,7 */
        else              pairs++;     /* directions 0,2,4,6            */
    }
    return pairs + sqrt(2.0) * impairs;   /* deplacements diagonaux = sqrt(2) */
}

/* ================================================================== */
/*  Etiquetage par parcours successifs (methode du cours)               */
/* ================================================================== */

int etiquetage_parcours(const ImageGris *bin, int connexite, ImageEntiere *etiq)
{
    int L = bin->largeur, H = bin->hauteur;
    memset(etiq->pixels, 0, sizeof(int) * (size_t)L * H);
    int prochaine = 1;

    /* Premier parcours : voisins "haut" et "gauche" (+ diagonales hautes en 8-connexite) */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            if (!PIX(bin, x, y)) continue;
            int m = 0;
            int vx[4] = { x - 1, x, x - 1, x + 1 }, vy[4] = { y, y - 1, y - 1, y - 1 };
            int nv = connexite == 8 ? 4 : 2;
            for (int k = 0; k < nv; k++) {
                if (vx[k] < 0 || vy[k] < 0 || vx[k] >= L) continue;
                int e = PIX(etiq, vx[k], vy[k]);
                if (e && (!m || e < m)) m = e;          /* plus petite etiquette voisine */
            }
            PIX(etiq, x, y) = m ? m : prochaine++;     /* sinon : nouvelle etiquette */
        }

    /* Parcours suivants alternes (arriere puis avant...) jusqu'a stabilite :
     * chaque pixel prend le minimum entre son etiquette et celles de ses voisins */
    int change = 1, sens = -1;
    while (change) {
        change = 0;
        for (int i = 0; i < L * H; i++) {
            int p = sens < 0 ? L * H - 1 - i : i;
            int x = p % L, y = p / L;
            int e = etiq->pixels[p];
            if (!e) continue;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    if (!dx && !dy) continue;
                    if (connexite == 4 && dx && dy) continue;
                    int xv = x + dx, yv = y + dy;
                    if (xv < 0 || yv < 0 || xv >= L || yv >= H) continue;
                    int ev = PIX(etiq, xv, yv);
                    if (ev && ev < e) { e = ev; change = 1; }
                }
            etiq->pixels[p] = e;
        }
        sens = -sens;
    }
    /* Renumerotation 1..n */
    int *num = calloc(prochaine + 1, sizeof(int)), n = 0;
    for (int i = 0; i < L * H; i++) {
        int e = etiq->pixels[i];
        if (!e) continue;
        if (!num[e]) num[e] = ++n;
        etiq->pixels[i] = num[e];
    }
    free(num);
    return n;
}

/* ================================================================== */
/*  Etiquetage en 2 passes avec table d'equivalences (union-find)       */
/* ================================================================== */

static int racine(int *p, int i) { while (p[i] != i) { p[i] = p[p[i]]; i = p[i]; } return i; }
static void unir(int *p, int a, int b)
{
    a = racine(p, a);
    b = racine(p, b);
    if (a < b) p[b] = a; else if (b < a) p[a] = b;   /* la plus petite etiquette devient racine */
}

int etiquetage_union_find(const ImageGris *bin, int connexite, ImageEntiere *etiq)
{
    int L = bin->largeur, H = bin->hauteur;
    int *parent = malloc(sizeof(int) * ((size_t)L * H / 2 + 2)), prochaine = 1;
    parent[0] = 0;
    memset(etiq->pixels, 0, sizeof(int) * (size_t)L * H);
    /* Passe 1 : etiquettes provisoires + memorisation des equivalences */
    for (int y = 0; y < H; y++)
        for (int x = 0; x < L; x++) {
            if (!PIX(bin, x, y)) continue;
            int vx[4] = { x - 1, x, x - 1, x + 1 }, vy[4] = { y, y - 1, y - 1, y - 1 };
            int nv = connexite == 8 ? 4 : 2, m = 0;
            for (int k = 0; k < nv; k++) {
                if (vx[k] < 0 || vy[k] < 0 || vx[k] >= L) continue;
                int e = PIX(etiq, vx[k], vy[k]);
                if (!e) continue;
                if (!m) m = e; else unir(parent, m, e);  /* deux etiquettes se "rencontrent" */
            }
            if (!m) { m = prochaine; parent[prochaine] = prochaine; prochaine++; }
            PIX(etiq, x, y) = m;
        }
    /* Passe 2 : remplacement par l'etiquette representative, renumerotee */
    int *num = calloc(prochaine + 1, sizeof(int)), n = 0;
    for (int i = 0; i < L * H; i++) {
        if (!etiq->pixels[i]) continue;
        int r = racine(parent, etiq->pixels[i]);
        if (!num[r]) num[r] = ++n;
        etiq->pixels[i] = num[r];
    }
    free(num);
    free(parent);
    return n;
}

void composantes_mesurer(const ImageEntiere *etiq, int n, Composante *c)
{
    for (int i = 0; i <= n; i++) {
        c[i].aire = 0; c[i].cx = c[i].cy = 0;
        c[i].xmin = c[i].ymin = 1 << 30; c[i].xmax = c[i].ymax = -1;
    }
    for (int y = 0; y < etiq->hauteur; y++)
        for (int x = 0; x < etiq->largeur; x++) {
            int e = PIX(etiq, x, y);
            if (!e) continue;
            Composante *k = &c[e];
            k->aire++; k->cx += x; k->cy += y;
            if (x < k->xmin) k->xmin = x;
            if (x > k->xmax) k->xmax = x;
            if (y < k->ymin) k->ymin = y;
            if (y > k->ymax) k->ymax = y;
        }
    for (int i = 1; i <= n; i++) if (c[i].aire) { c[i].cx /= c[i].aire; c[i].cy /= c[i].aire; }
}

ImageGris *supprimer_petites_composantes(const ImageGris *bin, long aire_min, int connexite)
{
    ImageEntiere *e = image_entiere_creer(bin->largeur, bin->hauteur);
    int n = etiquetage_union_find(bin, connexite, e);
    Composante *c = malloc(sizeof(Composante) * (n + 1));
    composantes_mesurer(e, n, c);
    ImageGris *d = image_gris_creer(bin->largeur, bin->hauteur);
    size_t np = (size_t)bin->largeur * bin->hauteur;
    for (size_t i = 0; i < np; i++) d->pixels[i] = e->pixels[i] && c[e->pixels[i]].aire >= aire_min;
    free(c);
    image_entiere_liberer(e);
    return d;
}

ImageGris *boucher_trous(const ImageGris *bin)
{
    /* On etiquette le FOND (en 4-connexite) ; toute composante de fond qui ne
     * touche pas le bord de l'image est un trou -> on la remplit. */
    int L = bin->largeur, H = bin->hauteur;
    ImageGris *fond = image_gris_creer(L, H);
    for (int i = 0; i < L * H; i++) fond->pixels[i] = !bin->pixels[i];
    ImageEntiere *e = image_entiere_creer(L, H);
    int n = etiquetage_union_find(fond, 4, e);
    char *touche_bord = calloc(n + 1, 1);
    for (int x = 0; x < L; x++) { touche_bord[PIX(e, x, 0)] = 1; touche_bord[PIX(e, x, H - 1)] = 1; }
    for (int y = 0; y < H; y++) { touche_bord[PIX(e, 0, y)] = 1; touche_bord[PIX(e, L - 1, y)] = 1; }
    ImageGris *d = image_gris_creer(L, H);
    for (int i = 0; i < L * H; i++) d->pixels[i] = bin->pixels[i] || !touche_bord[e->pixels[i]];
    free(touche_bord);
    image_entiere_liberer(e);
    image_gris_liberer(fond);
    return d;
}

/* ================================================================== */
/*  Seuillage par hysteresis                                            */
/* ================================================================== */

ImageGris *seuillage_hysteresis(const ImageReelle *img, double bas, double haut)
{
    int L = img->largeur, H = img->hauteur;
    ImageGris *d = image_gris_creer(L, H);
    int *pile = malloc(sizeof(int) * (size_t)L * H), s = 0;
    for (int i = 0; i < L * H; i++)          /* (1) contours forts */
        if (img->pixels[i] >= haut) { d->pixels[i] = 1; pile[s++] = i; }
    while (s) {                               /* (2) propagation aux contours faibles connectes */
        int p = pile[--s], x = p % L, y = p / L;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int xv = x + dx, yv = y + dy;
                if (xv < 0 || yv < 0 || xv >= L || yv >= H) continue;
                int q = yv * L + xv;
                if (!d->pixels[q] && img->pixels[q] >= bas) { d->pixels[q] = 1; pile[s++] = q; }
            }
    }
    free(pile);
    return d;
}

/* ================================================================== */
/*  Morphologie mathematique                                            */
/* ================================================================== */

static ElementStructurant *es_creer(int l, int h)
{
    ElementStructurant *e = malloc(sizeof *e);
    e->largeur = l;
    e->hauteur = h;
    e->m = calloc((size_t)l * h, 1);
    return e;
}

ElementStructurant *es_croix(void)
{
    ElementStructurant *e = es_creer(3, 3);
    static const unsigned char c[9] = { 0, 1, 0,  1, 1, 1,  0, 1, 0 };
    memcpy(e->m, c, 9);
    return e;
}

ElementStructurant *es_carre(int t)
{
    ElementStructurant *e = es_creer(t, t);
    memset(e->m, 1, (size_t)t * t);
    return e;
}

ElementStructurant *es_disque(int r)
{
    ElementStructurant *e = es_creer(2 * r + 1, 2 * r + 1);
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) e->m[(y + r) * (2 * r + 1) + x + r] = (x * x + y * y <= r * r);
    return e;
}

void es_liberer(ElementStructurant *e) { if (e) { free(e->m); free(e); } }

/**
 * Operation generique : pour chaque pixel, on regarde les pixels couverts par
 * l'element. mode 0 = erosion (min), mode 1 = dilatation (max).
 * Hors image : on considere le fond pour la dilatation et l'objet pour l'erosion
 * (ainsi le bord de l'image n'erode pas artificiellement les objets).
 */
static ImageGris *morpho(const ImageGris *img, const ElementStructurant *es, int mode)
{
    int cx = es->largeur / 2, cy = es->hauteur / 2;
    ImageGris *d = image_gris_creer(img->largeur, img->hauteur);
    for (int y = 0; y < img->hauteur; y++)
        for (int x = 0; x < img->largeur; x++) {
            int r = mode ? 0 : 255;
            for (int j = 0; j < es->hauteur; j++)
                for (int i = 0; i < es->largeur; i++) {
                    if (!es->m[j * es->largeur + i]) continue;
                    /* dilatation : element reflechi (pour un element symetrique cela ne change rien) */
                    int xi = mode ? x - (i - cx) : x + (i - cx);
                    int yj = mode ? y - (j - cy) : y + (j - cy);
                    if (xi < 0 || yj < 0 || xi >= img->largeur || yj >= img->hauteur) continue;
                    int v = PIX(img, xi, yj);
                    if (mode ? v > r : v < r) r = v;
                }
            PIX(d, x, y) = (unsigned char)r;
        }
    return d;
}

ImageGris *erosion(const ImageGris *b, const ElementStructurant *e)      { return morpho(b, e, 0); }
ImageGris *dilatation(const ImageGris *b, const ElementStructurant *e)   { return morpho(b, e, 1); }
ImageGris *erosion_gris(const ImageGris *b, const ElementStructurant *e) { return morpho(b, e, 0); }
ImageGris *dilatation_gris(const ImageGris *b, const ElementStructurant *e) { return morpho(b, e, 1); }

ImageGris *ouverture(const ImageGris *b, const ElementStructurant *e)
{
    ImageGris *t = erosion(b, e), *r = dilatation(t, e);
    image_gris_liberer(t);
    return r;
}

ImageGris *fermeture(const ImageGris *b, const ElementStructurant *e)
{
    ImageGris *t = dilatation(b, e), *r = erosion(t, e);
    image_gris_liberer(t);
    return r;
}

/* difference a - b saturee a 0 */
static ImageGris *moins(const ImageGris *a, const ImageGris *b)
{
    ImageGris *d = image_gris_creer(a->largeur, a->hauteur);
    size_t n = (size_t)a->largeur * a->hauteur;
    for (size_t i = 0; i < n; i++) d->pixels[i] = a->pixels[i] > b->pixels[i] ? a->pixels[i] - b->pixels[i] : 0;
    return d;
}

ImageGris *gradient_interne(const ImageGris *b, const ElementStructurant *e)
{
    ImageGris *er = erosion(b, e), *r = moins(b, er);
    image_gris_liberer(er);
    return r;
}

ImageGris *gradient_externe(const ImageGris *b, const ElementStructurant *e)
{
    ImageGris *di = dilatation(b, e), *r = moins(di, b);
    image_gris_liberer(di);
    return r;
}

ImageGris *gradient_morphologique(const ImageGris *b, const ElementStructurant *e)
{
    ImageGris *di = dilatation(b, e), *er = erosion(b, e), *r = moins(di, er);
    image_gris_liberer(di);
    image_gris_liberer(er);
    return r;
}

/* ================================================================== */
/*  Separation d'objets qui se touchent (marqueurs + propagation)       */
/* ================================================================== */

int separer_par_marqueurs(const ImageGris *bin, const ElementStructurant *es, ImageEntiere *etiq)
{
    int L = bin->largeur, H = bin->hauteur;

    /* 1. Erosion : les "ponts" entre objets disparaissent, il reste un noyau par objet */
    ImageGris *noyaux = erosion(bin, es);

    /* 2. Etiquetage des noyaux (marqueurs) */
    int n = etiquetage_union_find(noyaux, 8, etiq);

    /* 3. Propagation en largeur (file FIFO) depuis tous les marqueurs a la fois,
     *    sans jamais sortir du masque d'origine : chaque pixel prend l'etiquette
     *    du premier marqueur qui l'atteint, c'est-a-dire le plus proche. */
    int *file = malloc(sizeof(int) * (size_t)L * H);
    int debut = 0, fin = 0;
    for (int i = 0; i < L * H; i++)
        if (etiq->pixels[i]) file[fin++] = i;
    while (debut < fin) {
        int p = file[debut++], x = p % L, y = p / L;
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                int xv = x + dx, yv = y + dy;
                if (xv < 0 || yv < 0 || xv >= L || yv >= H) continue;
                int q = yv * L + xv;
                if (bin->pixels[q] && !etiq->pixels[q]) {
                    etiq->pixels[q] = etiq->pixels[p];
                    file[fin++] = q;
                }
            }
    }
    free(file);
    image_gris_liberer(noyaux);
    return n;
}
