# Équipe

| Membre | Matricule | Responsabilités |
|---|---|---|
| MVOGO NGONO JULIETTE PAGNOLE | 23P028 | Vérification des dimensions et positions physiques de la chambre, collecte et exploitation des mesures, rédaction de `docs/PIECE.md`, modélisation de la géométrie et des volumes de rangement dans `src/piece/`, intégration du mobilier, amélioration du rendu et documentation. Participation aux campagnes de mesure et aux validations sur machine compatible. |
| NGUELA PADA WILFRAND ZIDANE | 23P023 | Analyse de NKXR, intégration Jenga/NKXR, gestion du rendu mono/stéréo dans `src/main.cpp`, sélection et manipulation des objets, locomotion, téléportation, snap turning et vignette. Participation aux mesures de performance, à la documentation et aux validations croisées. L'utilisation d'un iPhone ne permet pas d'effectuer la compilation Windows ni les mesures sur cette plateforme ; une machine compatible est nécessaire pour ses mesures personnelles. |

Les deux membres collaborent à la conception et à la validation de la scène. Ils relisent mutuellement leurs travaux, confrontent les hypothèses de modélisation et de fonctionnement, partagent les commandes, journaux et résultats disponibles, et veillent à conserver les preuves des mesures réalisées.

## Suivi des travaux et validations

| Domaine | Responsabilité principale | Appui / validation | État |
|---|---|---|---|
| Analyse du sujet VR-03 et organisation du projet | Les deux membres | Validation croisée | Réalisé et poursuivi |
| `docs/PIECE.md`, mesures physiques et photographies | MVOGO NGONO JULIETTE PAGNOLE (23P028) | NGUELA PADA WILFRAND ZIDANE (23P023) | Documentation constituée ; vérifications croisées |
| Géométrie de la chambre et intégration du mobilier | MVOGO NGONO JULIETTE PAGNOLE (23P028) | NGUELA PADA WILFRAND ZIDANE (23P023) | Développement et améliorations progressives |
| Intégration Jenga/NKXR et rendu mono/stéréo | NGUELA PADA WILFRAND ZIDANE (23P023) | MVOGO NGONO JULIETTE PAGNOLE (23P028) | Fonctionnalités intégrées et campagnes de mesure réalisées |
| Sélection, manipulation et locomotion | NGUELA PADA WILFRAND ZIDANE (23P023) | MVOGO NGONO JULIETTE PAGNOLE (23P028) | Développement et validations progressives |
| Mesures de performance et comparaison mono/stéréo | Travail collaboratif | Vérification des données et des résultats | Campagnes S4 réalisées ; certaines campagnes restent à compléter |
| Optimisation du rendu et comparaison avant/après | Travail collaboratif | Analyse des résultats mesurés | Optimisation testée ; aucun gain mesurable significatif constaté |
| Captures, contrôle visuel et validations sur machine compatible | Les deux membres | Validation croisée | À compléter selon les possibilités matérielles |
| Documentation technique, journaux et rapport | Les deux membres | Relecture mutuelle | Mise à jour continue |
| Vérification finale des livrables | Les deux membres | Validation croisée | À finaliser |

## Organisation des modules

- `src/piece/` : modélisation de la chambre, géométrie, dimensions et volumes de rangement.
- `src/interaction/` : saisie, sélection, déplacement, dépôt des objets et locomotion.
- `src/interface/` : panneau d'information, instructions et sons spatiaux.
- `src/main.cpp` : initialisation de l'application, intégration des composants et gestion du rendu.

## Suivi des mesures et des preuves

Les mesures de performance sont conservées dans le répertoire `mesures/`. Les campagnes S4 comprennent notamment les comparaisons entre les modes mono et stéréo, avant et après l'optimisation.

Les résultats, les conditions expérimentales, les limites matérielles et les éventuelles campagnes incomplètes doivent être consignés dans `MESURES.md` et dans les documents de suivi correspondants.

Aucune capture, validation visuelle ou mesure individuelle ne doit être considérée comme réalisée sans preuve correspondante et participation effective du membre concerné.