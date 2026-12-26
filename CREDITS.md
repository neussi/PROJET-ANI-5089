# Crédits & Déclaration des Sources (`CREDITS.md`)

> Conformément aux règles du cours, **tout ce que l'équipe n'a pas réalisé elle-même** (code tiers, modèles 3D, textures, sons, ou contenu produit avec l'aide d'un outil) est déclaré ici avec sa source exacte.

---

## 1. Kits & Outils du Cours

- **Nkentseu Engine & Jenga Build System (`v2.9.0`)** — modules `NKXR`, `NKRenderer`, `NKRHI`, `NKAudio`, `NKMedia`, `NKWindow`, `NKEvent`, `NKFileSystem`, `NKTime`, `NKLogger`, `NKMath`, `NKContainers`, `NKMemory`, `NKCore`, `NKPlatform` : fournis dans le cadre de l'UE `ANI-IA-5089` (auteur / enseignant : **TEUGUIA TADJUIDJE Rodolf Séderis — Rihen**).
- **Architecture de référence stéréo partagée (`rMain` 2D + `rEye[2]` offscreen)** : adaptée du patron canonique documenté dans `Applications/NKXRDemo` du kit Nkentseu.

## 2. Géométrie 3D & Matériaux

- **Aucun modèle `.obj`/`.fbx`/`.gltf` ni texture externe téléchargée :** toute l'architecture du hall (`10,40 × 7,60 × 3,20 m`), le mètre virtuel gradué de `1,00 m`, les 8 meubles paramétrés (`assets/meubles.cfg`), le personnage articulé du guide virtuel, le pupitre spatial 3D (avec sa police vectorielle par barres de `35–38 mm`) et les rubans de trajectoires au sol sont assemblés procéduralement par l'équipe à partir des primitives unitaires natives de `NKRenderer::NkMeshSystem` (`GetCube()`, `GetSphere()`).

## 3. Sons & Spatialisation 3D (`NKAudio`)

- **Aucun fichier audio externe (`.wav`, `.mp3`, `.ogg`) importé :** afin de respecter l'interdiction des binaires multimédias lourds dans Git et d'éviter tout problème de licence, les 6 signatures sonores spatialisées (accord de départ en La majeur, validation d'étape en Do majeur, appel d'attente du guide en quinte, clic de pose de meuble, accord final et balise harmonique modulée du guide avec occlusion à 3 rayons) ainsi que le clic court d'interface non spatialisé sont synthétisés au démarrage via `nkentseu::audio::AudioGenerator` (`GenerateChord`, `GenerateTone`, `ApplyEnvelope`, `ApplyLfo`) et spatialisés en 3D binaurale via `AudioEngine::GenerateSyntheticHrtf` (`src/interface/AudioSpatial.cpp`).

## 4. Assistance logicielle / IA

- **Antigravity (assistant IA de codage)** : utilisé comme outil d'assistance pour la mise en place du squelette documentaire, l'écriture, l'optimisation et le débogage des modules C++ sans STL sur l'API Nkentseu (`HallPiece`, `InteractionVR`, `GrilleNavigation`, `GuideVirtuel`, `AudioSpatial`, `main.cpp`, `ProjetVR47.jenga`), des scripts Python d'outillage (`scripts/creer_paquet_livraison.py`, `scripts/analyser_etude.py`), ainsi que l'automatisation des bancs de mesure exécutés réellement sur la machine de l'équipe. Tout le code et les mesures ont été compilés, vérifiés visuellement sur deux backends (`OpenGL` et `Software`) et validés sur le poste de développement.
- **Claude (assistant IA, Anthropic)** : utilisé par Armel Kevin en S3 pour expliquer le code de `GrilleNavigation::ReconstruireDepuisPiece` et pour rédiger avec lui `docs/NAVIGATION.md` et la décision S3-1 ; en S4 pour écrire avec lui `scripts/verifier_passage_chaises.py`, la partie 5 de `docs/NAVIGATION.md`, la décision S4-3 et la correction de `PointDansOBB2D` dans `src/interface/GrilleNavigation.cpp`. Les résultats du script ont été obtenus en l'exécutant sur les fichiers `assets/meubles.cfg` et `assets/moteur.cfg` du dépôt ; la vérification dans le simulateur reste à faire.
