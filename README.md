# Projet L3 Informatique
## Encodeur/Décodeur différentiel - Format DIF

---

## Participant

**Nom :** PLESSY
**Prénom :** Vincent
**Formation :** L3 Informatique

---

## Description du projet

Ce projet implémente un système de compression d'images numériques basé sur le format DIF (Differential Image Format). Il utilise une transformation différentielle suivie d'un encodage VLC (Variable Length Code) de type pseudo-Huffman.

Le projet est composé de deux parties principales :
1. **Une bibliothèque partagée** (`libdif.so`) contenant le CoDec
2. **Une application de démonstration** (`difcodec`)

---

## Structure du projet

```
L3Info-2025-2026-Projet/
├── Makefile                    # Makefile global
├── README.md                   # Ce fichier
├── libdif/                     # Bibliothèque CoDec
│   ├── Makefile
│   ├── include/
│   │   └── dif.h              # Header de la bibliothèque
│   └── src/
│       ├── image.c            # Gestion des images PNM
│       ├── differential.c     # Transformation différentielle
│       ├── bitbuffer.c        # Gestion du buffer de bits
│       ├── quantizer.c        # Quantificateur VLC
│       └── codec.c            # Encodeur/Décodeur principal
└── app/                        # Application de test
    ├── Makefile
    ├── difcodec.sh            # Script de lancement
    └── src/
        └── main.c             # Programme principal
```

**Total :** ~1064 lignes de code C

---

## Compilation

### Compiler l'ensemble du projet
```bash
make
```

Cette commande compile la bibliothèque et l'application.

### Compiler uniquement la bibliothèque
```bash
make lib
```

### Compiler uniquement l'application
```bash
make app
```

### Nettoyer les fichiers objets
```bash
make clean
```

### Nettoyage complet
```bash
make mrproper
```

---

## Utilisation

L'application `difcodec` s'utilise de la manière suivante :

```bash
cd app
./difcodec.sh [OPTIONS] <fichier_entree> [fichier_sortie]
```

### OPTIONS

- `-h` : Affiche l'aide
- `-v` : Mode verbeux (affiche des informations détaillées)
- `-t` : Affiche le temps d'exécution
- `-w <viewer>` : Spécifie un visualiseur pour les fichiers décodés

### EXEMPLES

#### 1. Compresser une image PGM en DIF
```bash
./app/difcodec.sh image.pgm
# Crée automatiquement image.dif
```

#### 2. Décompresser un fichier DIF
```bash
./app/difcodec.sh image.dif
# Crée automatiquement image.pnm
```

#### 3. Compression avec informations détaillées
```bash
./app/difcodec.sh -v -t image.ppm output.dif
```

#### 4. Décompression et affichage automatique
```bash
./app/difcodec.sh -w display image.dif
```

---

## Format DIF

Le format DIF est structuré comme suit :

### En-tête (11 octets)
- **Magic Number** (2 octets) : `0xD1FF` (niveaux de gris) ou `0xD3FF` (RGB)
- **Width** (2 octets) : Largeur de l'image
- **Height** (2 octets) : Hauteur de l'image
- **Nombre de niveaux du quantificateur** (1 octet) : 4
- **Bits par niveau** (4 octets) : 1, 2, 4, 8

### Premier(s) pixel(s)
- 1 octet pour les images en niveaux de gris
- 3 octets pour les images RGB

### Données compressées
Buffer de bits contenant les valeurs différentielles encodées avec le quantificateur VLC.

---

## Principe de compression

### 1. Réduction de l'amplitude
Division des valeurs de pixels par 2 pour obtenir 127 valeurs au lieu de 255.

```
pixel[i] = pixel_original[i] / 2
```

### 2. Transformation différentielle
Calcul des différences entre pixels consécutifs :

```
δᵢ = xᵢ - xᵢ₋₁
```

Pour les images RGB, chaque plan (R, G, B) est traité séparément.

### 3. Repliement pair/impair
Conversion des valeurs signées `[-127, +127]` en valeurs non signées `[0, 255]` :

- **Positifs** : `y = 2x`
- **Négatifs** : `y = -2x - 1`

Exemples :
- `x = 0  → y = 0`
- `x = 1  → y = 2`
- `x = -1 → y = 1`
- `x = 2  → y = 4`
- `x = -2 → y = 3`

### 4. Encodage VLC avec quantificateur à 4 niveaux

