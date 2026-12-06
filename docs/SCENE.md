# Scène initiale VR-03

## Contenu implémenté

- Volume intérieur de 3,10 m × 2,90 m × 2,50 m, avec le sol bordeaux, les
  murs roses et le plafond blanc.
- Porte de 79 × 215 cm, à 120,5 cm de l'extrémité gauche du mur d'entrée
  et 110,5 cm de l'extrémité droite.
- Deux fenêtres de 89 × 124 cm, seuil à 100 cm, intervalle de 80,6 cm, marge
  gauche de 30,5 cm et marge droite de 20,9 cm.
- Rendu de deux vues NKXR indépendantes, affichées côte à côte. Le simulateur
  utilise la souris pour orienter la tête, ZQSD/WASD pour se déplacer et H
  pour basculer entre la pièce vide et la vue de diagnostic tête/yeux.
- La scène reste vide de lit et d'armoires, conformément à l'étape S1 « pièce
  vide aux cotes » par défaut. Le modèle de tête n'est soumis qu'en mode de
  diagnostic, activé par H; il ne fait pas partie de la scène S1.

## Positions et repère

Le code utilise X horizontal (3,10 m), Y vertical (2,50 m) et Z de la porte
vers les fenêtres (2,90 m). En regardant vers les fenêtres, le mur droit est
à X = +1,55 m, le mur gauche à X = -1,55 m, le mur de la porte à Z = +1,45 m
et le mur des fenêtres à Z = -1,45 m.

Positions confirmées des fenêtres sur le mur opposé à la porte :

- fenêtre 1 : X de -1,245 m à -0,355 m;
- fenêtre 2 : X de +0,451 m à +1,341 m.

Ces coordonnées donnent 30,5 cm depuis l'extrémité gauche et 20,9 cm depuis
l'extrémité droite; l'écart est 80,6 cm. 

## Hypothèses et placement restant incomplet

La porte est placée avec les marges confirmées de 120,5 cm à gauche et
110,5 cm à droite. Son sens d'ouverture est vers l'intérieur, avec charnières
à droite vues de l'intérieur face à la porte fermée. Les surfaces sont
une Prévisualisation graphique simplifiée.

Sur le mur droit, l'ordre confirmé en partant de la porte est : armoire de
98 cm, puis lit de 187 cm, sans espace entre eux. Ils occupent 285 cm sur
290 cm. Si `m_porte` et `m_fenêtres` désignent les marges aux deux extrémités,
les données établissent seulement `m_porte + m_fenêtres = 5 cm`.

La vue de diagnostic activée avec H soumet une tête géométrique provisoire,
deux yeux clairs et deux pupilles sombres à environ 2,2 m devant le point de
vue moyen des deux yeux. Le proxy suit l'orientation de la caméra pour être
visible dans les deux vues stéréo.

La scène demeure vide de lit, d'armoires et d'effets personnels. Le luminaire,
les cadres, les rideaux et les prises ne sont pas encore représentés avec toutes
leurs dimensions réelles.

## Mesure de temps intégrée

Au lancement, l'application ignore les 60 premières images rendues, puis
journalise la moyenne, le minimum et le maximum du temps CPU de rendu pour
chaque lot de 300 images. La mesure commence après `BeginFrame()` du
compositeur et se termine après la soumission de la frame XR; elle comprend
les deux rendus d'œil et la composition, mais ne mesure pas directement le
temps GPU. Chaque membre doit exécuter la scène sur sa propre machine et
transcrire son résultat et sa configuration dans `MESURES.md`.

La cible `VR03` a été compilée en Debug/Windows avec succès : 26/26 projets.
Le premier échec venait des DLL MinGW absentes du répertoire du binaire; les
trois DLL de runtime déployées à côté de l'exe ont été préservées. La cible
utilise OpenGL; DirectX n'est pas utilisé pour ce rendu.

Le diagnostic a localisé le défaut de visibilité dans la branche Solid/Unlit
du fragment shader PBR OpenGL : elle échantillonnait encore `tAlbedo` avant de
retourner sa couleur, alors que le mode doit montrer la teinte vertex/objet sans
éclairage ni texture. La branche retourne maintenant directement `vColor`.
Le test direct du cube a alors affiché sa teinte attendue et les captures
suivantes montrent la pièce et le proxy de tête en couleurs visibles. Le
framebuffer direct, le triangle, les deux cibles d'œil et leur composition
stéréo sont également visibles. Le journal runtime confirme OpenGL 4.6 sur
NVIDIA GeForce 940MX et un pipeline PBR valide; il signale toutefois des
shaders secondaires absents (ombres avancées, instancing, grille et contour),
qui ne sont pas utilisés par cette scène.

Les captures de diagnostic antérieures sont enregistrées sous
`docs/images/s1/` :

- `diagnostic_fond.png`, `diagnostic_triangle.png` et `diagnostic_cube.png`;
- `diagnostic_oeil_gauche.png`, `diagnostic_oeil_droit.png` et
  `diagnostic_yeux_composes.png`;
- `s1_piece_vide.png` et `s1_tete_deux_yeux.png`.

Elles proviennent de readbacks du framebuffer de présentation et des cibles
d'œil, convertis en PNG sans redimensionnement. La capture de tête documente
le diagnostic antérieur; elle n'a pas encore été renouvelée depuis l'ajout du
raccourci H. Le dernier build Debug/Windows réussit (26/26 projets) et le
lancement montre la pièce vide par défaut. La vérification visuelle de H reste
incomplète, car les actions clavier de contrôle ont été interrompues par une
activité utilisateur dans la fenêtre. Cette exécution ne constitue pas une
sortie naturelle avec code `EXIT=0`. Aucun test Nkentseu n'a été exécuté sur
iPhone.

