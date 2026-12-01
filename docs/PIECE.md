# La Pièce Réelle & Son Relevé Coté (`docs/PIECE.md`)

> **Livrable Jalon 1 (S1)** — Précision exigée dans la scène : **$\pm 2\text{ cm}$**, vérifiée par un **mètre virtuel** posé dans la scène.

---

## 1. Identification de la pièce et usage
- **Lieu réel mesuré :** *(ex. Hall d'entrée du bâtiment X, ENSPY, Yaoundé)*
- **Date du relevé :** *(AAAA-MM-JJ)*
- **Personne servie :** *(ex. Un nouvel arrivant / étudiant / visiteur découvrant le bâtiment pour la première fois)*
- **Usage en une phrase :** *Permettre à un nouvel arrivant de repérer et rejoindre seul, guidé pas à pas à travers le mobilier réel ou réaménagé, le guichet, le tableau d'affichage et le point d'eau du hall.*

---

## 2. Photos de référence (prises par l'équipe)
> **Rappel :** Les photos originales (lourdes) sont déposées dans la **Release GitHub** (jamais dans l'historique Git). Aucune personne reconnaissable ne figure sur les photos.

- **Lien vers les photos (Release GitHub) :** *(à ajouter dès création de la pré-release S1)*
- Vue 1 : Entrée principale vers le hall
- Vue 2 : Zone du guichet
- Vue 3 : Zone du tableau d'affichage
- Vue 4 : Zone du point d'eau et mobilier (chaises / bancs)

---

## 3. Plan coté (au moins 10 cotes mesurées au mètre ruban)

| N° | Élément mesuré | Dimension / Position (m) | Précision / Remarque |
| :--- | :--- | :--- | :--- |
| 01 | Longueur totale du hall ($X$) | *à mesurer* | Mur à mur |
| 02 | Largeur totale du hall ($Z$) | *à mesurer* | Mur à mur |
| 03 | Hauteur sous plafond ($Y$) | *à mesurer* | Sol au plafond |
| 04 | Largeur & hauteur de la porte d'entrée | *à mesurer* | Point de départ du visiteur |
| 05 | Position & dimensions du **Guichet** (Destination 1) | *à mesurer* | $L \times l \times H$ + distance depuis l'origine |
| 06 | Position & dimensions du **Tableau d'affichage** (Destination 2) | *à mesurer* | $L \times l \times H$ + hauteur de pose |
| 07 | Position & dimensions du **Point d'eau** (Destination 3) | *à mesurer* | $L \times l \times H$ + distance depuis l'origine |
| 08 | Dimensions d'un **pilier** (ou mur intérieur) | *à mesurer* | Si présent dans le hall |
| 09 | Dimensions d'une **chaise / banc** (Meuble mobile 1) | *à mesurer* | $L \times l \times H$ |
| 10 | Écartement minimal mesuré entre deux chaises / meubles | *à mesurer* | Sert à calibrer le pas de la grille A\* |
| 11 | Dimensions d'une **table / comptoir annexe** (Meuble mobile 2) | *à mesurer* | $L \times l \times H$ |
| 12 | Hauteur d'œil de référence utilisée pour le simulateur | *1,65 m (ou valeur mesurée)* | Caméra par défaut |

---

## 4. Liste des $\ge 5$ objets / meubles chargés depuis fichiers
1. **Guichet d'accueil** (`guichet`)
2. **Tableau d'affichage** (`tableau`)
3. **Point d'eau** (`point_eau`)
4. **Banc / Chaise 1** (`chaise_1` — déplaçable)
5. **Banc / Chaise 2** (`chaise_2` — déplaçable)
6. **Table basse / Poteau** (`table_1` — déplaçable)
