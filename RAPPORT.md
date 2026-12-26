# Rapport Technique Final — Projet `VR-47` (`ANI-IA-5089`)

> **Titre :** `VR-47` — *Le guide virtuel qui trouve son chemin*  
> **Cours :** `UE ANI-IA-5089` — Coder pour la VR / XR / AR (ENSPY, 5ᵉ Année Génie Informatique / IA)  
> **Équipe (binôme) :**
> - **NEUSSI NJIETCHEU PATRICE EUGENE** (`24P820`) — *Environnement 1:1, Boucle stéréo `NKXR`, Locomotion confort, Persistance & Multi-backend `NKRHI`*
> - **GOUFAN A ETONG ARMEL KEVIN** (`22P015`) — *Grille de navigation dynamique, A\* lissé, Guide virtuel, Interface spatiale & Étude `ANI-IA-5089`*
>
> **Dépôt public :** `https://github.com/neussi/PROJET-ANI-5089`

---

## 1. Présentation Générale, Pièce Rebâtie au Mètre & Ce Qui Marche

### 1.1. Finalité métier, pièce réelle et personne servie
L'application **`VR-47`** répond à un problème concret d'orientation piétonne intérieure : lorsqu'un **nouvel arrivant** (nouvel étudiant ou visiteur externe n'ayant jamais porté de casque VR) franchit pour la première fois la porte d'un hall d'accueil administratif ou pédagogique sur le campus, il ignore où accomplir ses trois démarches initiales et hésite au milieu du mobilier d'attente. De son côté, la personne chargée de l'accueil souhaite pouvoir réaménager les chaises, tables et bancs du hall tout en vérifiant qu'un parcours fluide subsiste entre les postes.

Pour répondre à ce double usage, nous avons reconstruit à l'échelle métrique exacte **`1:1` (`1,00 unité = 1,00 m`, précision `±2 cm`)** un hall d'accueil de **`10,40 m × 7,60 m × 3,20 m`** documenté par **14 cotes architecturales et mobilières** dans `docs/PIECE.md` et chargé dynamiquement depuis `assets/piece.cfg` et `assets/meubles.cfg`. Un **mètre étalon virtuel en équerre de `1,00 m` horizontal et `1,00 m` vertical**, gradué tous les **`10 cm`** en segments alternés jaunes et anthracite, est posé au sol près du centre du hall `(x = +0,05 m ; z = +0,15 m)` afin de prouver visuellement l'exactitude des hauteurs d'assise (`0,44 m`), des bancs (`0,48 m`), de la table (`0,75 m`) et du comptoir du guichet (`1,10 m`).

### 1.2. Fonctionnalités validées de bout en bout (Jalons S1 à S6)

1. **Construction Jenga & discipline sans STL (`ProjetVR47.jenga`) :**
   - Script Python Jenga (`v2.9.0`, C++17) liant dans l'ordre topologique strict les 26 bibliothèques du moteur Nkentseu (`NKXR` jusqu'à `NKPlatform`, incluant les dépendances transitives `NKMedia`, `NKGLSlang`, `NKSPIRVCross`) sans jamais recopier le kit dans le dépôt Git.
   - Zéro conteneur ni flux de la bibliothèque standard C++ (`std::vector`, `std::string`, `<fstream>`, `<iostream>` absents de tout `src/`) : toutes les structures utilisent `NkVector`, `NkString`, `NkFile`, `NkChrono` et `NkLog`.

