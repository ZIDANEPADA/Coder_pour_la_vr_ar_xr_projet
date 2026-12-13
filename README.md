# Coder pour la VR, l'XR et AR

Application VR realisant une visite 1:1 de la chambre d'internat VR-03.

Elle permet a une famille de distinguer les objets fournis des affaires a
apporter, de tester l'amangement virtuel et de verifier si les objets tiennent
dans les volumes prevus.

## Etat actuel

La scène VR-03 reprend les dimensions générales communiquées et est rendue
séparément pour les deux yeux par NKXR. Le rendu et NKXR sont liés via le kit
R3D 1.1.0, installé hors de ce dépôt dans `Nkentseu/Kits/R3D`. Les dimensions
confirmées des ouvertures sont conservées. Cinq OBJ composés sont importés
depuis `assets/objects/` et rendus dans les deux vues : bureau, chaise, valise,
lampe et une boîte-test S2 explicitement non mesurée. `bed.obj` et
`wardrobe.obj` restent des anciennes références non utilisées. Les modèles
OBJ ne portent pas de matériaux ou textures; le rendu applique des teintes
simples. Le lit et les deux armoires restent assemblés avec des volumes dans
`src/piece/RoomObjects.cpp`. La marge de 5 cm entre le lit et l'armoire est
représentée par une disposition illustrative; sa répartition réelle reste à
confirmer. Voir `docs/SCENE.md` et `docs/PIECE.md`.

Les photos retouchées déclarées par l'équipe sont dans `docs/images/pieces/`.
Les mesures individuelles de temps CPU par image restent à effectuer par les
deux membres sur leurs propres machines.

Le kit R3D 1.1.0 fournit les bibliothèques NKXR/NKRenderer, les shaders et les
tables LTC. Le simulateur démarre depuis l'entrée à 1,70 m, face à la pièce et
légèrement incliné vers le sol; H et R conservent leurs fonctions de diagnostic
et de réinitialisation.
Les validations de compilation et les nouvelles captures sont consignées dans
`docs/VALIDATION_PHASE3.md`.

## Compilation

Le projet utilise le workspace Nkentseu local, Jenga 2.12.1 ou ultérieur et
Clang 18/libc++ (toolchain `llvm-mingw`). Le kit R3D 1.1.0 est installé en
dehors du dépôt dans `Nkentseu/Kits/R3D`; le `Nkentseu.jenga` local charge
ce kit une seule fois avant les projets qui l'utilisent. Dans
`VR03.jenga`, `user3d()` remplace les anciennes dépendances Nkentseu
séparées. N'incluez pas les `.jenga` des modules Nkentseu dans le projet.

Depuis le workspace Nkentseu :

```powershell
jenga build --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug --toolchain llvm-mingw
jenga run --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug --toolchain llvm-mingw
```

Le kit R3D n'est pas copié dans ce dépôt. Il contient NKXR, NKRenderer, les
bibliothèques, les shaders et les tables LTC. Le kit exige Clang/libc++;
la toolchain MinGW GCC ou clang-mingw liée à libstdc++ ne peut pas être mêlée
à ses bibliothèques. NKCode 1.7.2 ou ultérieur fournit une version compatible
de Jenga et du compilateur Clang 18. Le rendu VR-03 demande explicitement
OpenGL; le kit fournit aussi ses ressources DirectX 12.

## Video de demonstration

Lien a ajouter dans la release v1.0.

## Jalon 2 — scènes, objets et locomotion

Cinq fichiers OBJ sont effectivement importés et dessinés : `desk.obj`,
`chair.obj`, `suitcase.obj`, `lamp.obj` et `test_prop.obj`. Le build les copie
à côté de l'exécutable; l'application vérifie l'existence, le nombre de
sommets/indices et rejette le cube de secours de NKRenderer. Chaque fichier
est chargé dans le mesh system de chaque œil stéréo. Les quatre objets
personnels et la boîte-test S2 sont manipulables; la boîte-test est un fixture
d'essai, pas un meuble revendiqué comme réel. Le lit et les deux armoires
restent fixes et procéduraux.

Contrôles du simulateur :

- Pose simulée fixe à l'entrée, `(-0,95, 1,70, 1,10) m`, yaw `-28°` et pitch
  `-16°` vers le sol;
  `NK_XR_SIM_POSE` permet de choisir une autre pose avant le lancement
  (`yaw,pitch,x,y,z`, angles en degrés, position en mètres; pitch négatif vers
  le bas dans NKXR Simulator).
- I/J/K/L : déplacement continu du monde dans le plan horizontal, limité par
  les murs et les volumes AABB des objets.
- T : téléportation cyclique avec fondu noir court.
- Q/E : rotation par paliers de 30°.
- 1 à 3 : refusent la sélection des meubles fixes; 4 à 8 sélectionnent le
  bureau, la chaise, la valise, la lampe ou la boîte-test.
- G : saisir l'objet sélectionné.
- D : tenter le dépôt.
- La sélection peut se faire par numéro (4 à 8) ou via l'action XR de
  sélection/visée; aucune commande clic gauche/droit n'est enregistrée par
  `main.cpp`.
- H : basculer vers la tête de diagnostic.
- R : remettre la vue monde à sa pose générale initiale.
- Tab : activer ou désactiver la vignette périphérique.
- Échap : quitter.

L'écart interpupillaire est fourni au simulateur avec
`sessionDesc.ipdMeters`, dont la valeur par défaut est 0,063 m. Une valeur
locale peut être imposée avant le démarrage avec `NK_XR_SIM_IPD`.

Le mouvement continu ne modifie pas directement la pose suivie : il déplace
la transformation du monde autour de la tête. Le delta temporel est limité à
250 ms et les vecteurs nuls sont ignorés. Le déplacement continu est modéré à
1,35 m/s.

## Captures automatisées

Depuis la racine du workspace Nkentseu, une capture peut être produite après
un nombre déterminé de frames rendues :

```powershell
$env:VR03_AUTO_CAPTURE_FRAME="30"
$env:VR03_AUTO_CAPTURE_NAME="vue_generale"
$env:VR03_AUTO_EXIT_FRAME="35"
$env:VR03_CAPTURE_DIR="C:\chemin\vers\Coder_pour_la_vr_ar_xr_projet\docs\images\captures_jalon2"
.\Build\Bin\Debug-Windows\VR03\VR03.exe
```

La vue gauche est enregistrée sous `_gauche.png` et la vue droite sous
`_droite.png`. `VR03_INITIAL_HEAD_DIAGNOSTIC=1` affiche la tête de diagnostic
au lancement. Les captures doivent être examinées visuellement; leur génération
ne vaut pas validation de la scène.