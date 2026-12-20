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
- **Raison :** Entre deux chaises espacées de `0,70 m`, la dilatation `2 × 0,22 m = 0,44 m` laisse un couloir navigable exact de `0,26 m` que le pas `0,15 m` résout proprement ; dès qu'on rapproche une chaise sous `0,44 m`, le passage se ferme et A\* contourne immédiatement. Sur `3 570` cellules, reconstruction + A\* + lissage prennent au total moins de `0,4 ms` (bien en dessous du budget trame VR de `11,1 ms`), tout en réduisant un chemin brut de `33` cellules à `3` segments rectilignes naturels.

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

---

## Semaines 3 à 6 (aperçu des chantiers engagés et à consolider)
- **Semaine 3 (S3 : 14 déc. – 20 déc. 2026) :** Affinage du comportement social du guide (seuils d'hystérésis attente `2,60 m` / reprise `1,80 m` déjà opérationnels) et premières passations pilotes du protocole `ANI-IA-5089`.
- **Semaine 4 (S4 : 21 déc. – 27 déc. 2026) :** Comparaison croisée Machine 1 (Patrice) / Machine 2 (Armel) sur les deux backends et analyse fine de l'instanciation GPU (`NK_INSTANCING_GPU_1DRAW=1`).
- **Semaine 5 (S5 : 28 déc. – 03 janv. 2027) :** Clôture des $\ge 6$ passations contre-balancées dans `docs/data/` et test d'installation par un pair externe à partir du seul `README.md`.
- **Semaine 6 (S6 : 04 janv. – 10 janv. 2027) :** Essai par un nouvel arrivant réel (la personne servie), gel du code et dépôt de la vidéo de démonstration dans la Release GitHub `v1.0`.
