# Contribuer

Merci de votre intérêt ! Quelques règles simples pour garder le code homogène.

## Style de code

- **C99 standard**, sans extension propre à un compilateur ; le code doit compiler
  sans aucun avertissement avec
  `-Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes`.
- Indentation de **4 espaces**, accolade ouvrante d'une fonction sur sa propre ligne.
- Noms **en français**, en `snake_case` (`seuil_otsu`, `image_gris_creer`) ; types en
  `CamelCase` (`ImageGris`, `Gradient`).
- Chaque fonction publique est déclarée dans le `.h` de son module avec un commentaire
  `/** ... */` qui explique **ce qu'elle fait** et, si besoin, **la formule du cours**.
- Les commentaires du `.c` expliquent le **pourquoi** (l'idée de l'algorithme), pas le
  « comment » évident.
- Toute fonction qui renvoie une image l'**alloue** : l'appelant la libère avec
  `image_*_liberer`. Pas de variable globale modifiable dans la bibliothèque.
- Pas de dépendance externe : la bibliothèque doit rester utilisable **hors ligne**.

## Avant de proposer une modification

1. Compiler : `build.bat` (Windows) ou `make` (Linux/macOS).
2. Lancer les tests : `build.bat test` ou `make test` → `0 echec(s)`.
3. Sous Linux, vérifier la mémoire : `make asan` (aucune fuite, aucun accès invalide).
4. Ajouter un test dans `tests/tests.c` pour toute nouvelle fonction (idéalement un
   calcul vérifiable « à la main »).
5. Mettre à jour `CHANGELOG.md`.

## Organisation

Un module par chapitre du cours : `include/<module>.h` + `src/<module>.c`. Une nouvelle
fonction va dans le module du chapitre qui en parle.
