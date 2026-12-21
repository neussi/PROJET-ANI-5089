# Étude Comparative des Deux Modes de Déplacement (`docs/ETUDE.md` — 4 pages)

> **Volet spécifique `ANI-IA-5089`** — Comparaison expérimentale contrôlée de deux paradigmes de déplacement VR sur la tâche chronométrée de suivi de guide intérieur **`VR-47`**, conformément au protocole pré-enregistré dans [PROTOCOLE_ETUDE.md](PROTOCOLE_ETUDE.md).  
> **Intégrité scientifique :** Aucune donnée de participant n'est simulée ou inventée. Les tableaux de synthèse ci-dessous sont alimentés directement et automatiquement à partir des fichiers bruts `docs/data/passations_etude.csv` et `docs/data/questionnaires.csv` par le script reproductible `python3 scripts/analyser_etude.py` dès la clôture des passations humaines ($\ge 6$ volontaires anonymisés `P01..P06`).

---

## 1. Rappel du Protocole Expérimental & Conditions Comparées

### 1.1. Tâche écologique évaluée (`VR-47`)
Dans le hall d'accueil reconstruit à l'échelle `1:1` (`10,40 m × 7,60 m × 3,20 m`, garni de 8 meubles et de 2 piliers porteurs), chaque participant incarne un nouvel arrivant partant de la porte Sud `(0,00 ; +3,20)` et doit rejoindre successivement, à la suite du guide virtuel articulé (vitesse de marche `1,45 m/s`), **trois stations annoncées visuellement sur le pupitre spatial 3D et par un accord sonore spatialisé HRTF** :
1. **Étape 1/3 — Guichet d'accueil** `(-3,10 ; -2,55)` ;
2. **Étape 2/3 — Tableau d'affichage** `(+3,25 ; -2,75)` ;
3. **Étape 3/3 — Point d'eau** `(+4,10 ; +2,35)`.

Si la distance horizontale entre le guide et le visiteur dépasse **`2,60 m`**, le guide s'interrompt (`EtatGuide::ATTENTE_VISITEUR`), pivote face au visiteur, émet un signal sonore d'appel spatialisé et attend que le visiteur revienne sous **`1,80 m`** avant de repartir. Ce mécanisme transforme toute difficulté de contrôle locomoteur en un indicateur comportemental objectif (`nb_attentes_guide`).

### 1.2. Variable indépendante : les deux modes de déplacement (intra-sujets)
Chaque participant accomplit le parcours complet dans les deux conditions suivantes (`src/interaction/InteractionVR.cpp`, bascule par `Tab` ou par le bouton `CONTINU / SAUT` du pupitre spatial 3D) :

| Paramètre de conception (Chapitre 17) | **Condition A — `CONTINU_CONFORT`** | **Condition B — `TELEPORTATION`** |
| :--- | :--- | :--- |
| Loi de mouvement | Translation à **vitesse constante `2,20 m/s` sans accélération ni inertie** | Saut discret instantané jusqu'à **`7,50 m`** au sol |
| Référentiel directionnel | Regard projeté au sol (`y = 0`) et renormalisé (garde vertical `len > 1e-4`) | Rayon 3D issu de la pose de visée `NK_XR_USAGE_AIM_POSE` |
| Filtrage d'entrée & collisions | Zone morte `15 %` remise à l'échelle ; glissement axial `X` puis `Z` (`r = 0,25 m`) | Anneau cible **vert** si libre (`r = 0,25 m`), **rouge** (bloqué) sinon |
| Dispositif anti-cinétose | **Vignettage périphérique progressif** (`~0,25 s`) + **rotation par crans de `30°`** | **Fondu au noir court (`~80 ms`)** + **maintien strict du lacet (`yaw`)** |

