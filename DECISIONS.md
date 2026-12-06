# Decisions

## Semaine du 30 novembre au 6 decembre 2026

### Probleme

Des difficultés de rendu graphique ont été rencontrées lors de l'exécution du simulateur VR-03. Malgré une compilation réussie de l'ensemble des 26 projets et l'activation d'OpenGL 4.6, la fenêtre du simulateur reste presque entièrement noire. La scène 3D, comprenant la pièce vide, la tête et les deux yeux, n'est donc pas visible.

Les investigations ont également révélé des difficultés liées aux backends graphiques, aux ressources de rendu et à la présentation des images intermédiaires.

### Solutions envisagees

- Utiliser DirectX 11 ou DirectX 12 : explorer ces backends comme alternatives à OpenGL pour vérifier si le problème provient du système de rendu graphique.

- Corriger et conserver le backend OpenGL : examiner les shaders, les framebuffers, les rendertargets et la composition finale afin d'identifier et de corriger l'origine de l'écran noir.

- Simplifier temporairement le rendu : contourner le rendu stéréo et les rendertargets pour tester directement l'affichage d'éléments simples dans la fenêtre principale.

### Solution retenue

Conserver OpenGL comme backend graphique principal et poursuivre le diagnostic de son pipeline de rendu. Les backends DirectX 11 et DirectX 12 ont été retirés du chemin final. Des corrections ont été apportées à la gestion des shaders et au déploiement des ressources graphiques.

La prochaine étape consiste à isoler le problème en testant successivement le rendu direct, les framebuffers, les rendertargets et leur composition finale, avant de réintroduire progressivement la scène 3D complète.

### Justification

OpenGL 4.6 a été correctement initialisé sur la machine de développement, équipée d'une carte graphique NVIDIA GeForce 940MX. Il n'est donc pas justifié de conclure à une incompatibilité totale avec OpenGL.

Le maintien de ce backend permet de conserver une configuration déjà fonctionnelle au niveau de l'initialisation et de la compilation, tout en concentrant les efforts sur le problème réel d'affichage.
