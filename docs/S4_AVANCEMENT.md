# Suivi du jalon S4 - VR-03

## Phase 1 - analyse ciblée

**Statut : terminée le 23 décembre 2026.**

### État Git avant intervention

- Branche : `main`, en retard d'un commit sur `origin/main`.
- Modification préexistante : `journal/23P023.md`.
- Fichier non suivi préexistant : `src/main.cpp`.
- Aucun commit ni changement de branche n'a été effectué pendant la phase 1.

### Fichiers consultés

- `src/main.cpp`
- `src/piece/RoomScene.cpp`
- `src/piece/RoomObjects.cpp`
- `src/piece/RoomScene.h`
- `src/piece/RoomObjects.h`
- `VR03.jenga`
- `README.md`
- `MESURES.md`
- `docs/SCENE.md`
- `docs/PIECE.md`
- `journal/23P023.md`
- `mesures/23P028.csv`
- `mesures/23P023.csv`
- R3D 1.1.0 : `Nkentseu/Kits/R3D/README.md`, `include/NKXR/NkXrTypes.h`

### Fonctionnement actuel

- La frame XR attend les deux poses puis démarre le compositeur.
- Deux cibles hors écran et deux swapchains sont utilisées, une pour l'œil gauche
  et une pour l'œil droit.
- Chaque œil utilise son propre `NkRenderer`, sa caméra `MakeCamera()` construite
  depuis le FOV asymétrique, son graphe de rendu et sa soumission 3D.
- Les vues gauche/droite sont composées côte à côte dans la fenêtre puis soumises
  au runtime XR avec `EndFrame()`.
- Le code mesure le temps CPU écoulé entre `compositor->BeginFrame()` et
  `session->EndFrame()`. Il comprend les deux vues et leur composition.
- Après 60 frames de chauffe, les moyennes sont enregistrées par lots de 300
  frames; les campagnes peuvent produire un CSV par le jeu de variables
  `VR03_CAMPAIGN_MEMBER`, `VR03_CAMPAIGN_ID` et `VR03_CAMPAIGN_TARGET`.

### Mesures déjà disponibles

- Une campagne technique automatisée précédente existe dans `MESURES.md` :
  quatre moyennes de lot, entre 15,572 ms et 15,959 ms sur DELL,
  i7-7820HQ, NVIDIA 940MX, Windows 11, OpenGL.
- Les fichiers bruts `mesures/23P028.csv` et `mesures/23P023.csv` contiennent
  des mesures précédentes déjà consignées comme non personnelles.
- Ils mesurent la frame stéréo complète, mais pas encore séparément le coût
  mono/stéréo ni l'effet d'une optimisation.

### Mesure réalisable

- Un mode mono doit être ajouté uniquement pour les tests : rendre les deux yeux
  avec la même vue peut servir de référence, mais le vrai coût mono XR doit
  être confirmé avec une vue unique si les API le permettent.
- Une campagne stéréo et une campagne mono peuvent reprendre exactement le même
  nombre de frames, la même chauffe, le même backend et la même pose.
- Aucun FPS GPU ni valeur GPU n'est actuellement déclaré. Les résultats doivent
  rester exprimés en temps CPU mesuré, sans extrapoler un FPS GPU.

### Optimisation prévue

- Partir d'une modification simple permettant une comparaison claire.
- Candidat initial : éviter les soumissions de géométrie inutile ou les
  recalculs identiques entre les deux yeux lorsque les données sont invariantes
  par œil.
- Ne retenir cette optimisation que si elle peut être séparée d'autres changements
  et vérifiée avant/après.

### Prochaine action exacte

1. Vérifier que les anciennes informations du dépôt restent présentes après
   les ajouts ciblés.
2. Relire seulement les extrêmes des nouveaux CSV si une campagne complémentaire
   est demandée.