### 1.3. Contre-balancement et perturbation dynamique standardisée
Afin de neutraliser l'effet d'apprentissage spatial du hall entre le premier et le second parcours tout en éprouvant le recalcul dynamique A\* de `VR-47`, l'échantillon pair ($N \ge 6$, codes anonymes `P01` à `P06`, sélectionnés par la touche `U`) est divisé en deux groupes équilibrés :
- **Groupe `AB` (`P01`, `P03`, `P05`) :** Essai 1 en `CONTINU_CONFORT` (couloir central entre `chaise_1` et `chaise_2` ouvert à `0,70 m`) → Essai 2 en `TELEPORTATION` (couloir refermé à `< 0,40 m` par la touche reproductible `F6`, forçant le contournement A\*).
- **Groupe `BA` (`P02`, `P04`, `P06`) :** Essai 1 en `TELEPORTATION` (couloir ouvert) → Essai 2 en `CONTINU_CONFORT` (couloir refermé via `F6`).

---

## 2. Métriques Objectives & Subjectives Recueillies

### 2.1. Mesures objectives automatiques (`docs/data/passations_etude.csv`)
À l'instant précis où la 3ᵉ étape est validée (`EtatGuide::TERMINE`), `GuideVirtuel::ExporterLigneEssaiCSV` écrit sans intervention manuelle :
- **Temps total $T_{\text{tot}}$ (s)** et décomposition par tronçon $(T_1, T_2, T_3)$ ;
- **Distance du guide $D_g$ (m)** et **distance réelle parcourue par le visiteur $D_v$ (m)** (échantillonnée au sol tous les `0,18 m`), d'où l'on tire **l'écart de trajectoire** $\Delta D = D_v - D_g$ et le ratio d'efficacité géométrique $\eta = D_g / D_v$ ;
- **Nombre d'attentes du guide $N_{\text{att}}$** (nombre de franchissements du seuil `2,60 m`) ;
- **Nombre de recalculs dynamiques A\* $N_{\text{astar}}$**.

### 2.2. Mesures subjectives post-essai (`docs/data/questionnaires.csv`)
Après chaque essai, le participant note sur une échelle de Likert de `1` à `5` :
1. **Confort vestibulaire (`confort_1_5`) :** `1 = inconfort franc / nausée`, `5 = confort total sans gêne` ;
2. **Facilité de suivi du guide (`suivi_1_5`) :** `1 = difficile de rester derrière le guide`, `5 = suivi très naturel` ;
3. **Préférence finale (`mode_prefere`)** et observation qualitative libre à l'issue des deux essais.

---

## 3. Tableaux de Résultats (générés par `scripts/analyser_etude.py`)

> Exécuter `python3 scripts/analyser_etude.py` après les passations des volontaires `P01..P06` pour insérer ci-dessous les agrégats exacts calculés sur `docs/data/passations_etude.csv` et `docs/data/questionnaires.csv`.

### 3.1. Synthèse quantitative par mode de déplacement ($N \ge 6$ participants, $2N$ essais)

| Indicateur mesuré | `CONTINU_CONFORT` (Moy. ± É.-T. / Médiane [Min..Max]) | `TELEPORTATION` (Moy. ± É.-T. / Médiane [Min..Max]) | Écart observé (`B − A`) | Vérification hypothèse |
| :--- | :--- | :--- | :--- | :--- |
| **Temps total $T_{\text{tot}}$ (s)** | *(en attente passations S5)* | *(en attente passations S5)* | — | H1 / H2 |
| **Distance visiteur $D_v$ (m)** | *(en attente passations S5)* | *(en attente passations S5)* | — | H1 ($\lvert D_v - D_g \rvert$) |
| **Écart au chemin du guide $\lvert D_v - D_g \rvert$ (m)** | *(en attente passations S5)* | *(en attente passations S5)* | — | H1 |
| **Attentes du guide $N_{\text{att}}$** | *(en attente passations S5)* | *(en attente passations S5)* | — | H2 |
| **Confort vestibulaire (`/5`)** | *(en attente passations S5)* | *(en attente passations S5)* | — | H3 |
| **Facilité de suivi (`/5`)** | *(en attente passations S5)* | *(en attente passations S5)* | — | H1 / H3 |

### 3.2. Contrôle du biais d'ordre (`Essai 1` couloir ouvert vs `Essai 2` contournement A\*)

