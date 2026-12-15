# Journal des modifications

Format inspiré de [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/) ;
le projet suit le [versionnage sémantique](https://semver.org/lang/fr/).

## [1.0.0] — 2026-12-15

### Ajouté
- Structure du dépôt, compilation Windows sans dépendance (projet Code::Blocks, `build.bat`),
  CMake et Makefile ; module `image` (ch. 1), lecture/écriture PNG, JPEG, BMP via stb
  (embarqué : fonctionne hors ligne) — *Fofack*.
- Traitements de base (ch. 2) et convolution (ch. 3) — *Odile*.
- Transformée de Fourier (ch. 4) et détection de contours (ch. 5) — *Thomas*.
- Segmentation (ch. 6) et couleur (ch. 7) — *Ivana*.
- Images binaires (ch. 8), texture (ch. 9) et chaîne complète (ch. 10) — *Michel*.
- Exemples `demo`, `photos`, `premiers_pas`, `traitement` ; 45 tests unitaires ; huit photos
  du domaine public et galeries de résultats — *Fofack*.
