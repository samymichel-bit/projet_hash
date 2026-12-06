# Table de hachage en C11 : gestion d'etudiants et benchmark de hachage

[![CI : Table de hachage C11](https://github.com/samymichel-bit/projet_hash/actions/workflows/ci.yml/badge.svg)](https://github.com/samymichel-bit/projet_hash/actions/workflows/ci.yml)
![Langage : C11](https://img.shields.io/badge/Langage-C11-00599C?logo=c&logoColor=white)
![Memoire : ASan + UBSan](https://img.shields.io/badge/Verification-ASan%20%2B%20UBSan-0F5132)
![Licence : MIT](https://img.shields.io/badge/Licence-MIT-C98A1A)

Implementation en **C11 standard** d'une table de hachage avec resolution des collisions par chainage separe (`TAILLE_TABLE = 100`), appliquee a la gestion de dossiers etudiants (`etudiants.txt`, matricules au format `26LCCCCC`), accompagnee d'un module de statistiques de distribution et d'un benchmark comparatif de 4 fonctions de hachage.

---

## Objectifs techniques

- **Gestion complete sans fuite memoire** : insertion, recherche en O(1) amorti, suppression en tete/milieu/queue, tri alphabetique (`qsort`), generation de matricules uniques et persistance CSV.
- **Validation stricte des entrees** : lecture ligne par ligne (`fgets`, `strtol`, `strtof`), controle du format de matricule `26LCCCCC` (chiffres 1 a 9 sans `0`) et verification des notes sur `[0, 20]`.
- **Comparaison empirique des fonctions de hachage** : `sum_bytes`, `djb2`, `fnv1a` et `sdbm`, mesurees par taux d'occupation des cases, longueur maximale de chaine, test du khi-deux (`Chi2`) et temps d'execution.
- **Qualite C stricte** : compilation avec `-Wall -Wextra -Werror -pedantic -std=c11` et tests automatises sous **AddressSanitizer** et **UndefinedBehaviorSanitizer**.

---

## Resultats du benchmark

Mesures obtenues avec `gcc -std=c11 -O2` via `./final --benchmark` :

### 1. Jeu reel (`etudiants.txt`, 113 etudiants, 100 cases)

| Algorithme | Elements | Cases occupees | Collisions | Chaine max | Chi2 |
|---|---|---|---|---|---|
| `sum_bytes` | 113 | 39/100 | 74 | 7 | 264.88 |
| `djb2` | 113 | 68/100 | 45 | 4 | 94.96 |
| `fnv1a` | 113 | 64/100 | 49 | 4 | 103.81 |
| `sdbm` | 113 | 71/100 | 42 | 6 | 98.50 |

### 2. Charge synthetique (5 000 matricules uniques, 50 000 recherches, 100 cases)

| Algorithme | Inseres | Cases occupees | Chaine max | Chi2 | Temps (ms) |
|---|---|---|---|---|---|
| `sum_bytes` | 5000 | 55/100 | 202 | 9597.04 | 51.22 |
| `djb2` | 5000 | 100/100 | 60 | 41.96 | 27.47 |
| `fnv1a` | 5000 | 100/100 | 72 | 165.04 | 24.23 |
| `sdbm` | 5000 | 100/100 | 61 | 42.76 | 23.79 |

Observation : la somme naive d'octets (`sum_bytes`) concentre des chaines de longueur 8 pour `26LCCCCC` dans seulement 55 % des cases (chaine max 202), ce qui double le temps de recherche par rapport a `djb2`, `fnv1a` et `sdbm`.

---

## Compilation et utilisation

```bash
# Compiler le binaire principal
make

# Lancer l'interface CLI interactive (chargement automatique d'etudiants.txt)
./final

# Afficher les statistiques de distribution sur etudiants.txt
./final --stats

# Executer le benchmark comparatif des 4 algorithmes
./final --benchmark

# Lancer la suite de tests unitaires avec ASan + UBSan
make test
```

---

## Structure du projet

```
projet_hash/
├── fonctions.h              # Structures (etudiant_t, hashTable_t, hash_stats_t) et prototypes
├── fonctions.c              # Table de hachage, 4 algorithmes, statistiques, E/S fichier
├── main.c                   # Interface CLI interactive + drapeaux --stats / --benchmark / --help
├── tests/test_hash.c        # Tests unitaires C11 executes sous ASan et UBSan
├── etudiants.txt            # Jeu de donnees d'essai (113 etudiants synthetiques)
├── Makefile                 # Cibles all, test, bench, clean
└── .github/workflows/ci.yml # Pipeline GitHub Actions
```

## Licence

Projet distribue sous licence [MIT](LICENSE).
