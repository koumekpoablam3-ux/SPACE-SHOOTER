# SpaceShooter

Un jeu de tir spatial (Shoot 'em Up) developpe en C++ avec Qt6, cree par **RODRIGUE**.

![C++](https://img.shields.io/badge/C++-17-blue)
![Qt](https://img.shields.io/badge/Qt-6.x-green)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)

---

## Description

SpaceShooter est un jeu d'arcade ou vous pilotez un vaisseau spatial et combattez des vagues d'ennemis de plus en plus difficiles. Survivez aux vagues, collectez des power-ups, et tentez d'atteindre le score le plus eleve !

### Fonctionnalites

- **4 types d'ennemis** : Basique, Rapide, Tank et Boss
- **4 power-ups** : Bouclier, Tir rapide, Triple tir et Vie bonus
- **Systeme de vagues** avec difficulte croissante
- **Boss** puissant toutes les 5 vagues
- **Systeme de combo** pour multiplier vos points
- **Effets visuels** : explosions, particules, traînees, screen shake
- **Fond stellaire parallax** avec 3 couches de profondeur
- **High score** sauvegarde dans un fichier
- **Ecrans** : Menu principal, Pause, Game Over

---

## Captures d'ecran

> *Ajoutez vos captures d'ecran ici*

---

## Installation

### Prerequis

- **Qt 6.x** (Qt Creator inclus)
- **CMake 3.16** ou superieur
- **C++17** compatible (MinGW 64-bit recommande)

### Compiler le projet

1. Telechargez ou clonez le dossier du projet
2. Ouvrez `CMakeLists.txt` dans **Qt Creator**
3. Cliquez sur **Configure Project**
4. Cliquez sur **Build** (Ctrl+B)
5. Cliquez sur **Run** (Ctrl+R)

### Structure des fichiers

```
SpaceShooter/
|-- CMakeLists.txt      # Configuration CMake
|-- main.cpp            # Point d'entree de l'application
|-- GameWidget.h        # En-tete : structures, classes, declarations
|-- GameWidget.cpp      # Logique du jeu : update, draw, collisions
|-- highscore.txt       # Fichier genere automatiquement (high score)
|-- README.md           # Ce fichier
```

---

## Controles

| Touche | Action |
|--------|--------|
| `Fleches` ou `ZQSD` | Deplacer le vaisseau |
| `ESPACE` | Tirer |
| `P` ou `ECHAP` | Mettre en pause / Reprendre |
| `ENTREE` | Commencer / Rejouer |

---

## Gameplay

### Objectif

Detruisez les ennemis, survivez aux vagues et obtenez le meilleur score possible !

### Ennemis

| Ennemi | Apparence | Points | Particularites |
|--------|-----------|--------|----------------|
| **Basique** | Losange rouge | 10 pts | Descend en ligne droite |
| **Rapide** | Triangle vert | 25 pts | Mouvement zigzag, tres rapide |
| **Tank** | Hexagone violet | 50 pts | Tire sur le joueur, resistants |
| **Boss** | Vaisseau geant rouge | 500 pts | Apparaît toutes les 5 vagues, 3 tirs en eventail, tres resistant |

### Power-ups

Les power-ups tombent aleatoirement quand vous detruisez un ennemi. Les Tanks ont **100% de chance** d'en dropper un !

| Power-up | Symbole | Effet | Duree |
|----------|---------|-------|-------|
| **Bouclier** | `S` (bleu) | Absorbe 1 coup | Jusqu'a ce qu'il soit touche |
| **Tir rapide** | `R` (or) | Cadence de tire x2.5 | 8 secondes |
| **Triple tir** | `T` (vert) | 3 balles en eventail | 8 secondes |
| **Vie bonus** | `+` (rouge) | +1 vie supplementaire | Permanent |

### Systeme de combo

Tuez les ennemis rapidement pour augmenter votre combo :

- Chaque kill incremente le combo
- Le combo se reinitialise apres 2 secondes sans kill
- Le score est multiplie par le combo (max x10)
- Exemple : un Tank tue avec un combo x5 donne **250 pts** au lieu de 50 !

### Vies

- Vous commencez avec **3 vies** et **3 HP** par vie
- Toucher par une balle ennemie = **-1 HP**
- Collision avec un ennemi = **-2 HP**
- Quand vos HP tombent a 0, vous perdez une vie et respawnez avec 2 secondes d'invincibilite
- A 0 vie = **Game Over**

---

## Technologies

| Technologie | Utilisation |
|-------------|-------------|
| **C++17** | Langage principal |
| **Qt6 Widgets** | Fenetre et evenements clavier |
| **QPainter** | Dessin 2D : vaisseaux, ennemis, particules |
| **QTimer** | Boucle de jeu a ~60 FPS |
| **QPainterPath** | Formes vectorielles complexes |
| **QLinearGradient / QRadialGradient** | Effets de couleur et lumiere |
| **CMake** | Systeme de build |

---

## Architecture du code

### Structures de donnees

- `Player` : Position, HP, vies, power-ups actifs
- `Enemy` : Position, type, HP, comportement de tir
- `Bullet` : Position, vitesse, provenance (joueur/ennemi)
- `PowerUp` : Position, type, temps d'existence
- `Particle` : Position, vitesse, duree de vie, type
- `Star` : Position, vitesse (parallax), taille
- `FloatingText` : Textes flottants (+score, SHIELD!, etc.)

### Boucle de jeu

```
gameLoop() (60 FPS)
  |-- update(dt)
  |     |-- updatePlayer()      -> Deplacement, tir, power-ups timers
  |     |-- updateBullets()     -> Mouvement, suppression hors ecran
  |     |-- updateEnemies()     -> Mouvement specifique, tir ennemi
  |     |-- updatePowerUps()    -> Descente, animation
  |     |-- updateWave()        -> Gestion des vagues et spawning
  |     |-- updateCombo()       -> Decroissance du combo timer
  |     |-- checkCollisions()   -> Balles vs ennemis, balles vs joueur, power-ups
  |     |-- updateParticles()   -- Physique des particules
  |     |-- updateFloatingTexts()
  |
  |-- paintEvent()
        |-- Fond gradient + etoiles parallax
        |-- Particules (explosions, traînees)
        |-- Power-ups
        |-- Balles (joueur + ennemi)
        |-- Ennemis (avec barres de vie)
        |-- Joueur (avec bouclier si actif)
        |-- Textes flottants (+score, combo)
        |-- HUD (score, wave, vies, HP, power-ups actifs)
        |-- Ecrans (Menu, Pause, Game Over)
```

---

## Auteur

**RODRIGUE** - Projet C++ / Qt6

---

## Licence

Ce projet est cree a des fins educatives et personnelles.
