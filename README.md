# PROJET-ANI-5089 — VR-47 : Le guide virtuel qui trouve son chemin

## Le but (en trois lignes)
Rebâtir en réalité virtuelle à l'échelle 1:1 un hall d'accueil coté au centimètre près (vérifié dans la scène par un mètre virtuel en équerre de `1,00 m` gradué tous les `10 cm`), afin d'y guider un nouvel arrivant vers trois destinations clés (**1. Guichet d'accueil**, **2. Tableau d'affichage**, **3. Point d'eau**).  
Un guide virtuel calcule son itinéraire en temps réel (`0,098 ms`) sur une grille de navigation dynamique 2D (`0,15 m`, collision orientée `OBB` par *splatting* localisé + A\* 8-connexe + lissage par visibilité) dès qu'un meuble est déplacé, s'arrête et se retourne vers le visiteur s'il s'éloigne (`> 2,60 m`), puis trace les deux parcours comparés au sol.  
Le projet compare également deux modes de déplacement VR confortables (**Mode A : Continu confort sans accélération + vignettage** vs **Mode B : Téléportation au rayon + fondu court**) selon le protocole expérimental `ANI-IA-5089`.

## Équipe (`ANI-IA-5089`)
- **NEUSSI NJIETCHEU PATRICE EUGENE** — Matricule `24P820` ([journal/24P820.md](journal/24P820.md))
- **GOUFAN A ETONG ARMEL KEVIN** — Matricule `22P015` ([journal/22P015.md](journal/22P015.md))

## Versions des kits Nkentseu / Jenga
- **Jenga :** `v2.9.0` (système de build Python C++17 multi-plateforme, Linux & Windows)
- **NKXR :** `v1.0` (simulateur stéréoscopique bureau + cycle de vie OpenXR, actions typées & haptique)
- **NKRenderer :** `v5.0` (graphe de rendu 3D PBR, ombres directionnelles auto-ajustées, cibles hors-écran par œil, overlay 2D)
- **NKRHI :** `v1.0` (deux backends fonctionnels par simple changement de donnée : `OpenGL 4.6` et `Software` CPU multi-thread SSE)
- **NKAudio :** `v2.0.0` (moteur audio temps réel 48 kHz, synthèse harmonique procédurale sans binaire lourd, spatialisation 3D HRTF synthétique et occlusion géométrique à 3 rayons)
- **Fondation Nkentseu (zéro STL) :** `NkVector`, `NkString`, `NkFile`, `NkPath`, `NkChrono`, `NkLog`, `NKMath`

## Construire
Le kit `Nkentseu` n'est jamais copié dans ce dépôt. Placez le dossier `Nkentseu` à côté de `PROJET-ANI-5089` (ou exportez `NKENTSEU_ROOT=/chemin/vers/Nkentseu`), puis lancez Jenga :

```bash
export NKENTSEU_ROOT=/chemin/vers/Nkentseu
# Build Linux Release
PYTHONPATH=/chemin/vers/Jenga python3 -m Jenga build --config Release

# Build Windows Release (sur poste Windows disposant de Build/Lib/Release-Windows)
PYTHONPATH=/chemin/vers/Jenga python3 -m Jenga build --platform windows --config Release
```

## Lancer (dans le simulateur `NKXR`, sans casque)
Depuis la racine du dépôt `PROJET-ANI-5089` :

```bash
# Backend 1 (par défaut dans assets/moteur.cfg : backend = opengl)
./Build/Bin/Release-Linux/ProjetVR47/ProjetVR47

# Basculer vers le Backend 2 (Software CPU NKRHI) par simple changement de donnée :
#   Option A : remplacer "backend = opengl" par "backend = software" dans assets/moteur.cfg
#   Option B : variable d'environnement à l'exécution :
VR47_BACKEND=software ./Build/Bin/Release-Linux/ProjetVR47/ProjetVR47
```

## Générer le paquet livrable autonome (`Release v1.0`, hors Git)
```bash
# Crée dist/ProjetVR47-v1.0-Linux-x64.zip ou dist/ProjetVR47-v1.0-Windows-x64.zip (~11 Mo, ignoré par Git)
python3 scripts/creer_paquet_livraison.py --platform linux
python3 scripts/creer_paquet_livraison.py --platform windows
```

