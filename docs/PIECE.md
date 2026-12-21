# La Pièce Réelle & Son Relevé Coté (`docs/PIECE.md`)

> **Livrable Jalon 1 (S1) & Jalon 2 (S2)** — Précision dans la scène : **$\pm 2\text{ cm}$** (`1 unité = 1,00 m`), vérifiée en direct dans la scène 3D par un **mètre virtuel en équerre de `1,00 m` gradué tous les `10 cm`**.

---

## 1. Identification de la pièce et usage

- **Lieu modélisé :** Hall d'accueil de service administratif / départemental sur le campus (ENSPY, Yaoundé), paramétré à l'échelle métrique exacte dans `assets/piece.cfg` et `assets/meubles.cfg`.
- **Correspondance exacte données ↔ scène 3D :** Toutes les dimensions architecturales et positions mobilières ci-dessous sont exprimées en mètres (`1,00 unité = 1,00 m`) et chargées dynamiquement au démarrage depuis `assets/piece.cfg` et `assets/meubles.cfg` (ou `assets/meubles_sauvegarde.cfg` après réaménagement). Aucune cote n'est codée en dur dans le C++, ce qui garantit une correspondance au millimètre près entre ce relevé et la géométrie rendue.
- **Personne servie :** Un nouvel arrivant (nouvel étudiant ou visiteur externe) — ou l'agent chargé de l'accueil qui prépare l'agencement du hall — n'ayant jamais mis de casque de réalité virtuelle.
- **Usage en une phrase :** *Permettre à un nouvel arrivant de repérer et rejoindre seul, guidé pas à pas à travers le mobilier réel ou réaménagé, le guichet d'accueil, le tableau d'affichage et le point d'eau du hall.*

---

## 2. Photos de référence et vérification d'échelle

> Conformément aux règles du projet, aucun fichier image ou vidéo lourd (`.png`, `.jpg`, `.mp4`) n'est commité dans l'historique Git ; les photos du hall réel (prises hors affluence, sans aucune personne reconnaissable) sont hébergées exclusivement dans les **Releases GitHub** du dépôt.

