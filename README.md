<div align="center">

# traitement-images-c

**Toutes les fonctions d'un cours de traitement d'images, implémentées en C.**

Bibliothèque C99 pédagogique, sans dépendance, qui fonctionne **hors ligne** et **sous Windows**
(Code::Blocks) comme sous Linux et macOS. Projet de groupe.

![C99](https://img.shields.io/badge/langage-C99-blue)
![Plateformes](https://img.shields.io/badge/plateformes-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)
![Hors ligne](https://img.shields.io/badge/d%C3%A9pendances-aucune-brightgreen)
![Tests](https://img.shields.io/badge/tests-45%20r%C3%A9ussis-brightgreen)
![Licence](https://img.shields.io/badge/licence-MIT-green)

![Aperçu](docs/images/apercu.png)

</div>

---

## Sommaire

- [Fonctionnalités](#fonctionnalités)
- [Démarrage rapide sous Windows](#démarrage-rapide-sous-windows)
- [Linux et macOS](#linux-et-macos)
- [Résultats sur de vraies photos](#résultats-sur-de-vraies-photos)
- [Utiliser la bibliothèque](#utiliser-la-bibliothèque)
- [Outil en ligne de commande](#outil-en-ligne-de-commande)
- [Organisation du dépôt](#organisation-du-dépôt)
- [Qualité du code](#qualité-du-code)
- [Équipe](#équipe)
- [Licence](#licence)

## Fonctionnalités

Un module par chapitre du cours. Chaque fonction est commentée et rappelle la formule du cours.

| Chapitre | Module | Principales fonctions |
|---|---|---|
| 1. Introduction | `image` | types d'images, E/S PGM/PPM, échantillonnage, quantification, profils d'intensité |
| 2. Traitements de base | `traitement_base` | histogramme, luminance, contraste, LUT, étirements, gamma, égalisation globale et locale, opérations entre images, zoom PPV / bilinéaire / bicubique |
| 3. Convolution | `convolution` | convolution (4 gestions des bords), filtres séparables, moyenneur, gaussien, médian, min/max, bruits |
| 4. Fourier | `fourier` | FFT 1D/2D (Cooley-Tukey), spectre, filtres passe-bas/haut idéal, gaussien, Butterworth, notch, rehaussement |
| 5. Contours | `contours` | Roberts, Prewitt, Sobel, Laplacien, LoG, passages par zéro, Canny, transformée de Hough |
| 6. Segmentation | `segmentation` | seuillages (Otsu, itératif, adaptatif, local), k-moyennes, division-fusion, croissance de régions |
| 7. Couleur | `couleur` | RVB, CMJ, TSV, XYZ, L\*a\*b\*, ΔE, histogramme 3D, segmentation par teinte |
| 8. Images binaires | `binaire` | distances D4/D8, Freeman, étiquetage, séparation d'objets par marqueurs, hystérésis, érosion, dilatation, ouverture, fermeture |
| 9. Texture | `texture` | moments, χ², matrices de co-occurrence, paramètres de Haralick, filtres de Gabor |
| 10. Chaîne complète | `chaine` | pré-traitement → segmentation → post-traitement → mesures |
| — | `fichiers` | lecture/écriture **PNG, JPEG, BMP**, TGA, PGM/PPM ; réduction de taille |

## Démarrage rapide sous Windows

Seul **Code::Blocks** est nécessaire. Il faut la version qui inclut le compilateur GCC :
[`codeblocks-25.03mingw-setup.exe`](https://www.codeblocks.org/downloads/binaries/).
Une fois installé, tout fonctionne hors ligne.

**Avec l'interface de Code::Blocks**
1. Ouvrir `traitement-images-c.cbp`.
2. Choisir la cible dans la barre d'outils : `photos`, `demo`, `tests`… ou `Tout`.
3. Cliquer sur **Build and run** (F9).

**En ligne de commande** (`cmd` ou PowerShell, dans le dossier du dépôt)
```bat
build.bat           :: compile tout (trouve automatiquement le GCC de Code::Blocks)
build.bat test      :: compile et lance les 45 tests
build.bat photos    :: applique le cours aux photos de images\ -> resultats\photos\
build.bat demo      :: démonstration complète -> resultats\demo\
```

Les résultats sont des fichiers PNG qui s'ouvrent dans la visionneuse de photos de Windows.

## Linux et macOS

```sh
make            # bibliothèque + exemples + tests
make test       # tests unitaires
make photos     # traitement des photos de images/
make asan       # tests sous AddressSanitizer / UBSan
```
CMake fonctionne aussi sur toutes les plateformes :
`cmake -B build && cmake --build build && ctest --test-dir build`.

## Résultats sur de vraies photos

Le dossier [`images/`](images/) contient huit photos **du domaine public** (Wikimedia Commons,
licences dans [`images/SOURCES.md`](images/SOURCES.md)). Le programme
[`exemples/photos.c`](exemples/photos.c) leur applique les méthodes du cours :

| Photo | Ce qui est montré |
|---|---|
| Portrait d'Einstein | histogramme, égalisation, débruitage médian, Sobel, Canny |
| Globules sanguins | chaîne complète : Otsu, morphologie, étiquetage, **comptage des cellules** |
| Constitution américaine | seuillage global contre seuillage local adaptatif |
| Capitole | Canny et **transformée de Hough** (détection de droites) |
| Lune | spectre de Fourier, passe-bas, passe-haut, rehaussement |
| La Terre (Apollo 17) | plans RVB, segmentation des océans par **teinte TSV** |
| La Grande Vague (Hokusai) | **k-moyennes** couleur (4 et 8 couleurs) |
| Zèbre | érosion, dilatation, gradient morphologique, **texture** (co-occurrences) |

![Einstein](docs/images/galerie_einstein.png)
![Globules](docs/images/galerie_globules.png)
![Capitole](docs/images/galerie_capitole.png)
![Constitution](docs/images/galerie_constitution.png)
![Lune](docs/images/galerie_lune.png)
![Couleur](docs/images/galerie_couleur.png)
![Zèbre](docs/images/galerie_zebre.png)

Pour traiter **vos propres photos**, utilisez l'outil en ligne de commande (voir plus bas) ou
déposez-les dans `images/` et adaptez `exemples/photos.c`.

## Utiliser la bibliothèque

Un seul en-tête suffit : `#include "traitement_images.h"`.

```c
#include "traitement_images.h"

int main(void)
{
    ImageGris *img = image_charger_gris("images/einstein.jpg");   /* PNG, JPEG, BMP... */
    ImageGris *lisse = filtre_gaussien(img, 5, 1.0);               /* chapitre 3 */

    Gradient g = gradient(lisse, GRAD_SOBEL);                      /* chapitre 5 */
    ImageGris *contours = reelle_vers_gris_normalise(g.norme);
    image_sauver_gris("contours.png", contours);

    ImageGris *masque = seuillage(lisse, seuil_otsu(lisse));      /* chapitre 6 */

    /* chaque fonction qui renvoie une image l'alloue : on libère tout */
    image_gris_liberer(masque);
    image_gris_liberer(contours);
    gradient_liberer(&g);
    image_gris_liberer(lisse);
    image_gris_liberer(img);
    return 0;
}
```

Exemple complet : [`exemples/premiers_pas.c`](exemples/premiers_pas.c).

**Conventions** : `x` désigne la colonne et `y` la ligne, avec l'origine en haut à gauche.
`PIX(img, x, y)` accède à un pixel. Les images binaires valent 0 (fond) ou 1 (objet). Les
résultats signés (gradient, Laplacien, FFT) sont stockés dans des `ImageReelle`.

## Outil en ligne de commande

```bat
build\traitement.exe                                        :: liste des commandes
build\traitement.exe egaliser  photo.jpg  egalisee.png
build\traitement.exe canny     photo.jpg  contours.png 30 90
build\traitement.exe otsu      photo.jpg  masque.png
build\traitement.exe kmoyennes photo.jpg  segments.png 4
build\traitement.exe chaine    cellules.png objets.png 50
build\traitement.exe teinte    fleurs.jpg rouge.png 340 20 0.4
```

## Organisation du dépôt

```
traitement-images-c/
├── include/                 en-têtes publics (un module par chapitre)
│   └── traitement_images.h  en-tête unique qui inclut tout
├── src/                     implémentation commentée
├── exemples/                demo, photos, premiers_pas, traitement (CLI)
├── tests/                   45 tests unitaires
├── images/                  photos du domaine public + SOURCES.md
├── third_party/stb/         stb_image / stb_image_write (domaine public, embarqués)
├── docs/images/             illustrations du README
├── traitement-images-c.cbp  projet Code::Blocks
├── build.bat                compilation Windows (MinGW)
├── CMakeLists.txt           compilation CMake (toutes plateformes)
└── Makefile                 compilation make (Linux / macOS)
```

## Qualité du code

- C99 strict, **aucun avertissement** avec `-Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes`.
- **45 tests unitaires**, dont des calculs vérifiés à la main : médiane du cours, Otsu,
  FFT comparée à la TF directe, co-occurrences de Haralick, code de Freeman…
- Mémoire vérifiée avec **AddressSanitizer et UBSan** : aucune fuite ni accès invalide.
- Aucune dépendance et aucun accès réseau : les bibliothèques tierces sont embarquées.
- Résultats reproductibles : le générateur pseudo-aléatoire est propre au projet.

Les règles de contribution sont dans [CONTRIBUTING.md](CONTRIBUTING.md) et l'historique dans
[CHANGELOG.md](CHANGELOG.md).

## Équipe

| Membre | Rôle | Modules |
|---|---|---|
| **Fofack** | Chef de groupe | structure du dépôt, compilation (Code::Blocks, `build.bat`, CMake, Makefile), `image` (ch. 1), `fichiers`, `alea`, exemples, tests, photos |
| **Odile** | Développeuse | `traitement_base` (ch. 2), `convolution` (ch. 3) |
| **Thomas** | Développeur | `fourier` (ch. 4), `contours` (ch. 5) |
| **Ivana** | Développeuse | `segmentation` (ch. 6), `couleur` (ch. 7) |
| **Michel** | Développeur | `binaire` (ch. 8), `texture` (ch. 9), `chaine` (ch. 10) |

## Licence

Le code est sous licence **MIT** (voir [LICENSE](LICENSE)). Les photos de `images/` sont dans
le domaine public, et `stb` est dans le domaine public ou sous licence MIT.
