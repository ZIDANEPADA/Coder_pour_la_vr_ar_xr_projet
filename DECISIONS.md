# Décisions

## Semaine du 30 novembre au 6 décembre 2026

### Problème

Des difficultés de rendu graphique ont été rencontrées lors de l'exécution du simulateur VR-03. Malgré une compilation réussie de l'ensemble des 26 projets et l'activation d'OpenGL 4.6, la fenêtre du simulateur reste presque entièrement noire. La scène 3D, comprenant la pièce vide, la tête et les deux yeux, n'est donc pas visible.

Les investigations ont également révélé des difficultés liées aux backends graphiques, aux ressources de rendu et à la présentation des images intermédiaires.

### Solutions envisagées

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

La vérification S2 a révélé une régression : le rendu avait remplacé les OBJ par des volumes procéduraux, tandis que `NkMeshSystem::Import()` peut renvoyer un cube de secours quand l'import échoue.

La décision de reprise est de charger les cinq géométries manipulables (`desk.obj`, `chair.obj`, `suitcase.obj`, `lamp.obj`, `test_prop.obj`) depuis les fichiers déployés et d'utiliser ces meshes au rendu.

L'initialisation vérifie l'existence des fichiers, le handle différent du cube de secours et les comptes de sommets et d'indices ; elle échoue si l'une de ces conditions manque. Chaque œil reçoit ses propres handles.

La boîte-test est un fixture S2 identifié et non mesuré, pas un meuble ajouté à la description de la chambre. Les dimensions des objets personnels restent approximatives ; aucune mesure réelle nouvelle n'est déclarée.

Le lit et les deux armoires restent fixes et procéduraux. Leurs fichiers OBJ unitaires ne sont pas comptés parmi les cinq objets.

### Interactions

La sélection par numéro n'accepte que les objets mobiles (4 à 8) ; 1 à 3 identifient les meubles fixes et refusent la saisie.

La sélection par regard ignore aussi les objets fixes et efface une sélection périmée. La saisie utilise l'action XR « saisir » ou G ; IJKL déplace l'objet saisi.

Le dépôt vérifie les limites de la chambre, les collisions avec les autres objets et les zones de rangement avant d'accepter.

### Locomotion

Le monde est transformé autour de l'utilisateur ; la pose suivie par NKXR n'est pas modifiée directement.

T active une téléportation cyclique vers des points vérifiés, Q/E effectuent des rotations de 30° en conservant la position dans la pièce, IJKL permet un déplacement continu borné et Tab active ou désactive la vignette périphérique.

Le déplacement continu glisse le long d'un obstacle sur l'axe encore libre plutôt que de traverser ses limites AABB.

Le vecteur nul est ignoré, les vecteurs sont normalisés lorsqu'ils sont non nuls et le delta maximal est limité à 250 ms.

## Corrections de reprise — décembre 2026

### Corrigé

