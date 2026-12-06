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
