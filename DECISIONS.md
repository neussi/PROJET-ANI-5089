# Journal des Décisions (`DECISIONS.md`)

> Au moins **une décision par semaine** documentée selon le format :  
> **Problème** → **Deux options** → **Choix** → **Raison**.

---

## Semaine 1 (S1 : 30 nov. – 06 déc. 2026)

### Décision S1-1 : Choix du sujet et de la pièce réelle à reconstruire
- **Problème :** Choisir un sujet dans la liste imposée qui soit réalisable en 6 semaines, adapté à la filière `ANI-IA-5089`, et dont la pièce réelle soit accessible dès la S1 pour le relevé au mètre.
- **Option A :** `VR-51` (*Se déplacer d'un geste appris*) — très orienté ML mais impose une collecte de 2 500 traces (10 personnes × 5 gestes × 50 fois).
- **Option B :** `VR-47` (*Le guide virtuel qui trouve son chemin*) — hall d'accueil mesurable immédiatement sur le campus, cœur algorithmique clair (grille dynamique + A\* + lissage + comportement du guide).
- **Choix retenu :** **Option B (`VR-47`)**.
- **Raison :** Risque terrain maîtrisé dès la S1, forte valeur algorithmique (A\* et recalcul dynamique sans chute de cadence), et adéquation directe avec l'étude comparative de deux modes de déplacement demandée en `ANI-IA-5089`.

### Décision S1-2 : Choix et paramétrage confort des deux modes de déplacement VR à comparer
- **Problème :** Définir les deux modes de déplacement du visiteur pour l'étude comparative `ANI-IA-5089` de manière à offrir un contraste expérimental franc tout en protégeant les utilisateurs sensibles à la cinétose (chapitre 17).
- **Option A :** Comparer deux variantes proches de déplacement continu (vitesse constante vs vitesse avec accélération progressive).
- **Option B :** Comparer un **Mode A continu confort** (direction du regard aplatie au sol et renormalisée, vitesse constante `2,20 m/s` **sans accélération**, zone morte `15 %` remise à l'échelle, vignettage périphérique progressif et rotation par crans de `30°`) à un **Mode B par téléportation au rayon** (anneau cible validé contre les obstacles, fondu au noir court de `80 ms` et maintien strict de l'orientation lacet).
- **Choix retenu :** **Option B (`CONTINU_CONFORT` vs `TELEPORTATION`)**.
- **Raison :** L'accélération artificielle en continu accroît le conflit visuo-vestibulaire et dégraderait volontairement une condition ; opposer le meilleur déplacement continu confortable à la téléportation sans rotation forcée compare deux paradigmes industriels sains et complémentaires sur une vraie tâche de suivi d'agent.

---

## Semaine 2 (S2 : 07 déc. – 13 déc. 2026)

### Décision S2-1 : Résolution de la grille dynamique 2D (`0,15 m`), dilatation d'obstacles (`0,22 m`) et lissage par visibilité
- **Problème :** Le cahier des charges `VR-47` exige que la grille permette au guide de **passer entre deux chaises** (écartées de `0,70 m` dans le hall) tout en se recalculant instantanément sans chute de cadence dès qu'un meuble est déplacé, et sans déplacement en escalier.
- **Option A :** Grille grossière de `0,50 m` avec A\* 4-connexe brut (très rapide, mais une cellule de `0,50 m` dilatée du rayon d'épaule bouche tout passage de `0,70 m` entre deux chaises et produit des zigzags à `90°`).
- **Option B :** Grille fine de **`0,15 m`** (`70 × 51 = 3 570` cellules sur `10,40 × 7,60 m`) avec marge de sécurité de **`0,22 m`**, recherche **A\* 8-connexe sans coupe de coin** (tas binaire sur `NkVector`, zéro STL) suivie d'un **lissage par test de visibilité épais (*string-pulling*)**.
- **Choix retenu :** **Option B (pas `0,15 m` + marge `0,22 m` + lissage par visibilité)**.
- **Raison :** Entre deux chaises espacées de `0,70 m`, la dilatation `2 × 0,22 m = 0,44 m` laisse un couloir navigable exact de `0,26 m` que le pas `0,15 m` résout proprement ; dès qu'on rapproche une chaise sous `0,44 m`, le passage se ferme et A\* contourne immédiatement. Sur `3 570` cellules, reconstruction + A\* + lissage prennent au total moins de `0,4 ms` (bien en dessous du budget trame VR de `11,1 ms`), tout en réduisant un chemin brut de `30` cellules à `3` segments rectilignes naturels.

### Décision S2-2 : Architecture pilotée par fichiers `.cfg` zéro-STL et double backend `NKRHI` (`OpenGL` / `Software`)
- **Problème :** Charger et sauvegarder la pièce et les $\ge 5$ meubles, tout en permettant de basculer entre deux backends `NKRHI` sans modifier une seule ligne de C++ et sans utiliser la STL (`std::vector`, `std::string`, `<fstream>` interdits là où Nkentseu fournit ses équivalents).
- **Option A :** Coder les positions des meubles et le choix du backend en dur dans `main.cpp` ou dépendre d'une bibliothèque JSON externe utilisant `std::string`.
- **Option B :** Définir un format texte tabulaire léger `.cfg` (`assets/moteur.cfg`, `assets/piece.cfg`, `assets/meubles.cfg`, `assets/meubles_sauvegarde.cfg`) parsé exclusivement avec `NkFile`, `NkString` et `NkVector`, sélectionnant dynamiquement `OpenGL` ou `Software` via `NkDeviceFactory::CreateForApi`.
- **Choix retenu :** **Option B (fichiers `.cfg` natifs Nkentseu zéro-STL)**.
- **Raison :** Respecte à 100 % la discipline mémoire sans STL du moteur, permet de modifier l'agencement des 8 meubles, la résolution de la grille ou le backend graphique (`backend = opengl` / `backend = software`) sans recompilation, et assure dès la S2 la persistance complète (`F5` / `F9`).

---

## Semaine 3 (S3 : 14 déc. – 20 déc. 2026)

### Décision S3-1 : Boîtes alignées sur les axes ou forme réelle des meubles tournés dans la grille (Armel Kevin)
- **Problème :** La grille bloque les cases à partir de la boîte englobante alignée sur les axes de chaque meuble. Une chaise tournée a une boîte plus grande qu'elle : entre `chaise_1` (12°) et `chaise_2` (-10°), l'écart passe de `0,70 m` à `0,61 m`, et le passage n'est plus garanti qu'avec `2 cm` de marge (calcul dans `docs/NAVIGATION.md`). Un meuble un peu plus tourné pourrait fermer un passage qui existe en réalité.
- **Option A :** Garder les boîtes alignées sur les axes (`CalculerAABBMonde`), comme aujourd'hui : un seul test par obstacle et par case, aucun calcul trigonométrique dans la boucle de reconstruction.
- **Option B :** Tester la forme réelle du meuble tourné : ramener le centre de chaque case dans le repère du meuble (rotation inverse du lacet), puis le comparer à la demi-taille agrandie de `0,22 m`. Plus juste, mais un cosinus et un sinus de plus par meuble et un calcul de plus par case.
- **Choix retenu :** **Option A pour l'instant**, avec un critère de bascule vers l'option B.
- **Raison :** Avec les meubles actuels, le passage entre les deux chaises reste garanti (`0,61 m > 0,59 m`). Je ne change pas un code qui fonctionne avant d'avoir mesuré. En S4, je mesure le temps de reconstruction sur ma machine et je teste le passage en rapprochant les chaises : si un passage nécessaire à la tâche se ferme à cause des rotations, je passe à l'option B et je compare le temps de reconstruction avant et après.

### Décision S3-2 : Ancrage spatial au monde du pupitre 3D (`35–38 mm`), pointage `AIM_POSE` et distinction sons 3D / sons d'interface
- **Problème :** Informer clairement la personne servie (nouvel arrivant sans expérience VR) de la tâche et de l'étape active tout en plaçant des repères sonores utiles dans le hall, sans provoquer de fatigue oculaire ni de confusion auditive (chapitres 18 et 19).
- **Option A :** Attacher un texte dense en coin de vue (ancré à la tête) et spatialiser indistinctement tous les sons, y compris le clic de confirmation des boutons du menu.
- **Option B :** Poser un **pupitre 3D ancré au monde** à `~2,05 m` de l'entrée (`(+0,66 ; +1,22)`, dans la zone confortable `0,75..3,00 m`), limité à **moins de 55 caractères** de hauteur physique **`35` à `38 mm` ($\ge d / 57$)**, muni de deux grandes cibles de `39 × 9,5 cm` visées par `NK_XR_USAGE_AIM_POSE` avec vibration haptique courte au survol ; spatialiser en HRTF avec **occlusion à 3 rayons** la balise du guide et les stations, mais jouer le clic de bouton **sans spatialisation** (`positional = false`).
- **Choix retenu :** **Option B (pupitre 3D ancré au monde + séparation stricte audio diégétique 3 rayons / UI non spatialisée)**.
- **Raison :** Une interface attachée à la tête fuit sous le regard, et un panneau à moins de `0,50 m` crée un conflit vergence-accommodation. L'ancrage au monde à `2,05 m` subit naturellement l'occlusion des murs et la parallaxe binoculaire, tandis que les 3 rayons acoustiques évitent l'effet brutal « tout ou rien » derrière un pilier ou le comptoir.

---

## Semaine 4 (S4 : 21 déc. – 27 déc. 2026)

### Décision S4-1 : Activation de la collision `OBB` couplée au *splatting* localisé (`×8,38`) et police 3D vectorielle par barres
- **Problème :** En mesurant le critère de bascule posé en `S3-1` et l'affichage du texte 3D du pupitre sur `OpenGL`, deux constats sont apparus : (1) le passage au test `OBB` exact en balayage naïf augmente le coût de reconstruction de `132,7 µs` à `160,5 µs` tout en libérant `36` cellules faussement bloquées autour des chaises tournées ; (2) une police matricielle 5×7 génère `~450` pavés-instances sur le pupitre, ce qui fait monter la trame stéréo `OpenGL` à `36,678 ms` à cause des mises à jour d'UBO par instance.
- **Option A :** Renoncer à `OBB` et au texte 3D sur le pupitre pour préserver le temps d'image.
- **Option B :** (1) Remplacer le balayage complet de la grille par un ***splatting* localisé** qui ne projette chaque `OBB` que sur sa sous-fenêtre d'indices `[cMin..cMax] × [lMin..lMax]` (avec interrupteurs temps réel `O` et `K` pour comparer à la soutenance) ; (2) remplacer les pavés-pixels 5×7 par une **police vectorielle 3D par barres continues** (`1` à `5` barres par caractère, `~140` barres au total).
- **Choix retenu :** **Option B (*Splatting* localisé + `OBB` exact + police vectorielle 3D par barres)**.
- **Raison :** Les mesures en `Release` confirment un double gain massif sans aucun compromis fonctionnel : la reconstruction `OBB` tombe de **`160,5 µs` à `19,2 µs` (`9,1 µs` sur la campagne du `25 déc.`, accélération `×8,38` / `×8,29`, identique au bit près avec `931` cases occupées)**, et le temps d'image stéréo `OpenGL` redescend de **`36,678 ms` à `16,832 ms` (`-54,1 %`, soit `-27,0 %` par rapport au profil `ForGame` brut à `23,045 ms`)**.

### Décision S4-2 : Lots instanciés spatialement séparés dans `HallPiece` (`81 → 44` ordres/œil) et échelle de résolution VR réglable (`1.00 / 0.85 / 0.70`)
- **Problème :** Dans `HallPiece::SoumettreGeometrie`, les `20` graduations de `10 cm` du mètre étalon virtuel (`10` au sol + `10` verticales), les `4` bandeaux lumineux du plafond et les `3` baies vitrées Ouest étaient soumis par `27` appels individuels `SoumettreBoite` par œil (dont `20 × 2 = 40` passes de cascades d'ombres par œil sur des graduations de `4 cm`), maintenant `DrawsOeil` à `66..81`. Par ailleurs, sur GPU intégré Intel Iris Xe en régime éco/bureau, le remplissage de `2 × (640 × 720)` pixels laisse encore un écart avec la cible de fluidité VR.
- **Option A :** Fusionner tous les pavés statiques de la salle dans un unique lot `NkDrawCallInstanced` couvrant tout le hall `10,40 × 7,60 m` et figer la résolution hors-écran à `1.00`.
- **Option B :** (1) Regrouper ces pavés en **quatre lots `NkDrawCallInstanced` spatialement localisés** (`lotMetreEtalon`, `lotBandeauxPlafond`, `lotVitragesOuest`, `lotPieds`), chacun muni de sa propre boîte `NkAABB` serrée pour préserver l'élimination hors champ (`frustum culling`), tout en conservant les `2` piliers porteurs en `SoumettreBoite` avec ombres portées ; (2) exposer l'**échelle de résolution VR** `echelle_rendu` (`1.00 / 0.85 / 0.70`) dans `assets/moteur.cfg` et à chaud via `F7`/`F8` en recréant proprement cibles hors-écran et swapchains (`SetRenderSizeOverride` + `SetFinalColorTarget` + `SetImageNative`), en conservant `1.00` par défaut pour la netteté angulaire maximale du texte 3D (`35–38 mm`).
- **Choix retenu :** **Option B (4 lots localisés préservant le frustum culling + échelle de résolution `1.00 / 0.85 / 0.70` commutable à chaud)**.
- **Raison :** Un lot unique couvrant toute la pièce empêcherait toute élimination hors champ. Avec `4` lots localisés, les ordres visibles tombent de **`81` à `44` par œil (`-45,7 %`, `21` objets éliminés/œil)** et le backend CPU `Software` gagne **`-39,7 %` (`641,955 → 386,917 ms`)**. Sur `OpenGL`, descendre l'échelle de `1.00` à `0.70` abaisse encore la médiane stéréo de **`29,521 ms` à `19,298 ms` (`51,0 FPS`, soit `-49,1 %` cumulés par rapport aux `38,501 ms` avant S4)**, tout en permettant de revenir instantanément à `0.85` ou `1.00` (`F8`) dès que la lisibilité fine du pupitre 3D prime.

### Décision S4-3 : Forme de la zone interdite autour d'un meuble tourné dans la grille (Armel Kevin)
- **Problème :** En vérifiant le mode `OBB` actif par défaut (`collision_grille_obb = 1`) avec `scripts/verifier_passage_chaises.py`, j'ai constaté que `PointDansOBB2D` agrandit le rectangle du meuble de `0,22 m` dans son propre repère. Les coins de la zone interdite dépassent alors de `0,22 × √2 ≈ 0,31 m`, et entre `chaise_1` (12°) et `chaise_2` (-10°) il ne reste qu'une bande de `0,10 m`, plus étroite qu'une case : le passage entre les deux chaises est **fermé** (`80` cases bloquées contre `72` en `AABB`), alors que les chaises réelles sont séparées de `0,61 m` (détail dans `docs/NAVIGATION.md`, partie 5).
- **Option A :** Revenir au mode `AABB` (`collision_grille_obb = 0`) : le passage est rouvert, mais on perd le gain du mode `OBB` sur les meubles allongés et tournés (tableau d'affichage à -20°).
- **Option B :** Garder le test dans le repère du meuble, mais bloquer une case seulement si son centre est à moins de `0,22 m` du rectangle réel du meuble (zone interdite à coins arrondis) : dans `PointDansOBB2D`, calculer le dépassement hors du rectangle non agrandi, `ex = max(|lx| - demiX, 0)` et `ez = max(|lz| - demiZ, 0)`, puis tester `ex² + ez² ≤ 0,22²`. Une multiplication et une addition de plus par case testée, sans racine carrée.
- **Choix retenu :** **Option B**, implémentée en S4 dans `PointDansOBB2D` (`src/interface/GrilleNavigation.cpp`, nouveau champ `marge` dans `ObstacleOriente2D`). Le fichier a été vérifié par une compilation syntaxique contre les en-têtes de Nkentseu ; la validation dans le simulateur (`N` et `G`) et la mesure du temps de reconstruction restent à faire sur un build complet.
- **Raison :** C'est la seule des deux options qui garde à la fois le passage entre les chaises (ouvert avec `72` cases bloquées, d'après le script) et le bénéfice du mode `OBB` sur les meubles allongés. Le surcoût est négligeable devant le temps de reconstruction mesuré (`9,1 µs` à `19,2 µs`), et le mode *splatting* reste valable puisque la zone arrondie est contenue dans le rectangle agrandi actuel. Je mesurerai le temps de reconstruction avant et après la correction.

---

## Semaines 5 & 6 (S5 – S6 : préparation opérationnelle de la persistance, de l'étude et du paquet `v1.0`)

### Décision S5-1 : Rechargement automatique de `assets/meubles_sauvegarde.cfg` et outillage standardisé des passations (`U` / `F6`)
- **Problème :** Garantir qu'un réaménagement de la pièce persiste réellement d'une exécution à l'autre (Jalon S5) tout en évitant toute erreur de manipulation humaine entre l'Essai 1 (couloir ouvert à `0,70 m`) et l'Essai 2 (couloir refermé) lors des passations des $\ge 6$ participants `ANI-IA-5089`.
- **Option A :** Exiger un rechargement manuel systématique après chaque lancement et déplacer `chaise_2` approximativement à la souris entre deux participants.
- **Option B :** Recharger automatiquement `assets/meubles_sauvegarde.cfg` au démarrage dès qu'il est présent (`charger_sauvegarde_auto = 1`, avec remise à zéro propre via `Retour arrière`), ajouter le sélecteur d'identifiant anonymisé `P01..P06` (`U`) dirigeant l'export automatique vers `docs/data/passations_etude.csv`, et ajouter la bascule reproductible `F6` qui place `chaise_2` exactement à `x = -0,60 m` pour l'Essai 2.
- **Choix retenu :** **Option B (persistance automatique + contrôle expérimental déterministe `U` / `F6`)**.
- **Raison :** Assure la persistance transparente exigée au Jalon S5 et garantit que tous les participants `P01..P06` affrontent exactement la même géométrie de contournement A\* lors de leur second essai.

### Décision S6-1 : Paquet livrable autonome allégé (`10,95 Mo` vs `206,07 Mo`) hors historique Git
- **Problème :** Produire un paquet exécutable autonome contenant ses nuanceurs `.nksl` et ses fichiers `.cfg` sans inclure de ressources superflues ni jamais commiter de binaires dans Git.
- **Option A :** Copier l'intégralité du dossier `Resources/NKRenderer/` dans l'archive `.zip` (`206,07 Mo`, dont `209 Mo` bruts de textures PBR de démonstration non utilisées par notre géométrie procédurale).
- **Option B :** Automatiser l'assemblage dans `scripts/creer_paquet_livraison.py` (`--platform windows` / `--platform linux`) vers `dist/` (ignoré par `.gitignore`) en n'embarquant que l'exécutable `Release`, `assets/*.cfg`, `Resources/NKRenderer/Shaders/` et `LUT/`.
- **Choix retenu :** **Option B (archive autonome filtrée de `10,95 Mo` attachée à la Release GitHub `v1.0`)**.
- **Raison :** Réduit de **`94,7 %`** la taille du paquet téléchargeable par le correcteur et la personne servie, tout en garantissant zéro dépendance externe au lancement.