- **Vérification d'échelle `1:1` dans la scène :** Un **mètre étalon virtuel en équerre** composé d'une règle horizontale au sol de **`1,00 m`** (`10` segments alternés jaunes et anthracite de `0,10 m × 0,04 m × 0,08 m`) et d'une pige verticale de **`1,00 m`** (`10` segments de `0,10 m`) est posé près du centre du hall autour de `(x = +0,05 m ; z = +0,15 m)` (`assets/piece.cfg`). Il permet de vérifier visuellement au centimètre près la hauteur d'assise des chaises (`0,44 m`, dossier `0,82 m`), la hauteur des bancs (`0,48 m`), de la table à brochures (`0,75 m`) et du comptoir du guichet (`1,10 m`).
- **Lien Release GitHub (photos de référence du hall vide) :** `https://github.com/neussi/PROJET-ANI-5089/releases` *(assets photo attachés à la Release sans alourdir l'historique Git)*.

---

## 3. Plan coté (14 cotes architecturales et mobilières dans le repère de la scène)

Origine `(0, 0, 0)` au centre du sol du hall : axe `$+X$` vers l'Est (droite en entrant), axe `$+Y$` vertical vers le plafond, axe `$-Z$` vers le mur Nord face à l'entrée (la baie d'entrée principale se situe sur le mur Sud à `$z = +3,80\text{ m}$`).

| N° | Élément coté (`assets/piece.cfg` & `assets/meubles.cfg`) | Dimension / Position exacte (m) | Précision / Rôle dans `VR-47` |
| :--- | :--- | :--- | :--- |
| 01 | Longueur intérieure du hall ($X$) | `10,40 m` (`x ∈ [-5,20 ; +5,20]`) | Mur Ouest à mur Est (`±0,01 m`) |
| 02 | Largeur intérieure du hall ($Z$) | `7,60 m` (`z ∈ [-3,80 ; +3,80]`) | Mur Nord à mur Sud (`±0,01 m`) |
| 03 | Hauteur sous plafond ($Y$) | `3,20 m` (`y ∈ [0,00 ; +3,20]`) | Dalle sol à plafond + 4 bandeaux lumineux à `3,18 m` |
| 04 | Épaisseur des murs périphériques | `0,16 m` | Maçonnerie périphérique + 3 baies vitrées sur le mur Ouest |
| 05 | Baie / porte d'entrée Sud | `L = 1,80 m × H = 2,20 m` centrée en `(0,00 ; +3,80)` | Accès visiteur (`départ visiteur = (0,00 ; +3,20)`, `guide = (-0,45 ; +1,60)`) |
| 06 | Deux piliers porteurs symétriques | Section `0,40 × 0,40 × 3,20 m` en `(-2,20 ; +0,20)` et `(+2,20 ; +0,20)` | Obstacles fixes intégrés à la grille 2D et à l'occlusion sonore |
| 07 | **Guichet d'accueil** (`guichet`) — *Destination 1* | `1,60 × 1,10 × 0,72 m` centré en `(-3,10 ; -2,55)` (`yaw = 0°`) | Comptoir Nord-Ouest avec plateau débordant et bandeau d'accueil |
| 08 | **Tableau d'affichage** (`tableau`) — *Destination 2* | `1,40 × 1,78 × 0,18 m` centré en `(+3,25 ; -2,75)` (`yaw = -20°`) | Panneau Nord-Est sur montants métalliques avec affiches |
| 09 | **Point d'eau** (`point_eau`) — *Destination 3* | `0,52 × 1,18 × 0,52 m` centré en `(+4,10 ; +2,35)` (`yaw = -90°`) | Fontaine Sud-Est (colonne + bonbonne bleue) |
| 10 | **Chaise d'attente 1** (`chaise_1`, mobile) | `0,50 × 0,82 × 0,50 m` (assise `0,44 m`) en `(-1,45 ; -0,35)` (`yaw = +12°`) | Chaise gauche du couloir central |
| 11 | **Chaise d'attente 2** (`chaise_2`, mobile) | `0,50 × 0,82 × 0,50 m` (assise `0,44 m`) en `(-0,25 ; -0,35)` (`yaw = -10°`) | Chaise droite du couloir central (déplacée en Essai 2 / touche `F6`) |
| 12 | **Écartement entre `chaise_1` et `chaise_2`** | **`0,70 m`** en `OBB` (`1,20 m` centre-à-centre − `0,50 m` ; `0,61 m` en `AABB`) | Passage critique `VR-47` : ouvert à `0,70 m` (`couloir net 0,26 m` après dilatation `2 × 0,22 m`), fermé sous `0,44 m` → contournement A\* immédiat |
| 13 | **Bancs d'attente (`banc_1`, `banc_2`) & Table (`table_brochures`)** | Bancs `1,80 × 0,48 × 0,46 m` en `(-3,35 ; +1,15, 90°)` et `(+0,85 ; -1,25, 0°)` ; Table `1,10 × 0,75 × 0,66 m` en `(+1,25 ; +1,35, 0°)` | Mobilier d'accueil saisissable, orientable (`±15°`) et sauvegardable |
| 14 | Hauteur d'œil, Pupitre spatial 3D & Mètre étalon | Yeux à `1,68 m` ; pupitre spatial en `(+0,66 ; +1,22, -17,2°)` ; mètre `1,00 m` en `(+0,05 ; +0,15)` | Caméra stéréo `NKXR` (`near = 0,05 m`, IPD réglable `54..74 mm`, défaut `63,0 mm`) |

---

## 4. Catalogue des 8 meubles chargés depuis `assets/meubles.cfg` ($\ge 5$ exigés)

| ID fichier | Type géométrique | Dimensions $L \times H \times P$ (m) | Pose initiale $(x ; z ; \text{yaw})$ | Mobile au rayon VR ? | Rôle dans `VR-47` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `guichet` | `comptoir` | `1,60 × 1,10 × 0,72` | `(-3,10 ; -2,55 ; 0°)` | Oui (`F5`/`F9`) | **Étape 1/3** (*Guichet d'accueil*) |
| `tableau` | `panneau` | `1,40 × 1,78 × 0,18` | `(+3,25 ; -2,75 ; -20°)` | Oui (`F5`/`F9`) | **Étape 2/3** (*Tableau d'affichage*) |
| `point_eau` | `fontaine` | `0,52 × 1,18 × 0,52` | `(+4,10 ; +2,35 ; -90°)` | Oui (`F5`/`F9`) | **Étape 3/3** (*Point d'eau*) |
| `chaise_1` | `chaise` | `0,50 × 0,82 × 0,50` | `(-1,45 ; -0,35 ; +12°)` | Oui (saisie + rotation `±15°`) | Passage étroit `0,70 m` (côté gauche) |
| `chaise_2` | `chaise` | `0,50 × 0,82 × 0,50` | `(-0,25 ; -0,35 ; -10°)` | Oui (saisie + rotation `±15°`) | Passage étroit `0,70 m` (côté droit, perturbation `F6`) |
| `banc_1` | `banc` | `1,80 × 0,48 × 0,46` | `(-3,35 ; +1,15 ; +90°)` | Oui (saisie + rotation `±15°`) | Assise d'attente Ouest |
| `banc_2` | `banc` | `1,80 × 0,48 × 0,46` | `(+0,85 ; -1,25 ; 0°)` | Oui (saisie + rotation `±15°`) | Assise centrale Nord-Est |
| `table_brochures` | `table` | `1,10 × 0,75 × 0,66` | `(+1,25 ; +1,35 ; 0°)` | Oui (saisie + rotation `±15°`) | Table de documentation Sud-Est |