## Commandes dans le simulateur
| Commande | Action |
| :--- | :--- |
| **Souris** | Orienter la tête (suivi 6DoF simulé, deux yeux séparés par l'IPD) |
| **Flèches** (ou `ZQSD`/`WASD`) | Se déplacer (en **Mode A : Continu confort** avec vignettage périphérique) |
| **Pupitre spatial 3D (`ClicG`)** | Viser au rayon `AIM_POSE` les grands boutons 3D **`LANCER`/`DEPART`** ou **`CONTINU`/`SAUT`** (vibration haptique + clic UI non spatialisé) |
| **`Tab`** ou **`M`** | Basculer entre **Mode A (Continu confort)** et **Mode B (Téléportation au rayon)** |
| **Clic gauche** (`Select`) | Saisir / déplacer / poser un meuble mobile visé (recalcul `OBB` + A\* immédiat), cliquer le pupitre 3D, ou se téléporter en Mode B |
| **`T`** | Se téléporter immédiatement vers l'anneau cible vert au sol (Mode B) |
| **`Q` / `E`** | Tourner le meuble saisi de `±15°` (ou rotation confort par crans de `30°` hors saisie) |
| **`G`** | Démarrer / relancer la visite guidée chronométrée vers les **3 destinations** |
| **`H`** | Afficher / masquer les **2 tracés comparés au sol** (cyan = guide A\* lissé, orange = visiteur) |
| **`N`** | Afficher / masquer le diagnostic 3D des cellules occupées de la grille 2D (`70 × 51`) |
| **`O` / `K`** | Basculer en direct **Collision `OBB` vs `AABB`** (`O`) et **Optimisation S4 *Splatting* vs Naïf** (`K`) |
| **`U` / `F6`** | Sélectionner le participant d'étude **`P01`..`P06`** (`U`) / Appliquer la perturbation standardisée des chaises (`F6`) |
| **`F3` / `F4`** (ou `-` / `=`) | Régler l'**IPD** en direct (`±0,5 mm`, plage `54,0` à `74,0 mm`) |
| **`P` / `F2` / `I`** | Prédiction de pose XR `ON`/`OFF` (`P`) / **Stéréo 2 yeux vs Mono 1 œil** (`F2`) / **Lots instanciés `HallPiece` `ON`/`OFF`** (`I`, `81 → 44` ordres/œil) |
| **`F7` / `F8`** | Diminuer / augmenter en direct l'**échelle de résolution VR par œil** (`echelle_rendu` : `0.70` / `0.85` / `1.00`, recréation propre des cibles hors-écran et swapchains) |
| **`F5` / `F9` / `Retour arrière`** | Sauvegarder l'arrangement (`assets/meubles_sauvegarde.cfg`, rechargé auto au démarrage) / Recharger / Réinitialiser |
| **`F1` / `F10` / `Échap`** | Afficher/masquer le HUD / Libérer la souris / Quitter proprement (`RequestExit -> End`) |

## Architecture du dépôt
- `ProjetVR47.jenga` : script de construction Jenga (C++17, Linux & Windows, liaison ordonnée sans copie du kit).
- `assets/moteur.cfg`, `assets/piece.cfg`, `assets/meubles.cfg` : paramètres moteur/backend, cotes 1:1 du hall et catalogue des 8 meubles.
- `src/piece/` : chargement/sauvegarde `.cfg`, géométrie 1:1 du hall, mètre virtuel `1,00 m` gradué tous les `10 cm`, raycast AABB, collisions et segments d'occlusion acoustique.
- `src/interaction/` : session `NKXR`, caméras asymétriques par œil, IPD réglable, prédiction `ON/OFF`, 2 modes de locomotion confort et saisie/pose des meubles.
- `src/interface/` : grille 2D dynamique (`0,15 m`, `OBB` + *splatting* localisé), A\* 8-connexe sur tas binaire `NkVector` + lissage par visibilité, automate du guide virtuel, pupitre spatial 3D interactif (`35–38 mm`), tracés au sol, export CSV et audio 3D HRTF à occlusion 3 rayons (`NKAudio`).
- `scripts/` : `creer_paquet_livraison.py` (archive autonome `v1.0` hors Git) et `analyser_etude.py` (agrégation statistique des passations `ANI-IA-5089`).
- `docs/` : [PIECE.md](docs/PIECE.md), [NAVIGATION.md](docs/NAVIGATION.md), [PROTOCOLE_ETUDE.md](docs/PROTOCOLE_ETUDE.md), [ETUDE.md](docs/ETUDE.md), [ESSAI.md](docs/ESSAI.md).
- `RAPPORT.md`, `DECISIONS.md`, `MESURES.md`, `CREDITS.md`, `EQUIPE.md`, `journal/` : rapport technique 6 pages, décisions S1–S6, mesures réelles, crédits et journaux individuels.

## Vidéo de démonstration & Médias (Release GitHub `v1.0`)
- **Releases GitHub (paquet exécutable, photos du hall vide et vidéo 3–5 min) :** `https://github.com/neussi/PROJET-ANI-5089/releases` *(aucun binaire `.mp4`, `.png`, `.jpg` ou `.zip` dans l'historique Git)*.
