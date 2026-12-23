# Mesures

Les dimensions physiques communiquees de la chambre sont documentees dans
`docs/PIECE.md`. 

## Protocole reproductible

Chaque membre doit, sur sa propre machine :

1. compiler et lancer la cible `VR03` selon `README.md`;
2. attendre dans le journal la ligne de mesure suivant les 60 images de chauffe;
3. relever la moyenne, le minimum et le maximum du lot de 300 images, ainsi
   que le backend graphique retenu;
4. répéter une seconde fois après fermeture et relancement, puis consigner les
   deux moyennes séparément (ne pas les fusionner);
5. noter CPU, GPU, mémoire vive, système, date, configuration et révision
   utilisée.

La valeur instrumentée est le temps CPU entre le début du rendu du compositeur
et la soumission de la frame XR. Elle comprend le rendu des deux yeux et leur
composition; elle ne constitue pas un temps GPU. Conserver une capture ou le
journal brut comme preuve. 


## Résultat réel obtenu sur la machine compatible — membre MVOGO NGONO JULIETTE PAGNOLE (23P028)

- Machine : DELL Windows 11 (machine compatible Nkentseu).
- CPU : Intel(R) Core(TM) i7-7820HQ CPU @ 2.90 GHz.
- GPU : NVIDIA GeForce 940MX.
- RAM : 15,88 Go.
- Date : 5 décembre 2026.
- Exécutable : `Nkentseu/Build/Bin/Debug-Windows/VR03/VR03.exe`.
- Backend finalement utilisé : OpenGL.
- Méthode : 60 images ignorées au démarrage, puis lots consécutifs de 300
  images; temps CPU mesuré entre `BeginFrame()` du compositeur et la soumission
  XR, comprenant les deux vues et la composition.
- Résultats observés pour 300 images consécutives :
  - moyenne 16,962 ms / min 12,953 ms / max 33,303 ms ;
  - moyenne 15,985 ms / min 14,693 ms / max 17,223 ms ;
  - moyenne 16,214 ms / min 14,219 ms / max 32,713 ms ;
  - moyenne 15,491 ms / min 14,464 ms / max 16,313 ms ;
  - moyenne 15,870 ms / min 13,810 ms / max 17,651 ms.
- Moyenne globale des cinq moyennes : 16,1044 ms, soit environ 62,09 FPS CPU
  seulement si le temps enregistré représente directement une frame complète.
  La valeur officielle reste exprimée en ms; aucune cadence GPU n'est déclarée.
- Une capture réelle de la fenêtre a été obtenue. Elle montre une fenêtre
  stéréo noire presque sans géométrie visible; elle ne suffit donc pas à
  valider la visibilité réelle de la pièce, de la tête ou des yeux.

## Résultat du membre utilisant l'iPhone — NGUELA PADA WILFRAND ZIDANE (23P023)

- Aucun résultat Nkentseu n'est enregistré sur cet iPhone.
- Nkentseu ne peut pas être exécuté directement sur cet appareil.

| Membre | Moyenne / min / max (ms) | Machine (CPU/GPU/RAM/OS) | Version/commit, configuration et backend | Methode et echantillon | Date |
|---|---:|---|---|---|---|
| MVOGO NGONO JULIETTE PAGNOLE (23P028) | 16,962/12,953/33,303; 15,985/14,693/17,223; 16,214/14,219/32,713; 15,491/14,464/16,313; 15,870/13,810/17,651 ms | DELL / i7-7820HQ / NVIDIA 940MX / 15,88 Go / Windows 11 10.0.22621 | VR03 Debug/Windows, OpenGL, lots de 300 images après 60 de chauffe | Temps CPU compositeur vers soumission XR | 5 décembre 2026 |
| NGUELA PADA WILFRAND ZIDANE (23P023) | Mesure bloquée | iPhone; Nkentseu incompatible | Autre machine autorisée ou méthode alternative pédagogique requise | Non effectuée | En attente |

## Validation technique automatisée — non personnelle

Une exécution technique du binaire final a été effectuée le 11 décembre 2026
pour vérifier le démarrage et conserver des mesures brutes. 

- Machine : DELL Windows 11, i7-7820HQ, NVIDIA GeForce 940MX, OpenGL.
- 60 images de chauffe, puis quatre lots de 300 images.
- Moyennes observées : 15,959 ms ; 15,572 ms ; 15,664 ms ; 15,585 ms.
- Ces lots sont conservés comme preuve technique de stabilité, pas comme
  série personnelle de membre.

