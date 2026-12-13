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

## Jalon 2 — Sources OBJ, interactions et locomotion

### Géométries visibles

La vérification S2 a révélé une régression : le rendu avait remplacé les OBJ
par des volumes procéduraux, tandis que `NkMeshSystem::Import()` peut renvoyer
un cube de secours quand l'import échoue. La décision de reprise est de charger
les cinq géométries manipulables (`desk.obj`, `chair.obj`, `suitcase.obj`,
`lamp.obj`, `test_prop.obj`) depuis les fichiers déployés et d'utiliser ces
meshes au rendu. L'initialisation vérifie l'existence des fichiers, le handle
différent du cube de secours et des comptes de sommets/indices; elle échoue si
l'une de ces conditions manque. Chaque œil reçoit ses propres handles.

La boîte-test est un fixture S2 identifié et non mesuré, pas un meuble ajouté
à la description de la chambre. Les dimensions des objets personnels restent
approximatives; aucune mesure réelle nouvelle n'est déclarée. Le lit et les
deux armoires restent fixes et procéduraux. Leurs fichiers OBJ unitaires ne
sont pas comptés parmi les cinq objets.

### Interactions

La sélection par numéro n'accepte que les objets mobiles (4 à 8); 1 à 3
identifient les meubles fixes et refusent la saisie. La sélection par regard
ignore aussi les objets fixes et efface une sélection périmée. La saisie
utilise l'action XR « saisir » ou G; IJKL déplace l'objet saisi.
Le dépôt vérifie les limites de la chambre, les collisions avec les autres
objets et les zones de rangement avant d'accepter.

### Locomotion

Le monde est transformé autour de l'utilisateur; la pose suivie par NKXR n'est
pas modifiée directement. T active une téléportation cyclique vers des points
vérifiés, Q/E effectuent des rotations de 30° en conservant la position dans
la pièce, IJKL permet un déplacement continu borné et Tab active ou désactive
la vignette périphérique. Le déplacement continu glisse le long d'un obstacle
sur l'axe encore libre plutôt que de traverser ses limites AABB.

Le vecteur nul est ignoré, les vecteurs sont normalisés lorsqu'ils sont non
nuls et le delta maximal est limité à 250 ms.

## Corrections de reprise (décembre 2026)

### Corrigé

- `src/piece/RoomScene.h` contenait deux `#pragma once` et deux déclarations
  de `SubmitEmptyRoom`; le fichier est nettoyé en un seul en-tête cohérent
  (déclarations de `SubmitEmptyRoom` et `SubmitEmptyRoomAt`).
- Les formes procédurales vérifient la disponibilité du cube de base avant
  l'initialisation; aucune réussite d'import OBJ n'est annoncée.
- La vérification du dépôt utilise les limites réelles de la pièce
  (X ±1,55 m, Z ±1,45 m, hauteur 0 à 2,50 m, compte tenu des dimensions de
  l'objet) au lieu des valeurs 1,50/1,40/2,50.
- Le volume sous le lit est `1,00 × 0,15 × 1,87 m` (défini par les dimensions
  du lit : largeur 1,00 m, longueur 1,87 m, espace libre sous le lit de
  0,15 m).
- Le volume intérieur des armoires est `0,85 × 1,75 × 0,70 m` (dimensions
  intérieures : 85 × 175 × 70 cm).
- Un doublon d'include `NKLogger/NkLog.h` a été supprimé dans `src/main.cpp`.
- Les touches F13 à F18 ajoutent les captures `vue_lit`, `vue_sous_lit`,
  `vue_armoires`, `vue_bureau_chaise`, `vue_coins` et `vue_plafond` dans
  `docs/images/captures_jalon2/`.

### Connu mais non confirmé

- Position de l'armoire du mur gauche.
- Partage des 5 cm autour du lit et de l'armoire sur le mur droit.
- Positions des prises murales et géométrie du luminaire.
Ces valeurs ne sont pas modifiées ni inventées.

## Positionnement procédural déclaré

### Mise à jour S2 préparée pour validation

- Cinq fichiers OBJ composés sont maintenant importés; les logs d'exécution
  doivent confirmer leur lecture pour les deux yeux et les comptes de
  géométrie. Une compilation seule ne valide pas ce chargement.
- `VR03.jenga` utilise explicitement `llvm-mingw`, car `TC_WINDOWS` sélectionnait
  le Clang MSYS2 ucrt64 lié à libstdc++, incompatible avec R3D/libc++.
- Le postbuild déploie les cinq OBJ à côté du binaire. Les chemins d'exécution
  ne dépendent ainsi pas du répertoire courant.
- Un objet-test distinct porte le total des objets à huit; quatre objets
  personnels et cet objet-test sont manipulables. Les trois meubles fixes
  restent non manipulables.
- Ces décisions sont des corrections du code courant; elles ne constituent
  pas des résultats de test. Les procédures individuelles restent à exécuter
  et à documenter par les membres.

`PlaceObjectOnFloor()` centre les objets concernés à la moitié de leur hauteur.
Le mobilier visible est construit par des sous-volumes; ses contacts et
collisions n'ont pas été vérifiés en exécution après la reprise visuelle.

Valeurs déclarées par le code courant (mètres), et non mesures runtime :

- lit : centre `(1.050, 0.153, -0.515)`, dimensions `1.000 × 0.306 × 1.870` ;
- armoire droite : `(1.200, 0.975, 0.910)`, dimensions
  `0.700 × 1.950 × 0.980` ;
- armoire gauche : `(-1.200, 0.975, -0.200)`, mêmes dimensions ; son Z reste
  une hypothèse non mesurée ;
- bureau : `(-0.550, 0.380, 0.750)`, dimensions
  `0.900 × 0.760 × 0.550` ;
- chaise : `(-0.550, 0.450, 0.100)`, dimensions
  `0.480 × 0.900 × 0.480` ;
- valise : `(0.000, 0.150, -0.350)`, dimensions
  `0.600 × 0.300 × 0.400` ;
- lampe : `(-0.200, 1.040, 0.550)`, dimensions
  `0.250 × 0.560 × 0.250`; son centre Y est remonté au niveau du plateau.

Le lit et l'armoire droite se touchent selon les positions déclarées; les
5 cm cumulés sont représentés avec 5 cm côté porte et 0 cm côté fenêtres.
Cette répartition reste illustrative, pas une mesure confirmée.
