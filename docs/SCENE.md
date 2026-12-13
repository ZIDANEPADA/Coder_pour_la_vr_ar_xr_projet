# Scène initiale VR-03

## Contenu implémenté

- Volume intérieur de 3,10 m × 2,90 m × 2,50 m, avec le sol bordeaux, les
  murs roses et le plafond blanc.
- Porte de 79 × 215 cm, à 120,5 cm de l'extrémité gauche du mur d'entrée
  et 110,5 cm de l'extrémité droite.
- Deux fenêtres de 89 × 124 cm, seuil à 100 cm, intervalle de 80,6 cm, marge
  gauche de 30,5 cm et marge droite de 20,9 cm.
- Rendu de deux vues NKXR indépendantes, affichées côte à côte. Le simulateur
  démarre en pose fixe à l'entrée, à 1,70 m, regardant vers les fenêtres avec
  une inclinaison de 18° vers le sol. `NK_XR_SIM_POSE` permet de choisir une
  autre pose avant le démarrage.
- La scène S1 reste vide de tête ; le mode de diagnostic (tête géométrique,
  deux yeux clairs et deux pupilles sombres) est activé par H.

## Positions et repère

Le code utilise X horizontal (3,10 m), Y vertical (2,50 m) et Z de la porte
vers les fenêtres (2,90 m). En regardant vers les fenêtres, le mur droit est
à X = +1,55 m, le mur gauche à X = -1,55 m, le mur de la porte à Z = +1,45 m
et le mur des fenêtres à Z = -1,45 m.

Positions confirmées des fenêtres sur le mur opposé à la porte :

- fenêtre 1 : X de -1,245 m à -0,355 m ;
- fenêtre 2 : X de +0,451 m à +1,341 m.

Ces coordonnées donnent 30,5 cm depuis l'extrémité gauche et 20,9 cm depuis
l'extrémité droite; l'écart est 80,6 cm.

## Hypothèses et placement restant incomplet

La porte est placée avec les marges confirmées de 120,5 cm à gauche et
110,5 cm à droite. Son sens d'ouverture est vers l'intérieur, avec charnières
à droite vues de l'intérieur face à la porte fermée. Les surfaces sont
une reconstruction graphique simplifiée.

Sur le mur droit, l'ordre confirmé en partant de la porte est : armoire de
98 cm, puis lit de 187 cm, sans espace entre eux. Ils occupent 285 cm sur
290 cm. Si `m_porte` et `m_fenêtres` désignent les marges aux deux extrémités,
les données établissent seulement `m_porte + m_fenêtres = 5 cm`.

La position exacte de l'armoire du mur gauche et le partage des 5 cm autour
du lit et de l'armoire restent à confirmer ; aucune valeur non confirmée n'est
transformée en donnée certaine.

La vue de diagnostic activée avec H soumet une tête géométrique provisoire,
deux yeux clairs et deux pupilles sombres à environ 2,2 m devant le point de
vue moyen des deux yeux. Le proxy suit l'orientation de la caméra pour être
visible dans les deux vues stéréo.

## Règle virtuelle d'un mètre

Une règle graduée d'un mètre est soumise à la scène (dix segments de 10 cm)
pour vérifier les dimensions de la pièce, de la porte et des fenêtres.

## Mesure de temps intégrée

Au lancement, l'application ignore les 60 premières images rendues, puis
journalise la moyenne, le minimum et le maximum du temps CPU de rendu pour
chaque lot de 300 images. La mesure commence après `BeginFrame()` du
compositeur et se termine après la soumission de la frame XR; elle comprend
le rendu des deux yeux et la composition, mais ne mesure pas directement le
temps GPU. Chaque membre doit exécuter la scène sur sa propre machine et
transcrire son résultat et sa configuration dans `MESURES.md`.

La cible `VR03` a été compilée en Debug/Windows avec succès : 26/26 projets.
Le premier échec venait des DLL MinGW absentes du répertoire du binaire; les
trois DLL de runtime déployées à côté de l'exe ont été préservées. La cible
utilise OpenGL; DirectX n'est pas utilisé pour ce rendu.

Le diagnostic a localisé le défaut de visibilité dans la branche Solid/Unlit
du fragment shader PBR OpenGL : elle échantillonnait encore `tAlbedo` avant de
retourner sa couleur, alors que le mode doit montrer la teinte vertex/objet
sans éclairage ni texture. La branche retourne maintenant directement `vColor`.
Le test direct du cube a alors affiché sa teinte attendue et les captures
suivantes montrent la pièce et le proxy de tête en couleurs visibles. Le
framebuffer direct, le triangle, les deux cibles d'œil et leur composition
stéréo sont également visibles. Le journal runtime confirme OpenGL 4.6 sur
NVIDIA GeForce 940MX et un pipeline PBR valide; il signale toutefois des
shaders secondaires absents (ombres avancées, instancing, grille et contour),
qui ne sont pas utilisés par cette scène.

