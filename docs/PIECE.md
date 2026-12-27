# Chambre universitaire — sujet VR-03

## Personne concernée et usage

Le projet rend service à un étudiant qui entre à l'internat et à sa famille,
qui ne peuvent pas visiter la chambre avant la rentrée. Ils doivent pouvoir
visiter la pièce virtuellement à l'échelle 1:1, comprendre son aménagement,
identifier les éléments fournis et vérifier si les effets personnels de
l'étudiant peuvent trouver leur place dans les espaces disponibles.

## État des données

Les dimensions ci-dessous sont celles que nous avons mesurés nous même.

### Chambre et ouvertures

| Élément | Dimension / position | Statut |
|---|---|---|
| Chambre | Longueur 310 cm; les murs de la porte et des fenêtres ont cette longueur | Communiqué |
| Chambre | Largeur 290 cm; les deux murs latéraux ont cette longueur | Communiqué |
| Chambre | Hauteur sol-plafond 250 cm | Communiqué |
| Porte | Ouverture 79 cm de largeur × 215 cm de hauteur | Communiqué |
| Porte | Bord gauche à 120,5 cm de l'angle gauche; bord droit à 110,5 cm de l'angle droit | Confirmé |
| Porte | Largeur totale 79 cm sur un mur de 310 cm | Vérifié: 120,5 + 79 + 110,5 = 310 cm |
| Porte | Ouvre vers l'intérieur | Communiqué |
| Porte | Charnières à droite lorsque l'observateur se tient à l'intérieur face à la porte fermée | Communiqué |
| Fenêtres | Deux ouvertures sur le mur opposé à la porte | Communiqué |
| Chaque fenêtre | 89 cm de largeur × 124 cm de hauteur | Communiqué |
| Fenêtres | Bords bas à 100 cm et hauts à 224 cm du sol | Communiqué |
| Fenêtres | Écart entre bords intérieurs les plus proches : 80,6 cm | Communiqué |
| Fenêtres | Alignées horizontalement et équipées de rideaux | Communiqué |
| Fenêtres | Marge gauche 30,5 cm; marge droite 20,9 cm, en regardant le mur depuis la pièce | Confirmé |


### Mobilier

| Élément | Dimension / disposition | Statut |
|---|---|---|
| Lit | Longueur 187 cm, largeur 100 cm; contre le mur latéral droit en entrant, longueur parallèle au mur | Communiqué |
| Lit/matelas | Surface supérieure du matelas à 30,6 cm du sol; épaisseur 7,13 cm | Communiqué |
| Lit | Support du matelas à 23,47 cm du sol, calculé comme 30,6 - 7,13 cm si le matelas repose directement sur le support | communiqué |
| Lit | Hauteur libre sous le lit : 15 cm | Communiqué |
| Lit | Traverses en bois sous le lit, dans le sens de sa largeur | Communiqué |
| Armoires | Deux armoires identiques; une contre chacun des murs latéraux opposés | Communiqué |
| Chaque armoire | Dimensions extérieures : largeur 98 × hauteur 195 × profondeur 70 cm | Communiqué |
| Chaque armoire | Dimensions intérieures : largeur 85 × hauteur 175 × profondeur 70 cm | Communiqué |
| Armoires | Aménagement intérieur identique | Communiqué |
| Mur droit en entrant | Armoire 1 près de la porte, puis lit vers les fenêtres; les deux sont contre le même mur et se touchent | Communiqué |
| Mur droit en entrant | Armoire 98 cm + lit 187 cm = 285 cm sur 290 cm; marges cumulées aux deux extrémités : 5 cm | Communiqué |
| Mur gauche en entrant | Armoire 2 contre le mur, face à l'armoire 1 | Communiqué |
| Mobilier permanent connu | Lit, matelas, deux armoires et rideaux | Communiqué |

Sur le mur droit, notons `m_porte` la marge entre l'angle côté porte et
l'armoire, et `m_fenêtres` la marge entre le lit et l'angle côté fenêtres.
Les mesures établissent `m_porte + m_fenêtres = 5 cm`, avec les deux marges
non négatives; elles ne donnent pas leur partage. L'armoire vient d'abord,
puis le lit immédiatement après, sans espace entre eux.

### Éléments fixes et aspect

| Élément | Donnée communiquée | À compléter |
|---|---|---|
| Murs | Roses | Teinte exacte non mesurée |
| Sol | Carrelage bordeaux | Dimensions des carreaux non mesurées |
| Plafond | Blanc | Teinte exacte non mesurée |
| Luminaire | Un luminaire au centre du plafond | Géométrie et dimensions non mesurées |
| Prises | Deux prises sur le mur de la porte, une de chaque côté, à 40,5 cm du sol | Positions horizontales et dimensions à mesurer |
| Zone libre au sol | 190 × 217 cm, entre le lit et le mur opposé selon la description fournie | Limites et orientation à préciser |

Dans le repère de la scène, X va de gauche à droite en entrant et en regardant
vers les fenêtres (310 cm), Y est la hauteur (250 cm) et Z va du mur de la
porte (+145 cm) vers celui des fenêtres (-145 cm), sur 290 cm. Le centre
théorique du luminaire est (155, 250, 145) cm depuis l'angle intérieur
gauche-côté porte; il est déduit de l'indication « au centre », pas mesuré.

