# La Pièce Réelle & Son Relevé Coté (`docs/PIECE.md`)

> **Livrable Jalon 1 (S1) & Jalon 2 (S2)** — Précision dans la scène : **$\pm 2\text{ cm}$** (`1 unité = 1,00 m`), vérifiée en direct dans la scène 3D par un **mètre virtuel de `1,00 m` gradué tous les `10 cm`**.

---

## 1. Identification de la pièce et usage
- **Lieu modélisé :** Hall d'accueil de service administratif / départemental sur le campus (ENSPY, Yaoundé), paramétré à l'échelle métrique exacte dans `assets/piece.cfg` et `assets/meubles.cfg`.
- **Note méthodologique sur les cotes :** Toutes les dimensions architecturales et positions mobilières ci-dessous sont exprimées en mètres (`1,00 unité = 1,00 m`) et chargées dynamiquement depuis `assets/piece.cfg` et `assets/meubles.cfg` sans constante magique compilée, ce qui garantit la correspondance au millimètre près entre ce relevé et la géométrie 3D rendue (et permet tout ajustement de contre-mesure au ruban sans recompilation).
- **Personne servie :** Un nouvel étudiant ou visiteur externe entrant pour la première fois dans le hall administratif pour accomplir ses démarches d'accueil.
- **Usage en une phrase :** *Permettre à un nouvel arrivant de repérer et rejoindre sans hésitation, guidé pas à pas à travers le mobilier réel ou réaménagé, le guichet d'accueil, le tableau d'affichage et le point d'eau du hall.*

---

## 2. Photos de référence et vérification d'échelle
> Conformément aux consignes du dépôt, aucune image lourde (`.png`, `.jpg`, `.mp4`) n'est commise dans l'historique Git ; les médias de référence relèvent uniquement des **Releases GitHub** (sans personne reconnaissable).

- **Vérification d'échelle dans la scène :** Un **mètre étalon virtuel jaune de `1,00 m × 0,03 m × 0,08 m`** portant **11 graduations tous les `10 cm`** (repères rouges à `0,00 m`, `0,50 m`, `1,00 m` et repères blancs aux décimètres intermédiaires) est posé au sol au centre du hall en `(x = +0,05 m, z = +0,15 m)` afin de vérifier visuellement l'échelle `1:1` de chaque meuble (assise des chaises à `0,45 m`, plateau de table à `0,74 m`, comptoir du guichet à `1,10 m`).
- **Espace réservé Release GitHub (photos du hall vide hors affluence) :** `https://github.com/neussi/PROJET-ANI-5089/releases` *(pré-release médias terrain à rattacher par l'équipe sans alourdir Git)*.

---

## 3. Plan coté (14 cotes architecturales et mobilières dans le repère de la scène)

Origine `(0, 0, 0)` au centre du sol du hall : axe `$+X$` vers l'Est (droite depuis l'entrée), axe `$+Y$` vertical vers le plafond, axe `$-Z$` vers le mur Nord face à l'entrée (l'entrée principale est sur le mur Sud à `$z = +3,80\text{ m}$`).

