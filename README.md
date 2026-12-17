# Section 5 : augmentation des données

## Sujet

Augmentation des données par transformations géométriques et pixelliques. La
page du cours renvoie à [Albumentations](https://albumentations.ai/) (Python) ;
les transformations sont ici réalisées en C++ avec OpenCV.

## Méthode

- Chaque image d'entraînement est conservée et complétée par des variantes.
  **Le test n'est jamais modifié.**
- Géométriques (3) : miroir horizontal, rotations de +10° et -10°.
- Pixels (4) : plus clair, plus sombre, gamma 1,5, flou gaussien 3x3.
- LBP en niveaux de gris, simple échelle puis pyramide (section 4), plus proche
  voisin avec la distance SAD.
- 25, 100 ou 500 images d'origine par classe, pour voir l'effet quand les
  données sont rares. Test : les mêmes 500 images par classe qu'en sections 3 et 4.

![Les variantes d'une image](images/variantes.png)

## Résultats

![Effet de l'augmentation](images/comparaison.png)

| Échelle | Images par classe | Augmentation | Taille du training | Reconnaissance | Précision | Rappel |
|---|---|---|---|---|---|---|
| simple | 25 | Aucune | 50 | 82,9 % | 84,2 % | 81,0 % |
| simple | 25 | Géométrique | 200 | 84,6 % | 86,2 % | 82,4 % |
| simple | 25 | Pixels | 250 | 84,7 % | 83,6 % | 86,4 % |
| simple | 25 | Les deux | 400 | 86,1 % | 85,2 % | 87,4 % |
| simple | 100 | Aucune | 200 | 88,1 % | 89,0 % | 87,0 % |
| simple | 100 | Géométrique | 800 | 89,3 % | 90,2 % | 88,2 % |
| simple | 100 | Pixels | 1000 | 90,3 % | 89,7 % | 91,0 % |
| simple | 100 | Les deux | 1600 | 91,4 % | 91,1 % | 91,8 % |
| simple | 500 | Aucune | 1000 | 97,2 % | 96,8 % | 97,6 % |
| simple | 500 | Géométrique | 4000 | 97,1 % | 96,4 % | 97,8 % |
| simple | 500 | Pixels | 5000 | 96,6 % | 96,0 % | 97,2 % |
| simple | 500 | Les deux | 8000 | 96,7 % | 95,7 % | 97,8 % |
| multi | 25 | Aucune | 50 | 86,4 % | 86,7 % | 86,0 % |
| multi | 25 | Géométrique | 200 | 87,3 % | 87,8 % | 86,6 % |
| multi | 25 | Pixels | 250 | 86,5 % | 87,6 % | 85,0 % |
| multi | 25 | Les deux | 400 | 87,4 % | 88,3 % | 86,2 % |
| multi | 100 | Aucune | 200 | 91,6 % | 93,0 % | 90,0 % |
| multi | 100 | Géométrique | 800 | 91,4 % | 93,1 % | 89,4 % |
| multi | 100 | Pixels | 1000 | 92,0 % | 93,4 % | 90,4 % |
| multi | 100 | Les deux | 1600 | 92,0 % | 93,6 % | 90,2 % |
| multi | 500 | Aucune | 1000 | 99,0 % | 99,2 % | 98,8 % |
| multi | 500 | Géométrique | 4000 | 99,0 % | 99,2 % | 98,8 % |
| multi | 500 | Pixels | 5000 | 99,2 % | 99,4 % | 99,0 % |
| multi | 500 | Les deux | 8000 | 99,2 % | 99,4 % | 99,0 % |

Sortie du programme :

![Sortie console](images/capture_console.png)

## Analyse

- L'augmentation aide surtout quand les images sont peu nombreuses : en simple
  échelle, +3,2 points avec 25 images par classe et +3,3 avec 100.
- En multi-échelle, le gain est faible (au plus +1 point).
- Avec 500 images, le gain disparaît : -0,5 point en simple échelle, +0,2 en
  multi-échelle.
- Les variantes ne remplacent pas de vraies images : 100 images augmentées
  donnent 91,4 %, contre 97,2 % avec 500 images réelles.
- Le LBP compare chaque voisin au centre, les changements de luminosité ont donc
  peu d'effet sur les codes. Le gain des transformations de pixels vient
  probablement surtout du flou (non testé séparément).
- Résultats sur un seul tirage, avec training et test issus des mêmes caméras.

## Lancer

```text
LBP.exe [dossier_des_images]    (par défaut : C:/CNRPark)
```

Le programme écrit le tableau dans `resultats_section5.csv` (fourni ici sous le
nom `resultats.csv`).

## Environnement

- Windows 11, Visual Studio Community 2026 (C++), OpenCV 4.14.0
- Intel Core Ultra 7 256V, 16 Go de RAM

## Compiler un programme

1. Créer un projet « Application console » C++ et remplacer son code par le
   `main.cpp` de la section voulue.
2. Dans les propriétés du projet (plateforme x64), en supposant OpenCV extrait dans `C:\opencv` :

| Réglage | Valeur |
|---|---|
| C/C++ → Général → Autres répertoires Include | `C:\opencv\build\include` |
| Éditeur de liens → Général → Répertoires de bibliothèques | `C:\opencv\build\x64\vc16\lib` |
| Éditeur de liens → Entrée → Dépendances (Debug) | `opencv_world4140d.lib` |
| Éditeur de liens → Entrée → Dépendances (Release) | `opencv_world4140.lib` |
| Débogage → Environnement | `PATH=C:\opencv\build\x64\vc16\bin;%PATH%` |

3. Lancer avec `Ctrl+F5`.

## Données

Le jeu complet n'est pas inclus : télécharger
[CNRPark-Patches-150x150](http://cnrpark.it/dataset/CNRPark-Patches-150x150.zip)
et l'extraire dans `C:\CNRPark`.

## Autres sections

- [Section 1](https://github.com/seydi-alioune-gueye/lbp-section1-descripteur)
- [Section 2](https://github.com/seydi-alioune-gueye/lbp-section2-classification)
- [Section 3](https://github.com/seydi-alioune-gueye/lbp-section3-metriques)
- [Section 4](https://github.com/seydi-alioune-gueye/lbp-section4-multiechelle)
- [Section 6](https://github.com/seydi-alioune-gueye/lbp-section6-multivues)
- [Deep learning (Keras)](https://github.com/seydi-alioune-gueye/lbp-section8-deeplearning)