Les captures de diagnostic antérieures sont enregistrées sous
`docs/images/s1/` :

- `diagnostic_fond.png`, `diagnostic_triangle.png` et `diagnostic_cube.png` ;
- `diagnostic_oeil_gauche.png`, `diagnostic_oeil_droite.png` et
  `diagnostic_yeux_composes.png` ;
- `s1_piece_vide.png` et `s1_tete_deux_yeux.png`.

Elles proviennent de readbacks du framebuffer de présentation et des cibles
d'œil, convertis en PNG sans redimensionnement. La capture de tête documente
le diagnostic antérieur; elle n'a pas encore été renouvelée depuis l'ajout du
raccourci H.

## Jalon 2 — objets et locomotion

La scène soumet trois meubles fixes (lit, deux armoires), quatre objets
personnels (bureau, chaise, valise, lampe) et une boîte-test non mesurée.
`desk.obj`, `chair.obj`, `suitcase.obj`, `lamp.obj` et `test_prop.obj` sont
importés et utilisés comme géométrie des cinq objets manipulables. Ils sont
chargés séparément dans les mesh systems des deux yeux. L'import échoue
explicitement si le fichier manque, si les comptes de géométrie sont
insuffisants ou si NKRenderer retourne son cube de secours. Les OBJ n'ont pas
de matériaux/textures; les teintes restent appliquées par le draw call.
Le lit et les armoires restent construits par volumes procéduraux; leurs
fichiers OBJ unitaires ne sont pas utilisés. Les dimensions et positions des
objets personnels restent des estimations, sauf mesures documentées.
Les armoires sont plaquées contre les murs latéraux (centre X = ±1,20 m,
profondeur 0,70 m); la position longitudinale de l'armoire gauche et les
détails décoratifs restent à confirmer par mesure ou observation.

Corrections de reprise :

- `src/piece/RoomScene.h` est nettoyé (doublon de `#pragma once` et de
  déclaration `SubmitEmptyRoom` supprimés) ;
- le chargement d'objet vérifie la validité du handle avant de lire les
  bornes ;
- la vérification du dépôt utilise les dimensions réelles : volume sous le
  lit `1,00 × 0,15 × 1,87 m`, volume intérieur des armoires `0,85 × 1,75 ×
  0,70 m`, et limites de la pièce X ±1,55 m, Z ±1,45 m, hauteur 0 à 2,50 m.

Les contrôles disponibles sont IJKL pour le monde, T pour la téléportation,
Q/E pour les rotations de 30°, 4 à 8 pour sélectionner les objets manipulables,
G/D pour saisir/déposer et Tab pour la vignette. Le déplacement continu est
borné par la pièce et bloqué par les volumes AABB des meubles/objets.
La pose du simulateur reste fixe par défaut; `NK_XR_SIM_POSE` accepte cinq
valeurs `yaw,pitch,x,y,z` avant le démarrage (angles en degrés, position en
mètres; pitch négatif vers le sol dans le simulateur). Une session OpenXR
réelle reste pilotée par le casque.

Touches F1 à F18 pour les captures réelles (voir `README.md`) :

- F1 vue_generale, F2 vue_entree, F3 vue_fond, F4 mur_gauche, F5 mur_droit,
  F6 fenetres, F7 meubles, F8 plafond_eclairage, F9 selection_objet,
  F10 objet_saisi, F11 vignette_confort, F12 teleportation_rotation,
  F13 vue_lit, F14 vue_sous_lit, F15 vue_armoires, F16 vue_bureau_chaise,
  F17 vue_coins, F18 vue_plafond.

Les captures sont écrites dans `docs/images/captures_jalon2/`.

## Placement final des objets

`RoomObjects.cpp` construit les meubles avec des volumes procéduraux et fixe
leur centre vertical à `hauteur / 2` pour les objets posés sur le sol. Le lit
respecte la hauteur documentée de 30,6 cm; sa structure reste une
approximation. Le plateau du bureau est maintenant à 76 cm et la lampe repose
sur sa surface.

La scène dispose d'une vue initiale fixe depuis l'ouverture de la porte,
à 1,70 m de hauteur et inclinée de 18° vers le sol. R remet la transformation
de confort à sa pose générale initiale.

Des captures réelles peuvent être produites automatiquement avec les variables
`VR03_AUTO_CAPTURE_FRAME`, `VR03_AUTO_CAPTURE_NAME`,
`VR03_AUTO_EXIT_FRAME` et `VR03_CAPTURE_DIR`. Les sorties gauche/droite sont
nommées `_gauche.png` et `_droite.png`.