| N° | Élément coté (`piece.cfg` / `meubles.cfg`) | Dimension / Position exacte (m) | Précision / Rôle dans `VR-47` |
| :--- | :--- | :--- | :--- |
| 01 | Longueur intérieure du hall ($X$) | `10,40 m` (`x ∈ [-5,20 ; +5,20]`) | Mur Ouest à mur Est (`±0,01 m`) |
| 02 | Largeur intérieure du hall ($Z$) | `7,60 m` (`z ∈ [-3,80 ; +3,80]`) | Mur Nord à mur Sud (`±0,01 m`) |
| 03 | Hauteur sous plafond ($Y$) | `3,20 m` (`y ∈ [0,00 ; +3,20]`) | Dalle sol à plafond + 2 luminaires à `2,95 m` |
| 04 | Épaisseur des murs périphériques | `0,16 m` | Maçonnerie périphérique avec plinthes de `0,10 m` |
| 05 | Baie / porte d'entrée Sud | `L = 1,80 m × H = 2,20 m` centrée en `(0,00 ; +3,80)` | Point d'accès du visiteur (`z_départ = +3,20 m`) |
| 06 | Deux piliers porteurs symétriques | Section `0,40 × 0,40 × 3,20 m` en `(-2,20 ; +0,20)` et `(+2,20 ; +0,20)` | Obstacles fixes intégrés à la grille de navigation 2D |
| 07 | **Guichet d'accueil** — *Destination 1* | `2,20 × 0,75 × 1,10 m` centré en `(-3,20 ; -2,55)` | Comptoir principal Nord-Ouest + passe-documents |
| 08 | **Tableau d'affichage** — *Destination 2* | `1,80 × 0,14 × 1,75 m` centré en `(+2,80 ; -3,45)` (`yaw = 0°`) | Panneau mural Nord-Est avec affiches |
| 09 | **Point d'eau** — *Destination 3* | `0,58 × 0,58 × 1,32 m` centré en `(+4,25 ; +1,90)` (`yaw = -90°`) | Fontaine Sud-Est adossée au mur Est |
| 10 | **Chaise d'attente 1** (`chaise_1`, mobile) | `0,50 × 0,50 × 0,88 m` (assise `0,45 m`) en `(-1,45 ; +0,90)` | Bord droit à `x = -1,20 m` |
| 11 | **Chaise d'attente 2** (`chaise_2`, mobile) | `0,50 × 0,50 × 0,88 m` (assise `0,45 m`) en `(-0,25 ; +0,90)` | Bord gauche à `x = -0,50 m` |
| 12 | **Écartement libre entre `chaise_1` et `chaise_2`** | **`0,70 m`** (`x ∈ [-1,20 ; -0,50]`) | Calibre le pas de grille `0,15 m` (marge `0,22 m`) : le guide passe au milieu et contourne dès qu'on rapproche une chaise ! |
| 13 | **Table basse & Banc d'attente** (mobiles) | Table `1,20 × 0,70 × 0,74 m` en `(0,00 ; -0,95)` ; Banc `1,60 × 0,50 × 0,46 m` en `(+1,65 ; +0,65)` | Obstacles centraux déplaçables et orientables en direct |
| 14 | Hauteur d'œil de référence & Mètre étalon | Yeux à `1,68 m` ; mètre étalon `1,00 m` en `(+0,05 ; +0,15)` | Caméra stéréo `NKXR` (`near = 0,05 m`, IPD défaut `63,0 mm`) |

---

## 4. Liste des 8 objets / meubles chargés depuis `assets/meubles.cfg` ($\ge 5$ exigés)

| ID fichier | Type géométrique | Dimensions $L \times H \times P$ (m) | Mobile au rayon VR ? | Rôle dans le scénario |
| :--- | :--- | :--- | :--- | :--- |
| `guichet` | `guichet` | `2,20 × 1,10 × 0,75` | Oui | **Étape 1/3** du parcours guidé |
| `tableau` | `tableau` | `1,80 × 1,75 × 0,14` | Non (fixé au mur Nord) | **Étape 2/3** du parcours guidé |
| `point_eau` | `fontaine` | `0,58 × 1,32 × 0,58` | Oui | **Étape 3/3** du parcours guidé |
| `chaise_1` | `chaise` | `0,50 × 0,88 × 0,50` | Oui (saisie + rotation `±15°`) | Passage étroit `0,70 m` (côté gauche) |
| `chaise_2` | `chaise` | `0,50 × 0,88 × 0,50` | Oui (saisie + rotation `±15°`) | Passage étroit `0,70 m` (côté droit, test de fermeture dynamique) |
| `table_1` | `table` | `1,20 × 0,74 × 0,70` | Oui (saisie + rotation `±15°`) | Mobilier central réaménageable |
| `banc_1` | `banc` | `1,60 × 0,46 × 0,50` | Oui (saisie + rotation `±15°`) | Assise d'attente Est |
| `plante_1` | `plante` | `0,55 × 1,15 × 0,55` | Oui (saisie + rotation `±15°`) | Bac végétal d'angle Sud-Ouest |
