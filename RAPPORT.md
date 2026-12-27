<<<<<<< HEAD
# Rapport du projet

Ce rapport sera finalise en six pages pour la livraison v1.0 de la semaine du 04 au 10 janvier.

## Etat actuel

- Sujet: VR-03, chambre d'internat visitee avant la rentree.
- Filiere: ANI-IA-4087.
- Photos et cotes communiquees documentees dans `docs/PIECE.md`.
- Une scene vide provisoire aux cotes generales et un rendu a deux yeux NKXR
  sont implementes; la cible Debug/Windows compile avec le workspace local.
- Les marges des deux fenetres sont confirmees et appliquees dans la scene.
- La porte utilise les marges confirmees de 120,5 cm et 110,5 cm.
- Une tête géométrique de diagnostic, deux yeux blancs et deux pupilles sont
  visibles dans une capture réelle; le raccourci H permet maintenant d'afficher
  ce proxy en mode diagnostic, sans l'intégrer à la scène S1 par défaut.
- Les meubles ne sont pas affiches car
  le partage des 5 cm aux extremites du groupe armoire-lit n'est pas connu.
- La compilation Debug/Windows la plus récente a construit 26/26 projets. Le
  défaut d'affichage venait de la branche Solid/Unlit du shader PBR OpenGL,
  qui échantillonnait encore la texture d'albédo au lieu d'afficher directement
  la teinte de l'objet. La pièce vide, le cube de test, la tête de diagnostic
  et ses deux yeux sont visibles dans les readbacks PNG documentés dans
  `docs/SCENE.md`. Le lancement de validation a été arrêté après les captures;
  son code de sortie naturel n'a pas été vérifié.
- Le nouveau basculement H et sa soumission stéréo ont été ajoutés dans le code;
  le build Debug/Windows est réussi à 26/26 et le lancement montre la pièce
  vide par défaut. La vérification visuelle de H reste incomplète : les actions
  clavier de contrôle ont été interrompues par une activité utilisateur dans
  la fenêtre.
- Une mesure reelle a ete obtenue sur le DELL Windows de MVOGO NGONO JULIETTE
  PAGNOLE. NGUELA PADA WILFRAND ZIDANE utilise un iPhone; sa mesure individuelle
  reste bloquee par incompatibilite Nkentseu.
- La cible Debug/Windows compile avec 26/26 projets après l'intégration du jalon 2.
- Le code S2 importe cinq OBJ manipulables; les preuves runtime par œil doivent
  être vérifiées sur l'exécution courante.
- Une sélection, une saisie, un déplacement et une tentative de dépôt sont implémentés.
- Une vérification AABB signale les collisions et les zones sous le lit ou dans les armoires.
- La téléportation, le snap turning à 30°, le déplacement continu modéré, le fondu
  noir et la vignette sont intégrés dans le simulateur.
- Une règle virtuelle graduée d'un mètre est soumise à la scène.
- Le code du jalon 2 prévoit cinq OBJ manipulables (bureau, chaise, valise,
  lampe et boîte-test distincte), trois meubles fixes, interactions (sélection
  par regard ou numéro, saisie, déplacement, dépôt, limites de la pièce,
  collisions et rangement sous le lit/dans les armoires), locomotion confortable
  (téléportation, rotation par paliers de 30°, déplacement continu à 1,35 m/s,
  delta temporel limité à 250 ms, vignette périphérique) et touches F1 à F18
  pour les captures.

## Reste a realiser

1. Relever la position reelle de la porte, la marge cote porte du groupe
   armoire-lit (la marge cote fenetres en decoulera) et la position de
   l'armoire du mur gauche. Les valeurs non confirmées ne sont pas
   transformées en données certaines.
2. Faire verifier les captures et le simulateur par les deux membres sur les
   appareils compatibles disponibles. Les touches F1 a F18 sont codées pour
   produire les vues attendues (voir `README.md`); aucune capture de ce lot
   n'a pu etre regeneree dans l'environnement de reprise (pas de fenêtre
   graphique disponible), les captures existantes restent celles du lot 1.
3. Faire effectuer les tests personnels de manipulation, locomotion et rangement
   par les deux membres sur des machines compatibles.
4. Chaque membre doit relever et documenter ses propres mesures dans
   `MESURES.md`.
5. Consigner les contributions reelles de chaque membre et produire les
   captures de preuve necessaires.
=======
# Rapport du projet

Ce rapport sera finalise en six pages pour la livraison v1.0 de la semaine du 04 au 10 janvier.

## Etat actuel

- Sujet: VR-03, chambre d'internat visitee avant la rentree.
- Filiere: ANI-IA-4087.
- Photos et cotes communiquees documentees dans `docs/PIECE.md`.
- Une scene vide provisoire aux cotes generales et un rendu a deux yeux NKXR
  sont implementes; la cible Debug/Windows compile avec le workspace local.
- Les marges des deux fenetres sont confirmees et appliquees dans la scene.
- La porte utilise les marges confirmees de 120,5 cm et 110,5 cm.
- Une tête géométrique de diagnostic, deux yeux blancs et deux pupilles sont
  visibles dans une capture réelle; le raccourci H permet maintenant d'afficher
  ce proxy en mode diagnostic, sans l'intégrer à la scène S1 par défaut.
- Les meubles ne sont pas affiches car
  le partage des 5 cm aux extremites du groupe armoire-lit n'est pas connu.
- La compilation Debug/Windows la plus récente a construit 26/26 projets. Le
  défaut d'affichage venait de la branche Solid/Unlit du shader PBR OpenGL,
  qui échantillonnait encore la texture d'albédo au lieu d'afficher directement
  la teinte de l'objet. La pièce vide, le cube de test, la tête de diagnostic
  et ses deux yeux sont visibles dans les readbacks PNG documentés dans
  `docs/SCENE.md`. Le lancement de validation a été arrêté après les captures;
  son code de sortie naturel n'a pas été vérifié.
- Le nouveau basculement H et sa soumission stéréo ont été ajoutés dans le code;
  le build Debug/Windows est réussi à 26/26 et le lancement montre la pièce
  vide par défaut. La vérification visuelle de H reste incomplète : les actions
  clavier de contrôle ont été interrompues par une activité utilisateur dans
  la fenêtre.
- Une mesure reelle a ete obtenue sur le DELL Windows de MVOGO NGONO JULIETTE
  PAGNOLE. NGUELA PADA WILFRAND ZIDANE utilise un iPhone; sa mesure individuelle
  reste bloquee par incompatibilite Nkentseu.

## Reste a realiser

1. Relever la position reelle de la porte, la marge cote porte du groupe
   armoire-lit (la marge cote fenetres en decoulera) et la position de
   l'armoire du mur gauche.
2. Faire vérifier les captures et le simulateur par les deux membres sur les
   appareils compatibles disponibles. Nkentseu n'a pas été exécuté sur
   l'iPhone.
3. Ajouter le lit et les deux armoires, puis les fonctionnalites de rangement
   et de collision.
4. Chaque membre doit relever et documenter ses propres mesures dans
   `MESURES.md`.
5. Consigner les contributions reelles de chaque membre et produire les
   captures de preuve necessaires.
>>>>>>> f585bb0e068b046a82266750427ac9e92c54722e
