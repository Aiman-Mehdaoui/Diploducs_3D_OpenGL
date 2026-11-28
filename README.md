
# 🦕 Diplodocus 3D – OpenGL

![C++](https://img.shields.io/badge/Language-C++-00599C?logo=cplusplus)
![OpenGL](https://img.shields.io/badge/Graphics-OpenGL-5586A4?logo=opengl)
![Status](https://img.shields.io/badge/Status-Completed-brightgreen)

## 📌 Présentation

Ce projet consiste à modéliser et animer un diplodocus en 3D
à l'aide de C++, OpenGL et FreeGLUT.

Il a été réalisé dans le cadre du module de synthèse d'images
en Licence 3 Informatique à l'Université de Bourgogne.

## ✨ Fonctionnalités

- Modélisation 3D à partir de sphères paramétriques.
- Animation automatique de la queue.
- Ouverture et fermeture interactive de la mâchoire.
- Caméra interactive avec rotation et zoom.
- Deux sources de lumière.
- Affichage en mode fil de fer.
- Environnement 3D avec un sol vert et un soleil.

## 🛠️ Technologies utilisées

- C++
- OpenGL
- FreeGLUT
- GLU

## 🎮 Commandes clavier

| Touche | Action |
|--------|--------|
| ↑ ↓ ← → | Rotation de la caméra |
| z | Zoom avant |
| Z | Zoom arrière |
| M | Ouvrir ou fermer la bouche |
| F | Activer ou désactiver le mode fil de fer |
| Échap | Quitter le programme |

## 🚀 Compilation et exécution sous Linux

Installation des dépendances :

```bash
sudo apt install g++ freeglut3-dev libglu1-mesa-dev libjpeg-dev
```

Compilation :

```bash
g++ main.cpp -o dinosaure -lglut -lGLU -lGL -ljpeg
```

Exécution :

```bash
./dinosaure
```

## 🎯 Objectifs pédagogiques

- Maîtriser les transformations géométriques en 3D.
- Construire des primitives paramétriques.
- Comprendre les mécanismes d'éclairage.
- Développer des animations interactives.
- Manipuler une caméra dans un environnement 3D.

## 👨‍💻 Auteur

**Aiman Mehdaoui**

Licence 3 Informatique – Université de Bourgogne

---
Projet universitaire de synthèse d'images.
