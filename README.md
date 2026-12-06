# Coder pour la VR, l'XR et AR

Application VR realisant une visite 1:1 de la chambre d'internat VR-03.

Elle permet a une famille de distinguer les objets fournis des affaires a
apporter, de tester l'amangement virtuel et de verifier si les objets tiennent
dans les volumes prevus.

## Etat actuel

Une première scène vide aux dimensions générales communiquées est définie dans
`src/piece/RoomScene.cpp` et rendue séparément pour les deux yeux par le
simulateur NKXR. Les marges des fenêtres et les marges 120,5/110,5 cm de la
porte sont appliquées. La scène S1 reste vide de mobilier et de tête; le
partage exact des 5 cm autour du lit et de l'armoire reste inconnu. Le mode
Solid/Unlit affiche directement les teintes des objets afin que le rendu ne
dépende pas des textures PBR. Voir `docs/SCENE.md`.

Les photos retouchées déclarées par l'équipe sont dans `docs/images/pieces/`.
Les mesures individuelles de temps CPU par image restent à effectuer par les
deux membres sur leurs propres machines.

Le rendu OpenGL a été vérifié sur Windows : pièce vide visible dans les deux
vues, cube de diagnostic coloré, et tête de diagnostic avec deux yeux et
pupilles visibles. Les readbacks réels sont conservés dans
`docs/images/s1/`. La touche H bascule maintenant entre la pièce vide S1
(affichée par défaut) et le proxy de tête/yeux, qui reste absent de la scène S1.
Le build du raccourci a réussi en Debug/Windows (26/26 projets), et le
lancement montre la pièce vide par défaut. La validation visuelle du basculement
H reste à faire : les actions clavier de contrôle ont été interrompues par une
activité utilisateur dans la fenêtre.

## Compilation

Le projet utilise le workspace Nkentseu installé localement. Ajouter une fois
cette inclusion dans le `Nkentseu.jenga` local (au niveau des autres
applications), en adaptant le chemin relatif :

```python
with include("../Coder_pour_la_vr_ar_xr_projet/VR03.jenga"):
    pass
```

Puis compiler et lancer la cible `VR03` depuis la racine du workspace Nkentseu :

```powershell
jenga build --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug
jenga run --jenga-file Nkentseu.jenga --target VR03 --platform windows --config Debug
```

Le kit Nkentseu n'est pas copié dans ce dépôt. La cible `VR03` a été compilée
avec succès contre le workspace local. Le premier lancement sans les runtimes
MinGW quittait avec `0xC0000139`; les DLL nécessaires sont copiées près du
binaire sur la machine compatible. La cible utilise OpenGL pour éviter
l'initialisation DirectX 12 incompatible avec les sources GLSL de cette
distribution.

La compilation Debug/Windows la plus récente a construit les 26/26 projets.
Les preuves visuelles et la correction du rendu sont décrites dans
`docs/SCENE.md`. Les captures de diagnostic sont des PNG convertis sans
redimensionnement depuis les pixels lus sur les framebuffer réels.

## Video de demonstration

Lien a ajouter dans la release v1.0.