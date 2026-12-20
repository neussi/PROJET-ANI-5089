# Équipe & Répartition des Modules (`EQUIPE.md`)

> Document arrêté en **Semaine 1 (S1)** — Projet `VR-47` (`ANI-IA-5089`).

## Membres
1. **NEUSSI NJIETCHEU PATRICE EUGENE** — Matricule `24P820` ([journal/24P820.md](journal/24P820.md))
2. **GOUFAN A ETONG ARMEL KEVIN** — Matricule `22P015` ([journal/22P015.md](journal/22P015.md))

---

## Responsabilité par module

| Module / Livrable | Responsable principal | Périmètre technique exact |
| :--- | :--- | :--- |
| **`src/piece/`** | **Patrice Eugene** | Plan coté et modélisation de la pièce réelle ($\pm 2\text{ cm}$), mètre virtuel de vérification, chargement des $\ge 5$ meubles depuis fichiers, sauvegarde et rechargement de l'arrangement de la pièce. |
| **`src/interaction/`** | **Patrice Eugene** | Tête et deux yeux dans le simulateur `NKXR` (IPD réglable, projection propre à chaque œil), prédiction de pose ON/OFF, validation d'image, commutation entre les 2 backends `NKRHI`, saisie/pose des meubles, et les 2 modes de déplacement. |
| **`src/interface/`** | **Armel Kevin** | Grille de navigation 2D dynamique (recalculée quand un meuble bouge), algorithme **A\*** + lissage de chemin, logique du guide virtuel (attend, se retourne, repart), panneau lisible dans l'espace, son spatialisé (`NKAudio`), tracé au sol des deux chemins et chronométrage. |
| **`docs/PIECE.md`** | **Patrice & Armel** | Relevé au mètre ($\ge 10$ cotes) et photos sur le terrain, rédaction et mise au propre du plan coté. |
| **`docs/PROTOCOLE_ETUDE.md` & `docs/ETUDE.md`** | **Armel Kevin** *(avec Patrice pour les passations)* | Protocole expérimental S2, collecte des données brutes (`docs/data/`) sur $\ge 5$ participants en S5, analyse statistique (4 pages). |
| **`docs/ESSAI.md` & `RAPPORT.md`** | **Patrice & Armel** | Essai final avec la personne servie, synthèse des mesures (`MESURES.md`), rédaction de sa part respective dans `RAPPORT.md` (6 pages) et vidéo finale. |
