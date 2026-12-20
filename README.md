# PROJET-ANI-5089 — VR-47 : Le guide virtuel qui trouve son chemin

## Le but (en trois lignes)
Rebâtir en réalité virtuelle à l'échelle 1:1 un hall d'accueil coté au centimètre près (vérifié dans la scène par un mètre virtuel gradué de `1,00 m`), afin d'y guider un nouvel arrivant vers trois destinations clés (**1. Guichet d'accueil**, **2. Tableau d'affichage**, **3. Point d'eau**).  
Un guide virtuel calcule son itinéraire en temps réel sur une grille de navigation dynamique 2D (`0,15 m`, A\* 8-connexe + lissage par visibilité directe) dès qu'un meuble est déplacé, s'arrête et s'oriente vers le visiteur s'il s'éloigne, puis affiche les deux tracés comparés au sol.  
Le projet compare également deux modes de déplacement VR confortables (**Mode A : Continu confort sans accélération + vignettage** vs **Mode B : Téléportation au rayon + fondu court**) selon le protocole expérimental `ANI-IA-5089`.

## Équipe (`ANI-IA-5089`)
- **NEUSSI NJIETCHEU PATRICE EUGENE** — Matricule `24P820` ([journal/24P820.md](journal/24P820.md))
- **GOUFAN A ETONG ARMEL KEVIN** — Matricule `22P015` ([journal/22P015.md](journal/22P015.md))

## Versions des kits Nkentseu / Jenga
- **Jenga :** `v2.9.0` (système de build Python C++17 multi-plateforme)
- **NKXR :** `v1.0` (simulateur stéréoscopique bureau + cycle de vie OpenXR)
- **NKRenderer :** `v5.0` (graphe de rendu 3D PBR, ombres directionnelles auto-ajustées, cibles hors-écran par œil, overlay 2D)
- **NKRHI :** `v1.0` (deux backends fonctionnels sans modifier le code : `OpenGL 4.6` et `Software` CPU multi-thread SSE)
- **NKAudio :** `v2.0.0` (moteur audio temps réel 48 kHz, synthèse harmonique procédurale sans binaire lourd et spatialisation 3D HRTF synthétique)
- **Fondation Nkentseu (zéro STL) :** `NkVector`, `NkString`, `NkFile`, `NkPath`, `NkChrono`, `NkLog`, `NKMath`

## Construire
Le kit `Nkentseu` n'est jamais copié dans ce dépôt. Placez le dossier `Nkentseu` à côté de `PROJET-ANI-5089` (ou exportez `NKENTSEU_ROOT=/chemin/vers/Nkentseu`), puis lancez Jenga :

```bash
export NKENTSEU_ROOT=/chemin/vers/Nkentseu
PYTHONPATH=/chemin/vers/Jenga python3 -m Jenga build --config Release
```

## Lancer (dans le simulateur `NKXR`, sans casque)
Depuis la racine du dépôt `PROJET-ANI-5089` :

```bash
# Backend 1 (par défaut dans assets/moteur.cfg : backend = opengl)
./Build/Bin/Release-Linux/ProjetVR47/ProjetVR47

# Basculer vers le Backend 2 (Software CPU NKRHI) sans toucher au code C++ :
#   Option A : remplacer "backend = opengl" par "backend = software" dans assets/moteur.cfg
#   Option B : variable d'environnement à l'exécution :
VR47_BACKEND=software ./Build/Bin/Release-Linux/ProjetVR47/ProjetVR47
```

## Commandes dans le simulateur
| Commande | Action |
| :--- | :--- |
| **Souris** | Orienter la tête (suivi 6DoF simulé, deux yeux séparés par l'IPD) |
| **Flèches** (ou `ZQSD`/`WASD`) | Se déplacer (en **Mode A : Continu confort** avec vignettage périphérique) |
| **`Tab`** ou **`M`** | Basculer entre **Mode A (Continu confort)** et **Mode B (Téléportation au rayon)** |
| **Clic gauche** (`Select`) | Saisir / déplacer / poser un meuble mobile visé (recalcul A\* immédiat), ou se téléporter au sol en Mode B |
| **`T`** | Se téléporter immédiatement vers l'anneau cible vert au sol (Mode B) |
| **`Q` / `E`** | Tourner le meuble saisi de `±15°` (ou rotation confort par crans de `30°` hors saisie) |
| **`G`** | Démarrer / relancer la visite guidée chronométrée vers les **3 destinations** |
| **`H`** | Afficher / masquer les **2 tracés comparés au sol** (cyan = guide A\* lissé, orange = visiteur) |
| **`N`** | Afficher / masquer le diagnostic 3D des cellules occupées de la grille 2D (`70 × 51`) |
| **`F3` / `F4`** (ou `-` / `=`) | Régler l'**IPD** en direct (`±0,5 mm`, plage `54,0` à `74,0 mm`) |
| **`P`** | Activer / désactiver la **prédiction de pose XR** (avec remise à zéro du compteur de cadence) |
| **`F2`** | Basculer **Stéréo (2 yeux)** / **Mono (1 œil)** |
| **`I`** | Basculer **Instanciation meubles ON / OFF** |
| **`F5` / `F9` / `Retour arrière`** | Sauvegarder l'arrangement (`assets/meubles_sauvegarde.cfg`) / Recharger / Réinitialiser |
| **`F1` / `F10` / `Échap`** | Afficher/masquer le HUD / Libérer la souris / Quitter proprement (`RequestExit -> End`) |

## Architecture des fichiers
- `ProjetVR47.jenga` : script de construction Jenga (C++17, Linux & Windows, liaison ordonnée sans copie du kit).
- `assets/moteur.cfg`, `assets/piece.cfg`, `assets/meubles.cfg` : paramètres moteur/backend, cotes 1:1 du hall et catalogue des 8 meubles.
- `src/piece/` : chargement/sauvegarde `.cfg`, géométrie 1:1 du hall, mètre virtuel `1,00 m` gradué tous les `10 cm`, raycast AABB et collisions.
- `src/interaction/` : session `NKXR`, caméras asymétriques par œil, IPD réglable, prédiction ON/OFF, 2 modes de locomotion confort et saisie/pose des meubles.
- `src/interface/` : grille 2D dynamique (`0,15 m`), A\* 8-connexe sur tas binaire `NkVector` + lissage par visibilité, automate du guide virtuel, panneau spatial 3D, tracés au sol, export CSV et audio 3D HRTF (`NKAudio`).
- `docs/PIECE.md` & `docs/PROTOCOLE_ETUDE.md` : relevé coté du hall et protocole expérimental `ANI-IA-5089`.
- `DECISIONS.md`, `MESURES.md`, `CREDITS.md`, `journal/24P820.md` : décisions hebdomadaires, cahier des mesures réelles, crédits et journal individuel.

## Vidéo de démonstration (3 à 5 minutes)
- **Lien vidéo :** *(à déposer en S6 dans la Release GitHub `v1.0` — jamais de `.mp4`/`.png` dans l'historique Git)*