- `src/piece/RoomScene.h` contenait deux `#pragma once` et deux déclarations de `SubmitEmptyRoom` ; le fichier est nettoyé en un seul en-tête cohérent (déclarations de `SubmitEmptyRoom` et `SubmitEmptyRoomAt`).
- Les formes procédurales vérifient la disponibilité du cube de base avant l'initialisation ; aucune réussite d'import OBJ n'est annoncée.
- La vérification du dépôt utilise les limites réelles de la pièce (X ±1,55 m, Z ±1,45 m, hauteur 0 à 2,50 m, compte tenu des dimensions de l'objet) au lieu des valeurs 1,50/1,40/2,50.
- Le volume sous le lit est `1,00 × 0,15 × 1,87 m` (défini par les dimensions du lit : largeur 1,00 m, longueur 1,87 m, espace libre sous le lit de 0,15 m).
- Le volume intérieur des armoires est `0,85 × 1,75 × 0,70 m` (dimensions intérieures : 85 × 175 × 70 cm).
- Un doublon d'include `NKLogger/NkLog.h` a été supprimé dans `src/main.cpp`.
- Les touches F13 à F18 ajoutent les captures `vue_lit`, `vue_sous_lit`, `vue_armoires`, `vue_bureau_chaise`, `vue_coins` et `vue_plafond` dans `docs/images/captures_jalon2/`.

### Connu mais non confirmé

- Position de l'armoire du mur gauche.
- Partage des 5 cm autour du lit et de l'armoire sur le mur droit.
- Positions des prises murales et géométrie du luminaire.

Ces valeurs ne sont pas modifiées ni inventées.

## Positionnement procédural déclaré

### Mise à jour S2 préparée pour validation

- Cinq fichiers OBJ composés sont importés ; les logs d'exécution doivent confirmer leur lecture pour les deux yeux et les comptes de géométrie. Une compilation seule ne valide pas ce chargement.
- `VR03.jenga` utilise explicitement `msys2-clang64`, car `TC_WINDOWS` sélectionnait le Clang MSYS2 ucrt64 lié à libstdc++, incompatible avec R3D/libc++.
- Le postbuild déploie les cinq OBJ à côté du binaire. Les chemins d'exécution ne dépendent ainsi pas du répertoire courant.
- Un objet-test distinct porte le total des objets à huit ; quatre objets personnels et cet objet-test sont manipulables. Les trois meubles fixes restent non manipulables.
- Ces décisions sont des corrections du code courant ; elles ne constituent pas des résultats de test. Les procédures individuelles restent à exécuter et à documenter par les membres.

`PlaceObjectOnFloor()` centre les objets concernés à la moitié de leur hauteur. Le mobilier visible est construit par des sous-volumes ; ses contacts et collisions n'ont pas été vérifiés en exécution après la reprise visuelle.

Valeurs déclarées par le code courant (mètres), et non mesures runtime :

- lit : centre `(1.050, 0.153, -0.515)`, dimensions `1.000 × 0.306 × 1.870` ;
- armoire droite : `(1.200, 0.975, 0.910)`, dimensions `0.700 × 1.950 × 0.980` ;
- armoire gauche : `(-1.200, 0.975, -0.200)`, mêmes dimensions ; son Z reste une hypothèse non mesurée ;
- bureau : `(-0.550, 0.380, 0.750)`, dimensions `0.900 × 0.760 × 0.550` ;
- chaise : `(-0.550, 0.450, 0.100)`, dimensions `0.480 × 0.900 × 0.480` ;
- valise : `(0.000, 0.150, -0.350)`, dimensions `0.600 × 0.300 × 0.400` ;
- lampe : `(-0.200, 1.040, 0.550)`, dimensions `0.250 × 0.560 × 0.250` ; son centre Y est remonté au niveau du plateau.

Le lit et l'armoire droite se touchent selon les positions déclarées ; les 5 cm cumulés sont représentés avec 5 cm côté porte et 0 cm côté fenêtres. Cette répartition reste illustrative, pas une mesure confirmée.

## Jalon 3 — Panneau dans l'espace et son spatial

### Panneau d'information

Le panneau est une surface 3D sombre sur le mur opposé à l'entrée, entre les deux fenêtres. Il se trouve dans l'axe de la pose initiale.

Les caractères sont constitués de quads 3D générés localement depuis une police bitmap 4x7, en blanc sur fond sombre. Cette solution évite de dépendre du générateur de mesh texte de R3D 1.1.0, dont le fonctionnement ne fournit pas les indices de triangles nécessaires dans le chemin initialement étudié.

Les meshes du panneau sont créés pour les deux yeux et suivent la transformation de la chambre pendant les déplacements. La même transformation de confort est appliquée à la surface et au texte afin que le panneau reste fixé à la chambre.

L'aide 2D du simulateur reste réservée aux commandes et à l'état de la session. Elle ne duplique pas le message du panneau 3D.

### Ambiance sonore spatiale

Une ressource WAV mono générée pour ce projet est déployée dans `assets/audio/ambient_room.wav`.

Elle contient une ambiance discrète de pièce avec un souffle filtré et une composante basse. NKAudio la charge avec `AudioLoader::Load()` et la boucle via `VoiceParams::looping`.

La voix mono est placée à `(1,25, 1,65, -0,55)` m dans le repère local de la pièce.

Le calcul local de l'atténuation inverse utilise une distance minimale de 0,75 m, une distance maximale de 4,50 m et un rolloff de 1,35. Le panning est calculé selon l'orientation du listener, puis les gains sont appliqués à la voix NKAudio.

Ce calcul local évite de dépendre du panner positionnel NKAudio actuel, dont la plage angulaire peut inverser un canal.

Le HRTF NKAudio reste désactivé : son implémentation actuelle calcule l'azimut sans tenir compte correctement de l'orientation du listener. Son activation risquerait donc de produire une direction sonore incorrecte lorsque la tête tourne.

La position de l'auditeur suit les deux yeux du simulateur. Le moteur audio est initialisé une seule fois au démarrage et arrêté avant de libérer le sample lors de la fermeture.

### Validation et limites audio

L'ambiance a été entendue à la position initiale du simulateur. Cette observation ne suffit cependant pas à valider complètement l'atténuation, la directivité ou le comportement sonore pendant les déplacements et les rotations.

Ces vérifications restent à effectuer avant de déclarer le son spatial entièrement validé.

### Avertissements de liaison Windows

La chaîne MSYS2 clang64 permet de compiler le programme avec libc++, comme l'exige R3D 1.1.0.

La liaison sans `--allow-multiple-definition` échoue néanmoins sur des définitions en double de `std::__1::bad_function_call` apportées par `NKGLSlang.lib` et `libc++.a`.

L'option est conservée car le build sans elle échoue ; elle fait choisir au linker l'une des définitions en conflit et ne corrige pas la provenance ou l'ABI des archives.

Un démarrage court du simulateur a fonctionné, mais cela ne démontre pas l'innocuité générale de ce conflit : le kit/glslang doit être reconstruit avec une chaîne cohérente avant de retirer cette tolérance ou de considérer le risque résolu.

## Jalon 4 — Comparaison mono/stéréo et optimisation

### Problématique

Le rendu stéréoscopique nécessite de produire une image pour chacun des deux yeux. Il est donc nécessaire d'évaluer son coût par rapport à un rendu mono et d'étudier une optimisation du traitement graphique.

L'objectif est de disposer de mesures comparables avant et après optimisation, sans supposer qu'une modification du code entraîne nécessairement un gain de performance.

### Décisions techniques

Deux modes de rendu sont conservés :

- le mode stéréo, utilisé par défaut, avec un rendu distinct pour l'œil gauche et l'œil droit ;
- le mode mono, utilisé comme référence de comparaison avec une seule vue.

Le mode mono est activé avant le lancement avec la variable d'environnement `VR03_RENDER_MODE=mono`. En l'absence de cette valeur, le rendu stéréo est conservé.

L'optimisation évaluée consiste à calculer la matrice du monde une seule fois par image, afin d'éviter de répéter inutilement ce calcul entre les vues.

### Conditions expérimentales

Les campagnes de mesure S4 ont été réalisées dans les conditions suivantes :

- Système : Windows 11.
- Processeur : Intel Core i7-7820HQ.
- Carte graphique : NVIDIA GeForce 940MX.
- Backend graphique : OpenGL.
- Mesure étudiée : temps CPU moyen par image.
- Comparaison : mono et stéréo, avant et après optimisation.

Les mesures sont conservées dans les fichiers CSV du répertoire `mesures/`.

### Résultats retenus

Sur les 676 premières images communes retenues pour la comparaison :

| Configuration | Temps CPU moyen par image |
|---|---:|
| Mono avant optimisation | 29,845 ms |
| Stéréo avant optimisation | 56,299 ms |
| Mono après optimisation | 29,815 ms |
| Stéréo après optimisation | 56,303 ms |

Le surcoût stéréo avant optimisation est de 26,454 ms par image, soit environ 88,6 % par rapport au temps mono.

Après optimisation, le temps moyen en stéréo passe de 56,299 ms à 56,303 ms. Aucun gain mesurable significatif n'est donc constaté sur cette campagne.

### Décision retenue

Conserver le calcul de la matrice du monde une seule fois par image, car cette organisation évite un calcul redondant.

Cependant, ne pas présenter cette modification comme une optimisation ayant amélioré les performances : les mesures disponibles ne montrent pas de réduction du temps CPU moyen en stéréo.

Les résultats doivent être interprétés comme une observation expérimentale et non comme la preuve que l'optimisation est inutile dans toutes les configurations.

### Limites expérimentales

Les campagnes stéréo n'ont pas toutes atteint les 1 500 images initialement prévues. La comparaison présentée repose sur les 676 premières images communes.

Les mesures GPU en FPS et en temps GPU ne sont pas disponibles dans ces campagnes. Les résultats ne permettent donc pas de conclure sur le coût GPU du rendu stéréoscopique.

Les séries individuelles sur les machines des deux membres restent à compléter lorsque les conditions matérielles le permettront.

Aucune mesure individuelle, capture ou validation visuelle supplémentaire ne doit être déclarée réalisée sans preuve correspondante.

### Fichiers et traçabilité

Les fichiers de mesures S4 sont :

- `mesures/S4_BASELINE_MONO.csv`
- `mesures/S4_BASELINE_STEREO.csv`
- `mesures/S4_BASELINE_STEREO_2.csv`
- `mesures/S4_OPTIMIZED_MONO.csv`
- `mesures/S4_OPTIMIZED_STEREO.csv`

Les résultats et leur interprétation sont également consignés dans :

- `MESURES.md`
- `docs/S4_AVANCEMENT.md`
- `journal/23P023.md`

Ces documents doivent rester cohérents avec les données brutes et les conditions expérimentales réellement utilisées.

## Principes de validation du projet

Les décisions techniques, les modifications du code et les résultats expérimentaux sont distingués dans la documentation.

Une compilation réussie ne prouve pas à elle seule le fonctionnement visuel ou interactif d'une fonctionnalité.

La génération d'une capture ne constitue pas une validation visuelle tant que son contenu n'a pas été examiné.

Les mesures doivent être accompagnées de leurs conditions d'exécution et conservées dans les fichiers prévus à cet effet.

Les hypothèses géométriques non confirmées doivent rester identifiées comme telles. Aucune mesure physique, validation personnelle ou participation humaine ne doit être inventée ou déclarée sans preuve.