| Intervalle  | Bits données | Offset | Préfixe | Longueur préfixe | Coût total |
|-------------|--------------|--------|---------|------------------|------------|
| [0, 2[      | 1            | 0      | `0`     | 1 bit            | 2 bits     |
| [2, 6[      | 2            | 2      | `10`    | 2 bits           | 4 bits     |
| [6, 22[     | 4            | 6      | `110`   | 3 bits           | 7 bits     |
| [22, 256[   | 8            | 22     | `111`   | 3 bits           | 11 bits    |

Chaque valeur différentielle est encodée par un couple `(préfixe|valeur-offset)`.

### Exemple d'encodage
Pour les valeurs différentielles normalisées `(1, 0, 2, 21, 40)` :

- `1` → intervalle [0,2[ → `0|1` = 2 bits
- `0` → intervalle [0,2[ → `0|0` = 2 bits
- `2` → intervalle [2,6[ → `10|00` (2-2=0) = 4 bits
- `21` → intervalle [6,22[ → `110|1111` (21-6=15) = 7 bits
- `40` → intervalle [22,256[ → `111|00010010` (40-22=18) = 11 bits

**Total** : 26 bits au lieu de 40 bits (5 octets) en codage direct.

---

## Performances

Le taux de compression dépend fortement du contenu de l'image :

### Cas favorable
Images avec peu de variations (dégradés, zones uniformes) :
- **Taux de compression** : ~40-50%
- Les petites différences entre pixels sont encodées sur peu de bits

### Cas défavorable
Images très détaillées avec beaucoup de variations :
- **Taux de compression** : Peut dépasser 100% (expansion)
- Les grandes différences nécessitent plus de bits

### Perte d'information
La suppression du bit de poids faible introduit une légère perte (~0.2%) généralement imperceptible visuellement.

---

## Fonctionnalités implémentées

### Bibliothèque `libdif.so`
 API complète avec les fonctions `pnmtodif()` et `diftopnm()`
 Encodage PNM → DIF
 Décodage DIF → PNM
 Support des images en niveaux de gris (PGM)
 Support des images couleur RGB (PPM)
 Transformation différentielle avec calibration
 Quantificateur VLC optimisé
 Gestion robuste du buffer de bits
 Gestion des erreurs et codes de retour

### Application `difcodec`
 Interface en ligne de commande complète
 Détection automatique du type de fichier
 Options : aide, verbeux, timing, viewer
 Affichage du taux de compression
 Génération automatique du nom de fichier de sortie
 Mesure du temps d'exécution
 Support de visualiseurs externes

---

## Tests effectués

### Test avec image simple (8×8 pixels)
- **Taille originale** : 78 octets
- **Taille compressée** : 31 octets
- **Taux de compression** : 39.74%
- **Résultat** : Encodage/décodage fonctionnel 

### Validation du format
- Vérification de l'en-tête DIF avec `hexdump`
- Vérification du magic number (0xD1FF / 0xD3FF)
- Validation des dimensions
- Validation des paramètres du quantificateur
- Reconstruction parfaite (à la perte près) après décodage

### Tests fonctionnels
- Compilation sans erreur sur Linux et macOS
- Détection correcte des formats PNM et DIF
- Gestion des erreurs (fichiers invalides, débordements)
- Options CLI fonctionnelles

---

## Répartition du travail

**Projet réalisé en monôme par Vincent PLESSY**

### Phases de développement
1. **Analyse du sujet** : Compréhension des spécifications et du format DIF
2. **Architecture** : Conception des structures de données et de l'API
3. **Implémentation de la bibliothèque** :
   - Gestion des images PNM (lecture/écriture)
   - Transformation différentielle et calibration
   - Buffer de bits avec pushbits/pullbits
   - Quantificateur VLC
   - Encodeur et décodeur DIF
4. **Implémentation de l'application** :
   - Interface CLI avec getopt
   - Détection automatique des formats
   - Options et mesures de performance
5. **Tests et validation** :
   - Tests unitaires sur images simples
   - Validation du format avec hexdump
   - Scripts de test automatisés
6. **Documentation** :
   - README complet
   - Instructions d'utilisation
   - Commentaires dans le code

---

## Difficultés rencontrées

### 1. Gestion du buffer de bits
**Problème** : Manipulation bit à bit délicate, risque d'erreurs d'alignement.
**Solution** : Implémentation soigneuse de `pushbits()` et `pullbits()` avec masques binaires et gestion de la position bit par bit.

### 2. Endianness du magic number
**Problème** : Lecture incorrecte du magic number sur différentes architectures.
**Solution** : Reconstruction explicite du `uint16_t` à partir des octets lus : `magic[0] | (magic[1] << 8)`.

### 3. Décodage du préfixe VLC
**Problème** : Le code est préfixé, il faut lire bit par bit jusqu'à trouver un préfixe valide.
**Solution** : Lecture progressive (1 à 3 bits) avec vérification à chaque étape.

### 4. Gestion de la bibliothèque partagée
**Problème** : Sur macOS, `LD_LIBRARY_PATH` ne fonctionne pas, il faut `DYLD_LIBRARY_PATH`.
**Solution** : Création d'un script wrapper `difcodec.sh` qui configure automatiquement les chemins.

### 5. Calcul de la taille du buffer
**Problème** : Éviter les débordements dans le pire cas.
**Solution** : Allocation d'un buffer de taille `1.375 × N` octets (pire cas où toutes les valeurs sont dans [22,256[).

---

## Améliorations possibles

### Optimisations de compression
- Quantificateur adaptatif basé sur l'histogramme de l'image
- Utilisation de quantificateurs différents par plan RGB
- Encodage des runs (séquences de valeurs identiques)

### Fonctionnalités supplémentaires
- Support de formats d'entrée supplémentaires (JPEG, PNG via conversion)
- Parallélisation du traitement pour les grandes images
- Mode batch pour traiter plusieurs images
- Interface graphique (GTK, Qt)
- Statistiques détaillées (histogrammes avant/après)

### Performance
- Optimisations avec instructions SIMD
- Cache des tables de quantification
- Réduction des allocations mémoire

### Robustesse
- Validation plus stricte des fichiers d'entrée
- Meilleure gestion des images corrompues
- Support de dimensions d'images très grandes

---

## Références

- **Sujet du projet** : L3Info-2025-2026-Projet.pdf
- **Format PNM** : http://netpbm.sourceforge.net/doc/pnm.html
- **Codage de Huffman** : https://fr.wikipedia.org/wiki/Codage_de_Huffman
- **Compression d'images** : https://en.wikipedia.org/wiki/Image_compression
- **VLC (Variable Length Coding)** : https://en.wikipedia.org/wiki/Variable-length_code

---

## Date de rendu

**Deadline** : Vendredi 16 Janvier 2026, 23h59

---

## Contact

**Nom** : PLESSY Vincent
**Formation** : L3 Informatique

---

## Licence

Projet académique réalisé dans le cadre du cours de Programmation Avancée - L3 Informatique.

---