## Jalon S4 — coût de la stéréo et optimisation (23 décembre 2026)

Cette section conserve les résultats techniques automatisés du jalon S4.
Ils ne sont pas présentés comme des observations personnelles.

### Configuration

- Machine : DELL, Windows 11, Intel i7-7820HQ, NVIDIA 940MX, 15,88 Go de RAM.
- Application : `VR03.exe`, build Debug/Windows, backend OpenGL.
- Pose fixe du simulateur : entrée de la chambre, yaw `0°`, pitch `-12°`,
  position `(0,05, 1,70, 1,10) m`.
- 60 frames de chauffe, puis campagnes enregistrées en CSV.
- Valeur mesurée : temps CPU entre `BeginFrame()` du compositeur et
  `EndFrame()`/soumission XR. Cette mesure ne donne pas le temps GPU ni un FPS GPU.
- Les modes ont été séparés avec `VR03_RENDER_MODE=mono` ou `=stereo`.
  Le mode mono rend une vue puis utilise cette image pour les deux entrées XR;
  le mode stéréo conserve le chemin à deux yeux du projet.

### Résultat du coût stéréo

Les campagnes complètes ont été interrompues avant leur objectif de 1500
frames sur plusieurs exécutions stéréo. Pour éviter une comparaison entre
échantillons de tailles différentes, les premières 676 frames disponibles ont
été utilisées pour chaque série comparable.

| Série | Frames communes | Moyenne CPU |
|---|---:|---:|
| Mono, avant optimisation | 676 | 29,845 ms |
| Stéréo, avant optimisation | 676 | 56,299 ms |

Le coût stéréo observé sur cet échantillon est donc **26,454 ms par frame**
(approximativement **88,6 % de plus** que le mode mono). Il s'agit d'une mesure
CPU du chemin technique actuel, pas d'un coût théorique ni d'une mesure GPU.

### Optimisation réalisée

Une modification limitée a été appliquée : la matrice
`chambre::BuildWorldTransform(comfort)` est désormais calculée une seule fois
par frame avant la boucle des yeux, puis réutilisée pour les deux soumissions.
Avant la modification, cette transformation pouvait être reconstruite pour
chaque œil.

Cette optimisation ne change ni les vues, ni les objets, ni les FOV, ni le
comportement VR par défaut. Le mode de rendu mono reste réservé aux campagnes
de mesure.

### Comparaison avant/après

| Configuration | Moyenne CPU sur 676 frames |
|---|---:|
| Mono avant optimisation | 29,845 ms |
| Mono après optimisation | 29,815 ms |
| Stéréo avant optimisation | 56,299 ms |
| Stéréo après optimisation | 56,303 ms |

Sur cet échantillon, l'optimisation donne environ **0,030 ms** de gain en
mode mono et **aucun gain mesurable** en stéréo (différence de +0,004 ms).
Le gain autour de zéro pour les deux yeux est considéré comme une absence
d'effet vérifiable, pas comme une amélioration.

### Fichiers techniques

- `mesures/S4_BASELINE_MONO.csv`
- `mesures/S4_BASELINE_STEREO_2.csv`
- `mesures/S4_OPTIMIZED_MONO.csv`
- `mesures/S4_OPTIMIZED_STEREO.csv`

### Limites

- Les exécutions stéréo ont été interrompues avant 1500 frames par l'arrêt du
  simulateur dans cet environnement. Les seules séries stéréo disponibles sont
  donc partielles.
- Les campagnes ne donnent pas une mesure GPU stable, un FPS GPU ou une
  fréquence d'affichage officielle du casque.
- Les captures visuelles ne sont pas utilisées comme preuve de performance.
- Une campagne supplémentaire plus longue doit être réalisée sur une même
  machine active pendant toute la durée du test si l'utilisateur souhaite
  renforcer la mesure.

## Fichiers de campagne brute

Deux fichiers de campagne brute existent dans `mesures/` :
`23P028.csv` et `23P023.csv` (1500 images de mesure + une ligne `SUMMARY`).
Ils proviennent de l'exécution technique automatisée (variables
`VR03_CAMPAIGN_MEMBER` / `VR03_CAMPAIGN_ID`), et non d'une participation
personnelle ; l'opérateur est enregistré comme `not-personally-confirmed`.
La ligne `SUMMARY` dupliquée du fichier `mesures/23P023.csv` a été retirée
dans cette reprise. Le fichier conserve désormais une seule ligne `SUMMARY`
et les valeurs brutes restent inchangées. Aucune moyenne de membre ne remplace
ces données.


