# 🚚 Hybrid VRP Solver (C++ / Python) : CVRP & VRPTW

![C++](https://img.shields.io/badge/Core-C++17-blue.svg)
![Python](https://img.shields.io/badge/Wrapper-Python3-yellow.svg)
![Algorithm](https://img.shields.io/badge/Algorithm-Simulated%20Annealing-green)
![Performance](https://img.shields.io/badge/Performance-High-red)

## Présentation

Ce projet implémente un solveur haute performance capable de résoudre deux variantes majeures du problème de tournées de véhicules :
1.  **CVRP (Capacitated VRP)** : Le classique, contraintes de capacité pure.
2.  **VRPTW (VRP with Time Windows)** : Gestion complexe des fenêtres horaires.

L'architecture est **hybride** : le cœur algorithmique est codé en **C++** pour la performance brute, et exposé à **Python** via `pybind11` pour l'analyse de données, le benchmarking et la visualisation.

## Pourquoi ce solveur ?

Contrairement aux bibliothèques génériques, ce solveur utilise une méta-heuristique spécialisée (**Recuit Simulé Hybride**) qui permet de :
* **Battre les standards industriels** (Google OR-Tools Routing) sur le CVRP classique.
* **Approcher l'optimalité mathématique** (à ~3%) sur le VRPTW complexe.
* **Passer à l'échelle** sur des instances de 150+ clients en quelques secondes.

## Benchmarks & Résultats

Le solveur a été comparé à deux références mondiales :
* **Google OR-Tools (RoutingModel)** : L'heuristique standard de l'industrie.
* **Google CP-SAT** : Le solveur de Programmation par Contraintes (pour la preuve d'optimalité).

### 1. CVRP : Supériorité sur l'existant
Sur le problème classique capacité, le solveur C++ démontre une efficacité redoutable.

* **Performance :** Il parvient à battre la solution de Google OR-Tools avec un **Gap de -1% ou mieux** (coût inférieur) tout en étant **4x plus rapide** (1.3s vs 5.0s).
* **Précision :** Sur les petites instances, il converge systématiquement vers la solution **Optimale (Gap 0.00%)**.

*![alt text](image.png)*

### 2. VRPTW : Robustesse & Scalabilité
Sur le problème avec fenêtres horaires, le solveur maintient une qualité exceptionnelle face à la complexité.

* **Proximité de l'Optimal :** Sur 100 clients, l'algorithme trouve en général une solution aux alentours de **~3%** de l'optimum mathématique prouvé par CP-SAT.
* **Scalabilité :** Il gère des instances de **150 clients** en ~16 secondes, là où les solveurs exacts échouent à converger (Time Limit).

*![alt text](image-2.png)*

## Fonctionnalités Techniques

* **Algorithmes :**
    * Construction Gloutonne (Greedy) adaptée TW.
    * Recuit Simulé (Simulated Annealing) avec opérateurs de voisinage LNS (Large Neighborhood Search).
    * Multi-Start Strategy pour éviter les minimums locaux.
* **Binding Python :**
    * Module compilé `.pyd` importable directement en Python.
    * Conversion automatique des structures de données C++ <=> Python.
* **Visualisation :**
    * Tracé des routes 2D avec Matplotlib.
    * Diagrammes de Gantt pour la validation des contraintes horaires.

## Structure du Projet

* `src/` : Code source C++ (`Solver.cpp`, `Instance.cpp`, `bindings.cpp`).
* `demo.ipynb` : **Notebook principal**. Contient les démos, les preuves d'optimalité et les visualisations.
* `build/` : Dossier de compilation (CMake).

## Compilation

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release