## Plan de dessus provisoire — non à l'échelle

```text
                  MUR DES FENÊTRES — 310 cm
       30,5 [89] 80,6 [89] 20,9 cm (marges confirmées)
        +----------------------------------------------+
        | Armoire 2                       Lit           |
        | mur gauche       Armoire 1     (après; touche)| 290 cm
        | position       près de la porte              |
        | à mesurer     m_porte + m_fenêtres = 5 cm     |
        +-- 120,5 | Porte 79 cm | 110,5 ----------------+
                      MUR DE LA PORTE — 310 cm
```

Le schéma fixe la position horizontale des fenêtres et l'ordre des meubles.
La porte est placée avec 120,5 cm depuis son extrémité gauche et 110,5 cm
depuis son extrémité droite. La marge de 5 cm le long du mur droit
reste cumulative, sans répartition attribuée. La position de l'armoire 2 sur
le mur gauche reste également à mesurer. Le sens d'ouverture de la porte est
vers l'intérieur, avec charnières à droite depuis le point de vue d'une
personne à l'intérieur face à la porte fermée.

## Photographies de référence

Les six fichiers disponibles sont dans `docs/images/pieces/`. Les photos ont été retouchées avec ChatGPT uniquement pour supprimer des
effets personnels; les éléments architecturaux et meubles fixes ne sont 
pas modifiés.

| Photo | Référence |
|---|---|
| [mur de la porte.png](images/pieces/mur%20de%20la%20porte.png) | Mur d'entrée |
| [mur à la droite de la porte.png](images/pieces/mur%20%C3%A0%20la%20droite%20de%20la%20porte.png) | Mur latéral droit en entrant |
| [mur à la gauche de la porte.png](images/pieces/mur%20%C3%A0%20la%20gauche%20de%20la%20porte.png) | Mur latéral gauche en entrant |
| [armoir 1 du coté gauche de la porte, armoir 2 du coté droit de la porte.png](images/pieces/armoir%201%20du%20cot%C3%A9%20gauche%20de%20la%20porte,%20armoir%202%20du%20cot%C3%A9%20droit%20de%20la%20porte.png) | Armoires, libellé original conservé |
| [Plafond texturé et sol carrelé isolés.png](images/pieces/Plafond%20textur%C3%A9%20et%20sol%20carrel%C3%A9%20isol%C3%A9s.png) | Sol et plafond |
| [plafond.jpeg](images/pieces/plafond.jpeg) | Plafond |

Les noms ne désignent pas une vue spécifique des fenêtres, du lit seul ou de
l'intérieur des armoires. Les photos ne remplacent pas les mesures physiques.


## Contraintes de reconstruction

- Échelle 1:1 et tolérance du projet de 2 cm pour les cotes réellement
  relevées.
  estimer à partir des photos.
- Respecter les murs, ouvertures et meubles fixes; ne pas ajouter de mobilier
  permanent absent de la description.
- Les tests de rangement doivent inclure les ouvertures, traverses et volumes
  intérieurs utiles, pas uniquement les dimensions extérieures.

## État de la prévisualisation S1

Une scène vide provisoire utilise les dimensions générales et les positions
confirmées des fenêtres et de la porte. Les meubles ne sont pas placés dans
cette scène de base S1, car le partage des 5 cm autour du lit et de l'armoire
n'est pas connu. La pièce est maintenant visible dans les deux vues du
simulateur OpenGL; les captures de diagnostic et la méthode de validation sont
décrites dans [`SCENE.md`](SCENE.md). La tête géométrique avec deux yeux et
pupilles apparaît uniquement dans une capture de test et n'est pas ajoutée à
la scène S1.

## Jalon 2 — objets intégrés

Cinq OBJ composés sont effectivement importés et utilisés pour le rendu
stéréo : `desk.obj`, `chair.obj`, `suitcase.obj`, `lamp.obj` et `test_prop.obj`.
Le dernier est une boîte-test créée pour démontrer les interactions du jalon;
ce n'est ni un objet mesuré ni un élément présenté comme appartenant à la
chambre réelle. Ces cinq objets sont manipulables dans le code. Les dimensions
du bureau, de la chaise, de la valise, de la lampe et de la boîte-test restent
des estimations de démonstration; elles ne remplacent aucune mesure réelle.

L'initialisation vérifie les chemins déployés, l'import dans chacun des deux
mesh systems stéréo, les comptes de sommets/indices et le handle retourné afin
de refuser le cube de secours du moteur. Les OBJ n'incluent pas de matériaux
ou textures. Le lit et les deux armoires restent fixes et sont dessinés en
volumes procéduraux; les fichiers `bed.obj` et `wardrobe.obj` restent
inutilisés et ne sont pas comptés parmi les cinq.

Une règle graduée d'un mètre est ajoutée au sol de la scène. Elle contient dix
segments de 10 cm et sert au contrôle visuel de l'échelle 1:1.
