# Coder pour la VR, l'XR et l'AR

Application VR réalisant une visite à l'échelle 1:1 de la chambre d'internat VR-03.

Elle permet à une famille de distinguer les objets fournis des affaires à apporter, de tester l'aménagement virtuel et de vérifier si les objets tiennent dans les volumes prévus.

## État actuel

La scène VR-03 reprend les dimensions générales communiquées et est rendue séparément pour les deux yeux par NKXR. Le rendu et NKXR sont liés via le kit R3D 1.1.0, installé hors de ce dépôt dans `Nkentseu/Kits/R3D`.

Les dimensions confirmées des ouvertures sont conservées. Cinq OBJ composés sont importés depuis `assets/objects/` et rendus dans les deux vues : bureau, chaise, valise, lampe et boîte-test S2 explicitement non mesurée. `bed.obj` et `wardrobe.obj` restent des anciennes références non utilisées.

Les modèles OBJ ne portent pas de matériaux ou de textures ; le rendu applique des teintes simples. Le lit et les deux armoires restent assemblés avec des volumes dans `src/piece/RoomObjects.cpp`. La marge de 5 cm entre le lit et l'armoire est représentée par une disposition illustrative ; sa répartition réelle reste à confirmer. Voir `docs/SCENE.md` et `docs/PIECE.md`.

Les photos retouchées déclarées par l'équipe sont dans `docs/images/pieces/`.

Le kit R3D 1.1.0 fournit les bibliothèques NKXR/NKRenderer, les shaders et les tables LTC. Le simulateur démarre depuis l'entrée à 1,70 m, face à la pièce et légèrement incliné vers le sol. H et R conservent leurs fonctions de diagnostic et de réinitialisation.

Les validations de compilation et les nouvelles captures sont consignées dans `docs/VALIDATION_PHASE3.md`.

## Jalon 4 — comparaison mono/stéréo et optimisation

Le Jalon 4 porte sur l'étude du coût du rendu stéréoscopique et l'évaluation d'une optimisation du traitement graphique.

### Modes de rendu

Deux modes de rendu sont disponibles :

- **Stéréo** : mode par défaut, avec un rendu distinct pour l'œil gauche et l'œil droit.
- **Mono** : mode de comparaison permettant de mesurer le coût du rendu avec une seule vue.

Le mode mono peut être activé avant le lancement avec la variable d'environnement :

```powershell
$env:VR03_RENDER_MODE="mono"
```

Pour revenir au rendu stéréo, supprimer la variable ou utiliser une valeur différente de `mono` :

```powershell
Remove-Item Env:VR03_RENDER_MODE -ErrorAction SilentlyContinue
```

Le mode stéréo reste le comportement par défaut.

### Optimisation évaluée

L'optimisation étudiée consiste à calculer la matrice du monde une seule fois par image, au lieu de répéter ce calcul pour les différentes vues.

L'objectif était de réduire le travail CPU associé au rendu stéréoscopique.

### Résultats des mesures

Les campagnes S4 ont été réalisées sur Windows 11, avec un processeur Intel Core i7-7820HQ, une carte graphique NVIDIA GeForce 940MX et le rendu OpenGL.

Sur les 676 premières images communes retenues pour la comparaison :

| Configuration | Temps CPU moyen par image |
|---|---:|
| Mono avant optimisation | 29,845 ms |
| Stéréo avant optimisation | 56,299 ms |
| Mono après optimisation | 29,815 ms |
| Stéréo après optimisation | 56,303 ms |

Avant optimisation, le surcoût stéréo par rapport au mode mono est de 26,454 ms par image, soit environ 88,6 %.

Après optimisation, le temps moyen du mode stéréo est de 56,303 ms, contre 56,299 ms avant optimisation. Aucun gain mesurable significatif n'a donc été constaté sur cette campagne.

Ces résultats indiquent que le calcul de la matrice du monde n'était pas, à lui seul, un facteur limitant suffisamment important pour améliorer le temps CPU mesuré.

### Fichiers de mesures

Les données brutes des campagnes S4 sont conservées dans `mesures/` :

- `S4_BASELINE_MONO.csv`
- `S4_BASELINE_STEREO.csv`
- `S4_BASELINE_STEREO_2.csv`
- `S4_OPTIMIZED_MONO.csv`
- `S4_OPTIMIZED_STEREO.csv`

Le bilan et l'interprétation des résultats sont consignés dans `docs/S4_AVANCEMENT.md` et `MESURES.md`.

### Limites et travaux restants

Les campagnes stéréo n'ont pas toutes atteint les 1 500 images prévues. Les résultats présentés reposent sur les 676 premières images communes retenues pour la comparaison.

Les mesures GPU en FPS et en temps GPU ne sont pas disponibles dans ces campagnes. Les mesures individuelles sur les machines des deux membres restent également à compléter lorsque les conditions matérielles le permettront.

Aucune validation visuelle ou mesure individuelle supplémentaire n'est considérée comme réalisée sans preuve correspondante.

## Compilation

Le projet utilise le workspace Nkentseu local, Jenga 2.12.1 ou ultérieur et Clang 18/libc++ (toolchain `msys2-clang64`).

Le kit R3D 1.1.0 est installé en dehors du dépôt dans `Nkentseu/Kits/R3D`. Le `Nkentseu.jenga` local charge ce kit une seule fois avant les projets qui l'utilisent.

Dans `VR03.jenga`, `user3d()` remplace les anciennes dépendances Nkentseu séparées. N'incluez pas les `.jenga` des modules Nkentseu dans le projet.

Depuis le workspace Nkentseu :

```powershell
jenga build --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug --toolchain msys2-clang64
jenga run --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug --toolchain msys2-clang64
```