3. Réaliser une campagne stéréo plus longue sur une machine maintenue active
   jusqu'à 1500 frames; aucune nouvelle optimisation n'est proposée à ce stade.

## Phase 2 - mesure du coût stéréo

**Statut : terminée avec limites le 23 décembre 2026.**

Mode mono ajouté comme variante contrôlée par `VR03_RENDER_MODE=mono`.
Le mode stéréo reste la valeur par défaut. L'interrupteur utilise une vue
gauche pour la soumission mono des deux yeux afin de permettre une campagne
technique sans modifier le chemin stéréo normal.

Résultats sur les premières 676 frames communes :

- Mono avant optimisation : 29,845 ms.
- Stéréo avant optimisation : 56,299 ms.
- Surcoût mesuré : 26,454 ms, soit 88,6 % par rapport au mono.

La campagne mono est complète avec 1500 frames. Les campagnes stéréo ont été
interrompues par l'environnement avant 1500 frames, donc leurs résumés sont
considérés comme partiels.

## Phase 3 - optimisation

**Statut : terminée le 23 décembre 2026.**

Modification appliquée dans `src/main.cpp` : calcul unique de
`chambre::BuildWorldTransform(comfort)` avant la boucle des yeux, avec
réutilisation pour les deux vues.

Cette modification est limitée, ne change pas la géométrie ni les vues et
préserve le rendu stéréo par défaut.

## Phase 4 - mesure après optimisation

**Statut : terminée avec limite le 23 décembre 2026.**

- Mono après optimisation : 29,815 ms sur les 676 premières frames communes.
- Stéréo après optimisation : 56,303 ms sur les 676 premières frames communes.
- Gain mono : environ 0,030 ms.
- Gain stéréo : -0,004 ms, soit aucune différence mesurable.

La campagne stéréo optimisée a fourni 848 frames. Comme les deux campagnes
stéréo ne sont pas à 1500, elles ne sont pas comparées sur 1500 frames.

## Phase 5 - documentation

**Statut : terminée le 23 décembre 2026.**

Ajout ciblé d'une section S4 dans `MESURES.md`, sans écraser les résultats
existants. Mise à jour de ce fichier de suivi.

## Fichiers modifiés

- `src/main.cpp` : mode mono de campagne et cache de la transformation monde.
- `MESURES.md` : section S4 complète.
- `docs/S4_AVANCEMENT.md` : suivi de toutes les phases.

## Fichiers créés

- `mesures/S4_BASELINE_MONO.csv`
- `mesures/S4_BASELINE_STEREO.csv`
- `mesures/S4_BASELINE_STEREO_2.csv`
- `mesures/S4_OPTIMIZED_MONO.csv`
- `mesures/S4_OPTIMIZED_STEREO.csv`

## Commandes exécutées

- `jenga build --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug --toolchain msys2-clang64`
- Exécution mono/stéréo avec `NK_GFX_BACKEND=opengl`.
- Commandes PowerShell de calcul des moyennes sur les premières 676 frames.

## Résultat de compilation

- Build réussi après l'ajout du mode mono et après l'optimisation.
- Trois avertissements de linkage subsistent concernant des symboles dupliqués
  `std::__1::bad_function_call` entre NKGLSlang et libc++.
- Aucun avertissement supplémentaire lié aux modifications a été observé.

## Problèmes rencontrés

- Plusieurs exécutions stéréo se sont arrêtées avant 1500 frames.
- Les résultats stéréo ne représentent donc pas une campagne complète.
- Aucun FPS GPU n'est disponible dans les données actuelles.
- Aucun test visuel personnel n'est déclaré.

## Tâches restantes

- Relancer une campagne stéréo à 1500 frames sur une machine maintenue active.
- Vérifier visuellement que le mode mono de mesure ne reste pas activé par
  défaut sans utiliser `VR03_RENDER_MODE=mono`.
- Éventuellement mesurer plusieurs relancements stéréo pour obtenir une médiane
  plus robuste.