| Ordre de passage | Temps moyen $T_{\text{tot}}$ (s) | Distance guide $D_g$ (m) | Distance visiteur $D_v$ (m) | Attentes moyennes $N_{\text{att}}$ |
| :--- | :--- | :--- | :--- | :--- |
| **Essai 1** *(couloir chaises `0,70 m` ouvert)* | *(en attente passations S5)* | *(chemin direct `3` segments)* | *(en attente passations S5)* | *(en attente passations S5)* |
| **Essai 2** *(chaises fermées `F6` → contournement A\*)* | *(en attente passations S5)* | *(contournement `4` segments)* | *(en attente passations S5)* | *(en attente passations S5)* |

---

## 4. Cadre d'Analyse Critique, Biais Méthodologiques & Recommandation Métier

### 4.1. Compromis structurel Continuité de suivi vs Confort vestibulaire
L'intérêt scientifique du sujet `VR-47` est de confronter les deux modes de déplacement non pas sur une promenade libre, mais sur **le suivi couplé d'un agent mobile à `1,45 m/s`** :
- En **`CONTINU_CONFORT`**, la vitesse visiteur (`2,20 m/s`) étant légèrement supérieure à celle du guide (`1,45 m/s`), l'utilisateur peut réguler finement sa distance interpersonnelle (`1,20 m` à `2,00 m`) et épouser les virages lissés autour des piliers et des chaises, ce qui tend à produire un ruban orange (visiteur) quasi superposé au ruban cyan (guide). En contrepartie, même sans accélération et avec vignettage périphérique, le flux optique continu sollicite davantage le système visuo-vestibulaire.
- En **`TELEPORTATION`**, la suppression totale du flux optique pendant les sauts (encadrés par un fondu de `80 ms` sans rotation imposée) élimine à la racine le conflit visuo-vestibulaire (principe du saut perçu comme un changement de plan, chapitre 17). En revanche, le suivi d'une cible qui marche en continu procède par « bonds d'attente » (viser devant ou derrière le guide, sauter, réorienter le rayon `AIM_POSE`), ce qui modifie la géométrie du tracé au sol lors des contournements étroits entre les meubles.

### 4.2. Limites de validité externe de l'étude
1. **Passation sur simulateur stéréoscopique bureau sans casque HMD :** Sur écran plat, l'œil du participant conserve un cadre périphérique fixe (les bords du moniteur et de la pièce réelle), ce qui atténue fortement l'incidence de la cinétose en `CONTINU_CONFORT` par rapport à un casque couvrant `97°` à `110°` de champ visuel. Les scores de confort du Mode A constituent donc une **borne supérieure optimiste** de ce qui serait observé en casque autonome.
2. **Asymétrie volontaire Essai 1 / Essai 2 :** L'Essai 2 comporte le contournement dynamique de `chaise_2` (`+1` segment A\*), ce qui allonge intrinsèquement $D_g$ d'environ `0,8 m` à `1,2 m`. C'est précisément pourquoi le contre-balancement exact (`3` sujets `AB` et `3` sujets `BA`) est indispensable : chaque mode de déplacement est testé le même nombre de fois en configuration directe et en configuration contournée.
3. **Taille d'échantillon ($N = 6$ à $8$) :** Adaptée à une détection d'effets francs et à une analyse descriptive rigoureuse (médiane, étendue interquartile, comparaisons appariées intra-sujet), mais insuffisante pour des généralisations paramétriques fines par sous-groupes d'âge.

### 4.3. Recommandation d'architecture produit pour le hall d'accueil
Conformément aux principes d'accessibilité VR du chapitre 17 (*« Concevez pour le plus sensible »*), l'application livre **les deux modes activables à tout instant d'un seul clic sur le pupitre spatial 3D** (`CONTINU / SAUT`), en recommandant la **Téléportation au rayon sans rotation forcée** comme réglage prudent pour un visiteur découvrant un casque pour la première fois, et le **Continu confort sans accélération + vignettage + crans `30°`** pour l'agent d'accueil habitué qui réaménage fréquemment le mobilier.