Le kit R3D n'est pas copié dans ce dépôt. Il contient NKXR, NKRenderer, les bibliothèques, les shaders et les tables LTC.

Le kit exige Clang/libc++ ; la toolchain MinGW GCC ou clang-mingw liée à libstdc++ ne peut pas être mêlée à ses bibliothèques. NKCode 1.7.2 ou ultérieur fournit une version compatible de Jenga et du compilateur Clang 18.

Le rendu VR-03 demande explicitement OpenGL ; le kit fournit aussi ses ressources DirectX 12.

## Vidéo de démonstration

Lien à ajouter dans la release `v1.0`.

## Jalon 3 — panneau et son spatial

Le panneau d'information est intégré au mur du fond, entre les fenêtres, dans l'axe de la pose initiale. Ses caractères sont des quads 3D générés localement depuis une police bitmap 4x7, en blanc sur fond sombre ; ce chemin évite le mesh texte de R3D 1.1.0, dont le générateur ne fournit pas d'indices de triangles.

Les meshes du panneau sont créés séparément pour chaque œil et suivent la transformation de la chambre pendant les déplacements. L'aide 2D du simulateur reste réservée aux commandes et à l'état de la session.

Une ambiance en boucle est chargée depuis `assets/audio/ambient_room.wav`.

La voix mono est placée à `(1,25, 1,65, -0,55)` m dans le repère local de la chambre. VR-03 calcule l'atténuation inverse (0,75–4,50 m, rolloff 1,35) et le panning selon l'orientation du listener, puis applique ces gains à la voix NKAudio.

Ce calcul local évite le panner positionnel NKAudio actuel, dont la plage angulaire peut inverser un canal. Le HRTF reste désactivé : son azimut ne suit pas l'orientation du listener dans l'implémentation actuelle. La position de l'auditeur suit les deux yeux du simulateur.

Le build copie les fichiers OBJ et le WAV dans le dossier `assets/` situé à côté de l'exécutable.

La liaison Windows conserve actuellement `--allow-multiple-definition` : sans cette option, le linker rencontre des définitions `bad_function_call` dupliquées entre NKGLSlang et libc++. Le build et un démarrage court passent, mais l'incohérence de provenance des archives reste à résoudre au niveau du kit avant de considérer ces avertissements comme éliminés.

## Jalon 2 — scènes, objets et locomotion

Cinq fichiers OBJ sont effectivement importés et dessinés : `desk.obj`, `chair.obj`, `suitcase.obj`, `lamp.obj` et `test_prop.obj`.

Le build les copie à côté de l'exécutable ; l'application vérifie l'existence, le nombre de sommets/indices et rejette le cube de secours de NKRenderer.

Chaque fichier est chargé dans le mesh system de chaque œil stéréo. Les quatre objets personnels et la boîte-test S2 sont manipulables ; la boîte-test est un fixture d'essai, pas un meuble revendiqué comme réel.

Le lit et les deux armoires restent fixes et procéduraux.

### Contrôles du simulateur

- Pose simulée fixe à l'entrée, `(0,05, 1,70, 1,10) m`, yaw `0°` vers le mur du panneau et pitch `-12°` vers le sol.
- `NK_XR_SIM_POSE` permet de choisir une autre pose avant le lancement (`yaw,pitch,x,y,z`, angles en degrés, position en mètres ; pitch négatif vers le bas dans NKXR Simulator).
- Action XR `MOVE_RIGHT` : déplacement continu du monde dans le plan horizontal, limité par les murs et les volumes AABB des objets. Aucun raccourci clavier I/J/K/L n'est actuellement enregistré.
- T : téléportation cyclique avec fondu noir court.
- Q/E : rotation par paliers de 30°.
- 1 à 3 : refusent la sélection des meubles fixes ; 4 à 8 sélectionnent le bureau, la chaise, la valise, la lampe ou la boîte-test.
- G : saisir l'objet sélectionné.
- D : tenter le dépôt.
- La sélection peut se faire par numéro (4 à 8) ou via l'action XR de sélection/visée ; aucune commande clic gauche/droit n'est enregistrée par `main.cpp`.
- H : basculer vers la tête de diagnostic.
- R : remettre la vue monde à sa pose générale initiale.
- Tab : activer ou désactiver la vignette périphérique.
- Échap : quitter.

L'écart interpupillaire est fourni au simulateur avec `sessionDesc.ipdMeters`, dont la valeur par défaut est 0,063 m. Une valeur locale peut être imposée avant le démarrage avec `NK_XR_SIM_IPD`.

Le mouvement continu ne modifie pas directement la pose suivie : il déplace la transformation du monde autour de la tête. Le delta temporel est limité à 250 ms et les vecteurs nuls sont ignorés. Le déplacement continu est modéré à 1,35 m/s.

## Captures automatisées

Depuis la racine du workspace Nkentseu, une capture peut être produite après un nombre déterminé de frames rendues :

```powershell
$env:VR03_AUTO_CAPTURE_FRAME="30"
$env:VR03_AUTO_CAPTURE_NAME="vue_generale"
$env:VR03_AUTO_EXIT_FRAME="35"
$env:VR03_CAPTURE_DIR="C:\chemin\vers\Coder_pour_la_vr_ar_xr_projet\docs\images\captures_jalon2"
.\Build\Bin\Debug-Windows\VR03\VR03.exe
```

La vue gauche est enregistrée sous `_gauche.png` et la vue droite sous `_droite.png`.

`VR03_INITIAL_HEAD_DIAGNOSTIC=1` affiche la tête de diagnostic au lancement.

Les captures doivent être examinées visuellement ; leur génération ne vaut pas validation de la scène.