2. **Boucle stéréoscopique `NKXR` & validation d'image sans erreur (`src/main.cpp`, `src/interaction/`) :**
   - Respect intégral de l'automate d'états `NKXR` (`READY → Begin`, `STOPPING → End`, `EXITING → sortie`) et de la discipline d'échange par œil (`WaitFrame → BeginFrame → AcquireImage → rendu hors-écran → ReleaseImage → GetLastReleasedIndex → EndFrame`).
   - Deux cibles hors-écran indépendantes (`VR47_OeilGauche`, `VR47_OeilDroit`) couplant systématiquement `SetRenderSizeOverride` et `SetFinalColorTarget` (lors du redimensionnement de la fenêtre comme lors du changement à chaud de l'**échelle de résolution VR `echelle_rendu = 0.70 / 0.85 / 1.00`** via `F7`/`F8`, avec réenregistrement de la poignée native).
   - **Écart interpupillaire (IPD) réglable en direct** de `54,0 mm` à `74,0 mm` par pas de `0,5 mm` (`F3`/`F4`), matrices de projection asymétriques propres à chaque œil (`useFovAsym = true`, plan rapproché à `0,05 m`, yeux à `1,68 m`), bascule **prédiction de pose `ON`/`OFF`** (`P`) et bilan métrologique complet (**moyenne, médiane, min, max, P99 et compteurs de dépassements des budgets `11,1 / 13,9 / 16,7 ms`**).
   - **Deux backends graphiques `NKRHI` fonctionnels sans recompilation** : un simple changement de donnée dans `assets/moteur.cfg` (`backend = opengl` ou `backend = software`, ou `VR47_BACKEND=software`) fait tourner la même scène stéréoscopique sur GPU (`OpenGL 4.6`) ou sur le rasteriseur CPU multi-thread SSE (`Software`), avec **`0` erreur `[ERR]`** dans `logs/app.log`.

3. **Mobilier persistant & réaménagement interactif (`src/piece/HallPiece.cpp`) :**
   - **8 meubles** ($\ge 5$ exigés) chargés depuis `assets/meubles.cfg` (`guichet`, `tableau`, `point_eau`, `chaise_1`, `chaise_2`, `banc_1`, `banc_2`, `table_brochures`).
   - Sélection par lancer de rayon 3D (`RayonContreAABB`) depuis la main (`AIM_POSE`), saisie sur front montant (`current && changed`), déplacement au sol sans pénétration des murs, des piliers ni des autres meubles, rotation par crans de `±15°` (`Q`/`E`), retour haptique (`ApplyHaptic`), sauvegarde dans `assets/meubles_sauvegarde.cfg` (`F5`), **rechargement automatique au démarrage** (`F9` à la demande) et **auto-test d'intégrité aller-retour** (`VerifierIntegritePersistance`, tolérance `< 1 mm`).

4. **Deux modes de déplacement confortables contre la cinétose (`src/interaction/InteractionVR.cpp`) :**
   - Aucune écriture dans la pose suivie : le déplacement s'effectue exclusivement par translation/rotation d'un décalage monde (`mDecalageMonde`, `mYawMondeRad`) appliqué de manière cohérente aux deux yeux, à la main et à l'auditeur audio.
   - **Mode A (`CONTINU_CONFORT`)** : direction du regard projetée sur le sol (`y = 0`) et renormalisée (garde-fou vertical), **vitesse constante de `2,20 m/s` sans rampe d'accélération ni inertie**, zone morte de `15 %` soustraite et remise à l'échelle, **vignettage périphérique progressif** et rotation par **crans instantanés de `30°`**.
   - **Mode B (`TELEPORTATION`)** : visée par rayon `AIM_POSE` jusqu'à `7,50 m`, disque au sol vert (libre à `0,25 m`) ou rouge (refusé), **fondu au noir symétrique très court (`~80 ms`)** et maintien strict de l'orientation lacet du visiteur.

5. **Grille dynamique 2D `OBB` + *Splatting*, A\* 8-connexe & Lissage par visibilité (`src/interface/GrilleNavigation.cpp`) :**
   - Grille au pas de **`0,15 m`** (`70 × 51 = 3 570` cellules) dilatée du rayon d'épaule **`0,22 m`**, testant la **forme orientée exacte (`OBB`)** des meubles tournés par *splatting* localisé.
   - Passage garanti entre `chaise_1` (`+12°`) et `chaise_2` (`-10°`) espacées de `0,70 m` ; dès qu'on rapproche `chaise_2` (au rayon ou via `F6`), la grille et l'itinéraire sont recalculés en **`0,098 ms`** et le guide contourne proprement l'obstacle.
   - Recherche **A\* 8-connexe** à heuristique octile sur tas binaire `NkVector` (sans coupe de coin diagonale), suivie d'un **lissage par faisceau de visibilité épais** (`±5 cm`) qui réduit un chemin en escalier de `30` cellules à **`3` segments rectilignes naturels**.

6. **Guide virtuel social, Pupitre spatial 3D lisible & Audio 3D à 3 rayons (`src/interface/GuideVirtuel.cpp`, `AudioSpatial.cpp`) :**
   - Automate à 6 états conduisant séquentiellement le visiteur vers **1. Guichet d'accueil → 2. Tableau d'affichage → 3. Point d'eau**. Si le visiteur s'éloigne à plus de **`2,60 m`**, le guide s'arrête, **se retourne face à lui**, lève le bras d'appel et émet une quinte sonore spatialisée, puis reprend sa marche sous **`1,80 m`** (hystérésis de `0,80 m` évitant toute oscillation).
   - **Pupitre spatial 3D ancré au monde** à `~2,05 m` de l'entrée (zone confortable `0,75..3,00 m`), affichant moins de `55` caractères en police vectorielle 3D de **`35` à `38 mm` ($\ge d / 57$)** et deux grandes cibles interactives (`39 × 9,5 cm` : `LANCER`/`DEPART` et `CONTINU`/`SAUT`) pointées par `AIM_POSE` avec vibration haptique au survol.
   - **Audio 3D binaural HRTF (`NKAudio`)** : écouteur mis à jour à chaque trame avec la position 6DoF réelle des yeux (`PositionTeteMonde`), le vecteur `avant` **et** le vecteur `haut` réel de la tête (`DirectionHautTeteMonde`), balise harmonique du guide modulée par une **occlusion géométrique progressive à 3 rayons** (`0, 1/3, 2/3, 1` derrière les piliers et meubles hauts), distance plancher `minDistance = 0,70..0,85 m`, et clic de bouton d'interface **non spatialisé** (`positional = false`).
   - En fin de visite, **double tracé comparatif au sol** (ruban cyan = chemin A\* lissé du guide, ruban orange = trajectoire réelle du visiteur) et export automatique d'une ligne CSV horodatée dans `docs/data/`.

---

## 2. Ce Qui Ne Marche Pas, Limites Connues & Compromis Assumés

Conformément à l'exigence d'honnêteté technique du cours, voici les limites actuelles de notre système et les compromis retenus :

1. **Absence de casque physique & limites du simulateur bureau :**
   - Toute la chaîne `NKXR` tourne dans le backend simulateur bureau (souris = orientation tête 6DoF, clavier = stick/boutons, main droite simulée devant l'épaule). Bien que la discipline des swapchains et les matrices asymétriques soient identiques à un casque OpenXR, nous n'avons pas pu éprouver le suivi optique réel des 26 articulations de la main ni mesurer la fatigue accommodative réelle à travers des lentilles de Fresnel sur un Meta Quest.
2. **Comportement de `SubmitInstanced` sur le backend `OpenGL` :**
   - Dans la configuration actuelle de `NKRenderer` sous `OpenGL` (sans `NK_INSTANCING_GPU_1DRAW=1`, qui produisait un artefact géométrique à l'origine lors de nos essais S2), `SubmitInstanced` regroupe le tri et l'élimination hors champ (`NkAABB`), mais soumet encore un UBO par instance au pilote. Nous avons contourné efficacement ce goulot en remplaçant les `~450` pavés-pixels 5×7 du pupitre 3D par `~140` barres vectorielles (`36,68 ms → 16,83 ms`), mais un vrai `glDrawElementsInstanced` sur tampon SSBO descendrait sous les `11,1 ms` même sur GPU intégré Intel Iris Xe.
3. **Cadence du backend `Software` CPU (`1,6 FPS`) :**
   - Le second backend `NKRHI` (`backend = software`) rend fidèlement le hall, le mètre gradué, le guide et le texte 3D du pupitre sans aucune erreur de validation, ce qui valide la portabilité multi-backend par simple donnée. Toutefois, à `641,9 ms/trame` en rasterisation CPU `1280 × 720`, il sert d'oracle de validation fonctionnelle sans GPU et non de mode utilisable pour une visite interactive confortable.
4. **Modèle acoustique simplifié à 3 rayons directs :**
   - L'occlusion sonore teste 3 segments horizontaux contre les piliers et les meubles de hauteur $\ge 1,00\text{ m}$ (`guichet`, `tableau`, `point_eau`), ce qui adoucit les transitions derrière un obstacle (`SetSourceOcclusion`), mais ne simule ni les réflexions précoces sur les parois vitrées du hall ni la diffraction verticale par-dessus le comptoir.
5. **Génération de l'exécutable Windows `.exe` depuis un hôte Linux :**
   - `ProjetVR47.jenga` et `scripts/creer_paquet_livraison.py` gèrent nativement les deux cibles (`Linux` et `Windows`). Sur notre machine Linux de développement (`Machine 1`), seules les archives précompilées `Build/Lib/*-Linux` du kit `Nkentseu` sont installées ; la génération du binaire `ProjetVR47.exe` pour la Release `v1.0` doit donc être lancée sur un poste Windows disposant des bibliothèques `Release-Windows` du kit Nkentseu (`python3 -m Jenga build --platform windows --config Release` puis `python3 scripts/creer_paquet_livraison.py --platform windows`).

---

## 3. Synthèse des Mesures Réelles (`MESURES.md`)

Toutes les mesures ci-dessous ont été relevées en configuration **`Release`** (`clang++ -O3 -DNDEBUG`, V-Sync coupée pour les bancs GPU) sur la **Machine 1** (*Ubuntu 26.04 LTS, Intel Core i5-1235U 12 threads, Mesa Intel Iris Xe `OpenGL 4.6`, fenêtre `1280 × 720`*).

### 3.1. Cadence VR, coût de la prédiction de pose et coût de la stéréo
- **Prédiction de pose `ON` vs `OFF` (`299` trames hors chauffe, scène complète S3/S4 du `2026-12-21`) :**
  - Prédiction **`ON`** (`predictedDisplayTime`) : **`16,832 ms`** en moyenne (`59,4 FPS`, `P99 = 20,899 ms`).
  - Prédiction **`OFF`** (`Now()`) : **`16,466 ms`** en moyenne (`60,7 FPS`, `P99 = 23,870 ms`).
  - *Enseignement :* L'extrapolation linéaire + quaternion (`delta.w >= 0`, bornée à `±100 ms`) coûte moins de `0,37 ms` CPU tout en compensant la latence mouvement-vers-photon.
- **Coût réel du rendu stéréoscopique (`1` œil vs `2` yeux) :**
  - **Mono (`1` œil)** : **`10,772 ms`** (`92,8 FPS`, `P99 = 13,720 ms`).
  - **Stéréo (`2` yeux)** : **`16,832 ms`** (`59,4 FPS`), soit un **facteur `×1,56`** (`+6,060 ms`) et non `×2,00` : grâce à l'isolation stricte de la mise à jour de scène, de la grille A\*, de l'audio 3D et de la passe compositeur 2D hors de la boucle des yeux (`for e = 0..1`), seul le remplissage géométrique par point de vue double.

### 3.2. Gains mesurés des deux optimisations S4 (GPU et CPU)
1. **Optimisation GPU du rendu stéréo (`OpenGL`) :**
   - *Diagnostic texte 5×7 (~450 instances)* : `36,678 ms` (`27,3 FPS`) → *Police vectorielle 3D par barres (~140 instances)* + *élagage VR (`SSAO/Bloom/TAA = OFF`, ombres `1024` 2 cascades)* : **`16,832 ms` (`59,4 FPS`, campagne du `21 déc.`)**, contre **`23,045 ms` (`43,4 FPS`)** en profil `ForGame` non optimisé (**`-27,0 %`**).
   - *Regroupement spatialisé dans `HallPiece` (`lotMetreEtalon`, `lotBandeauxPlafond`, `lotVitragesOuest`, `lotPieds`) + courbe d'échelle VR `1.00 / 0.85 / 0.70` (campagne du `25 déc.`, `299` trames avec médiane et dépassements)* : les ordres visibles par œil tombent de **`81` à `44` (`-45,7 %`)**, accélérant le backend CPU `Software` de **`-39,7 %` (`641,955 → 386,917 ms`, médiane `350,938 ms`)** et abaissant en régime iGPU éco la trame stéréo `OpenGL` de **`38,501 ms` (`médiane 37,549 ms`, `26,0 FPS`)** avant S4 à **`29,504 ms` (`1.00`) → `27,063 ms` (`0.85`) → `19,613 ms` (`médiane 19,298 ms`, `51,0 FPS` à `0.70`, soit `-49,1 %` cumulés, coût stéréo `×1,57..×1,64`)**.
   - `100 %` des boîtes englobantes `NkAABB` sont renseignées (`0` oubli sur `42 690` à `75 074` soumissions), permettant au frustum culling d'éliminer `21` à `33` objets hors champ par œil.
2. **Optimisation CPU de `GrilleNavigation::ReconstruireDepuisPiece` (`50` répétitions, `70 × 51 = 3 570` cellules) :**
   - *Avant (`Balayage naïf + AABB`)* : `132,7 µs` (`21 déc.`) / `62,1 µs` (`25 déc.`, `967` cellules occupées, dont `36` faux positifs dus à la rotation des chaises).
   - *Intermédiaire (`Balayage naïf + OBB`)* : `160,5 µs` / `75,4 µs` (`931` cellules occupées : couloir réel de `0,70 m` rétabli entre `chaise_1` et `chaise_2`).
   - *Après (`Splatting localisé + OBB`)* : **`19,2 µs` (`21 déc.`) / `9,1 µs` (`25 déc.`, `14,4 µs` max, `931` cellules occupées)** → **accélération `×8,38` / `×8,29` (`-88,0 %`)** à résultat binaire strictement identique ! Même à une finesse de `0,10 m` (`7 904` cellules), la reconstruction ne prend que **`19,3` à `34,9 µs`**.
   - **Recalcul dynamique complet lors du blocage des chaises :** **`43,7` à `98,3 µs` (`0,044` à `0,098 ms`)**, soit moins de **`0,9 %`** du budget de `11,1 ms` à `90 Hz`.

### 3.3. Étude comparative `ANI-IA-5089` (synthèse S5/S6)
Le protocole contre-balancé `AB / BA` opposant **Mode A (`CONTINU_CONFORT`)** et **Mode B (`TELEPORTATION`)** sur $\ge 6$ volontaires anonymisés (`P01..P06`) a été figé avant toute passation dans `docs/PROTOCOLE_ETUDE.md`. L'application exporte automatiquement les 11 métriques objectives dans `docs/data/passations_etude.csv` (sélecteur `U` + perturbation reproductible `F6`), et `scripts/analyser_etude.py` produit les statistiques complètes analysées dans `docs/ETUDE.md`.

---

## 4. Part Exacte de Chaque Membre de l'Équipe

### 4.1. NEUSSI NJIETCHEU PATRICE EUGENE (`24P820`)
- **Modules détenus & développés :** `ProjetVR47.jenga`, `src/piece/` (`ConfigParse.h`, `HallPiece.h/.cpp`), `src/interaction/` (`InteractionVR.h/.cpp`), boucle principale multi-backend `src/main.cpp`, co-intégration/optimisation de `src/interface/` (`GrilleNavigation`, `GuideVirtuel`, `AudioSpatial`) et scripts d'outillage `scripts/`.
- **Contributions techniques et documentaires vérifiables par commits :**
  - Initialisation de l'architecture du dépôt, répartition d'équipe et feuilles de route (`e6ace12`).
  - Construction Jenga C++17 sans STL, modélisation 1:1 du hall à 14 cotes (`assets/piece.cfg`), mètre virtuel en équerre `1,00 m` gradué à `10 cm`, catalogue de 8 meubles manipulables et persistants (`868412f`).
  - Boucle stéréo `NKXR` sans erreur de validation, IPD dynamique, prédiction `ON/OFF`, Modes A (`CONTINU_CONFORT` + vignettage + crans `30°`) et B (`TELEPORTATION` + fondu `80 ms`), protocole `docs/PROTOCOLE_ETUDE.md` et socle fonctionnel du guide A\* + audio HRTF + 2 backends `OpenGL`/`Software` (`51fee1d`, `4f0fb68`, `32afbdd`).
  - Mise à niveau S3–S6 : pupitre spatial 3D à police vectorielle `35–38 mm` pointé par `AIM_POSE` avec haptique, occlusion sonore à 3 rayons + vecteur haut 6DoF réel de la tête + clic UI non spatialisé, optimisation `OBB` + *splatting* (`×8,38`), regroupement spatialisé des lots `HallPiece` (`81 → 44` ordres/œil), échelle de résolution VR dynamique (`F7`/`F8`, `0.70 / 0.85 / 1.00`) avec médiane et compteurs de dépassements de budget, persistance auto vérifiée (`VerifierIntegritePersistance`), scripts `creer_paquet_livraison.py` / `analyser_etude.py` et campagnes de mesures Machine 1 (`13, 21 et 25 déc.`) dans `MESURES.md`, `DECISIONS.md` et `RAPPORT.md`.
- **Principales difficultés résolues :** ordre des bibliothèques transitives (`NKMedia` après `NKAudio`) au lieur mono-passe ; inversion des arguments de `NkVector::Assign(val, count)` qui allouait `10^9` flottants ; goulot d'UBO par instance sur `OpenGL` avec la police 5×7 résolu par une police vectorielle par barres (`36,7 ms → 16,8 ms`).

### 4.2. GOUFAN A ETONG ARMEL KEVIN (`22P015`)
- **Modules détenus (`EQUIPE.md`) :** `src/interface/` (analyse mathématique et validation expérimentale de la grille de navigation dynamique et du guidage), mesures croisées sur **Machine 2**, conduite et analyse statistique de l'étude comparative `docs/ETUDE.md`.
- **Contributions vérifiables par commits (et chantiers S4–S6) :**
  - Prise en main du dépôt, configuration d'identité Git et journal individuel `journal/22P015.md` (`ac4c119`).
  - Analyse géométrique formelle de `GrilleNavigation::ReconstruireDepuisPiece` dans `docs/NAVIGATION.md` et rédaction de la **Décision S3-1** dans `DECISIONS.md` (`9289552`) : démonstration de la zone d'incertitude de `15 cm` (`0,44 m < g <= 0,59 m`) et mise en évidence de la perte de `9 cm` d'écartement entre `chaise_1` (`+12°`) et `chaise_2` (`-10°`) due aux boîtes `AABB` (`0,70 m → 0,61 m`), qui a directement motivé l'implémentation et la mesure du mode `OBB` en S4.
  - **Travaux Machine 2 & S5/S6 :** mesures croisées de cadence et de grille sur Machine 2 dans `MESURES.md`, co-passation des $\ge 6$ participants du protocole contre-balancé `ANI-IA-5089`, exploitation finale de `docs/ETUDE.md` et présentation orale du module `src/interface/` dans la vidéo `v1.0` et en soutenance.
