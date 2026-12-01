# Roadmap Pas-à-Pas — Projet VR-47 (30 nov. 2026 – 10 janv. 2027)

> **Règle d'or hebdomadaire :** La semaine ferme le **dimanche à 23 h 59** (heure de Douala).  
> **Objectif de sécurité :** Tout doit être poussé sur GitHub au plus tard **samedi à 20 h 00** (avec `git config user.email` vérifié).  
> Chaque semaine, **les deux membres** poussent du code/doc utile ($\ge 10$ lignes) + `DECISIONS.md` + `journal/<matricule>.md`.

---

## Jalon 1 (S1) : 30 nov. – 06 déc. 2026 — *Fondations, Mesures Réelles & Boucle Stéréo*

**Livrables exigés en S1 :** `PIECE.md` ($\ge 10$ cotes, photos, personne servie), `EQUIPE.md`, pièce vide aux cotes ($\pm 2\text{ cm}$) + mètre virtuel, tête & 2 yeux (IPD réglable, projection par œil), temps d'image mesuré par **chaque membre** sur sa machine (prédiction de pose active vs inactive).

- **Mardi 1er déc. (Aujourd'hui) :**
  - [x] Choisir `VR-47` sur le portail (avant mercredi 2 déc. 12 h).
  - [ ] Créer le dépôt GitHub public unique, le déclarer sur le portail et valider les adresses email de commit.
  - [ ] Choisir le hall réel (ex. hall d'un bâtiment ENSPY) et planifier le créneau de mesure.
- **Mercredi 2 déc. :**
  - [ ] **Terrain (Patrice + Armel) :** Aller dans le hall avec un mètre ruban et un téléphone. Relever **au moins 12 cotes** (longueur, largeur, hauteur, portes, piliers, position du guichet, du tableau d'affichage, du point d'eau, dimensions des chaises/bancs). Prendre des photos propres (sans visages).
  - [ ] **Patrice :** Initialiser le repo (`README.md`, `CREDITS.md`, `EQUIPE.md`, structure `src/`).
- **Jeudi 3 déc. :**
  - [ ] **Patrice :** Rédiger `docs/PIECE.md` (plan coté, personne servie, usage en 1 phrase) ; uploader les photos dans une pré-release GitHub (pas dans Git).
  - [ ] **Armel :** Configurer le projet Jenga/Nkentseu (`NKXR`, `NKRenderer`, `NKRHI`) et vérifier que le simulateur compile et lance sur les deux machines.
- **Vendredi 4 déc. :**
  - [ ] **Patrice (`src/piece/`) :** Construire la géométrie de la pièce vide aux cotes exactes + placer un **mètre virtuel** de $1\text{ m}$ (ou règle graduée) dans la scène pour prouver l'échelle 1:1.
  - [ ] **Armel (`src/interaction/`) :** Implémenter la tête et les deux yeux dans le simulateur (IPD réglable au clavier/UI, matrices de projection propres à chaque œil) + bascule prédiction de pose ON/OFF.
- **Samedi 5 déc. (Clôture S1) :**
  - [ ] **Patrice & Armel :** Mesurer chacun le temps d'image (frame time moyen, min, p99) sur sa propre machine avec prédiction de pose ON puis OFF, et consigner dans `MESURES.md` (machine, CPU/GPU, OS, méthode, date).
  - [ ] Ajouter 1 décision dans `DECISIONS.md` (choix du hall et des 2 modes de déplacement).
  - [ ] Compléter `journal/<matricule>.md` (Semaine 1) chacun de son côté et `git push` avant 20 h.

---

## Jalon 2 (S2) : 07 déc. – 13 déc. 2026 — *Meubles, Déplacements, Grille A\* & Protocole*

**Livrables exigés en S2 :** $\ge 5$ objets chargés depuis fichiers, saisis et posés ; le(s) déplacement(s) ; **(`ANI-IA-5089`)** protocole de l'étude commité avant toute passation.

- **Lundi 7 – Mardi 8 déc. :**
  - [ ] **Patrice (`src/piece/`) :** Définir un format de fichier simple (ex. JSON/CSV/TXT) décrivant les $\ge 5$ meubles (chaises, bancs, table/guichet, tableau, fontaine) avec dimensions réelles et position initiale, et les charger dans la scène.
  - [ ] **Armel (`src/interface/`) :** Coder la grille d'occupation 2D (pas de $0{,}15\text{ m}$ ou $0{,}20\text{ m}$) à partir du plan coté et des boîtes englobantes des meubles (avec marge/rayon de sécurité).
- **Mercredi 9 – Jeudi 10 déc. :**
  - [ ] **Patrice (`src/interaction/`) :** Implémenter la saisie/pose/déplacement des meubles dans la pièce + les **2 modes de déplacement** du joueur (Mode A : continu ; Mode B : téléportation par pointage).
  - [ ] **Armel (`src/interface/`) :** Implémenter **A\*** + **lissage de trajectoire** (string pulling) et tester sur des scénarios unitaires (passage entre deux chaises).
- **Vendredi 11 déc. :**
  - [ ] **Armel + Patrice :** Rédiger et commiter `docs/PROTOCOLE_ETUDE.md` (hypothèses, variables, tâches, ordre contre-balancé des 2 modes, questionnaire confort, consentement).
- **Samedi 12 déc. (Clôture S2) :**
  - [ ] Test d'intégration : déplacer un meuble, vérifier la mise à jour de la grille, tester les 2 modes de déplacement.
  - [ ] Mettre à jour `DECISIONS.md` (résolution de grille choisie), `MESURES.md`, `CREDITS.md` et `journal/<matricule>.md` chacun → `git push` avant 20 h.

---

## Jalon 3 (S3) : 14 déc. – 20 déc. 2026 — *Guide Virtuel, Panneau Spatial & Son Placé*

**Livrables exigés en S3 :** Panneau lisible dans l'espace, son spatialisé (`NKAudio`) placé dans la pièce, et cœur fonctionnel de `VR-47` (guide complet + tracé au sol).

- **Lundi 14 – Mardi 15 déc. :**
  - [ ] **Armel (`src/interface/`) :** Implémenter la machine à états du guide virtuel (`GUIDAGE`, `ATTENTE_JOUEUR`, `RETOURNE_VERS_JOUEUR`, `ARRIVE`) et le guidage séquentiel vers les 3 points (guichet → tableau → point d'eau).
  - [ ] **Patrice (`src/interface/`) :** Créer le **panneau lisible dans l'espace** (affiche la destination courante, les instructions, le chrono et le mode de déplacement actif).
- **Mercredi 16 – Jeudi 17 déc. :**
  - [ ] **Patrice (`src/interface/`) :** Intégrer **`NKAudio`** : placer une source sonore spatialisée sur le guide ou la destination active (signal doux à chaque étape atteinte / appel quand le guide attend).
  - [ ] **Armel (`src/interface/`) :** Brancher le recalcul automatique de la grille + A\* dès qu'un meuble bouge, et implémenter l'enregistrement + le **tracé au sol** des deux chemins (guide vs joueur) en fin de parcours.
- **Vendredi 18 – Samedi 19 déc. (Clôture S3) :**
  - [ ] Répétition complète d'une passation chronométrée de bout en bout (trouver les 3 points en suivant le guide, bouger une chaise pour vérifier le contournement).
  - [ ] Mettre à jour `DECISIONS.md`, `MESURES.md` (latence de recalcul A\*), `CREDITS.md` et `journal/<matricule>.md` chacun → `git push` avant 20 h.

---

## Jalon 4 (S4) : 21 déc. – 27 déc. 2026 *(Jalon léger)* — *Stéréo, Optimisation & 2 Backends*

**Livrables exigés en S4 :** Coût de la stéréo mesuré, 1 optimisation mesurée avant/après, validation d'image sans erreur, même application fonctionnant sur **2 backends** par simple changement de donnée.

- **Lundi 21 – Mercredi 23 déc. :**
  - [ ] **Patrice :** Vérifier la soumission d'image sans erreur de validation `NKXR` + configurer la bascule entre **2 backends `NKRHI`** (ex. Vulkan / OpenGL ou DirectX selon plateforme) via un simple fichier de config/argument de donnée.
  - [ ] **Armel :** Mesurer le **coût exact de la stéréo** (mono vs stéréo deux yeux, en ms/frame) sur les deux machines.
- **Jeudi 24 – Samedi 26 déc. (Clôture S4) :**
  - [ ] **Patrice & Armel :** Appliquer **une optimisation concrète** et mesurable (ex. frustum culling / instancing des meubles, ou mise en cache/optimisation de la grille A\* par dirty-rect), puis mesurer **avant vs après** dans `MESURES.md`.
  - [ ] Mettre à jour `DECISIONS.md`, `journal/<matricule>.md` chacun → `git push` samedi soir.

---

## Jalon 5 (S5) : 28 déc. 2026 – 03 janv. 2027 *(Jalon léger)* — *Persistance & Passations Étude*

**Livrables exigés en S5 :** La pièce se garde et se recharge ; **(`ANI-IA-5089`)** passation des $\ge 5$ personnes et données brutes commitées.

- **Lundi 28 – Mercredi 30 déc. :**
  - [ ] **Patrice (`src/piece/`) :** Implémenter la sauvegarde et le rechargement complet de l'arrangement des meubles dans le fichier de scène (et tester : déplacer des meubles → sauvegarder → relancer l'app → vérifier que tout est à la nouvelle place et que la grille A\* s'adapte).
  - [ ] **Armel :** Vérifier l'export automatique des logs de passation en CSV/JSON dans `docs/data/`.
- **Jeudi 31 déc. – Samedi 2 janv. (Clôture S5) :**
  - [ ] **Patrice & Armel :** Faire passer l'expérience à **au moins 5 personnes** (idéalement 6) selon le protocole `docs/PROTOCOLE_ETUDE.md` (chacune teste les 2 modes de déplacement).
  - [ ] Commiter les fichiers de résultats bruts dans `docs/data/` (sans anonymat rompu), mettre à jour `MESURES.md`, `DECISIONS.md` et `journal/<matricule>.md` → `git push` samedi soir.

---

## Jalon 6 (S6) : 04 janv. – 10 janv. 2027 — *Essai Réel, Rapports, Vidéo & Release v1.0*

**Livrables exigés en S6 :** Paquet Windows (minimum), essai de la personne servie + `docs/ESSAI.md`, `docs/ETUDE.md` (4 pages), `RAPPORT.md` (6 pages), vidéo 3–5 min, tag/release `v1.0`.

- **Lundi 4 – Mardi 5 janv. :**
  - [ ] **Patrice & Armel :** Faire tester l'application par **la personne réelle servie** (ex. un nouvel arrivant ou personnel d'accueil n'ayant jamais mis de casque VR), filmer l'essai (avec son accord écrit/oral) et rédiger `docs/ESSAI.md`.
- **Mercredi 6 – Jeudi 7 janv. :**
  - [ ] **Armel :** Rédiger `docs/ETUDE.md` (**4 pages** : analyse statistique/graphique des 2 modes de déplacement sur les 5+ participants, confort vs vitesse, limites).
  - [ ] **Patrice :** Rédiger `RAPPORT.md` (**6 pages** : ce qui marche, ce qui ne marche pas, synthèse des mesures, part exacte de chaque membre) + finaliser `README.md` et `CREDITS.md`.
- **Vendredi 8 janv. :**
  - [ ] Générer le **paquet exécutable** (Windows au minimum) et le tester sur une machine propre.
  - [ ] Enregistrer la **vidéo de 3 à 5 minutes** :
    1. Début obligatoire par `git log -1` dans un terminal ;
    2. Démonstration complète dans le simulateur (mètre virtuel, 2 yeux, déplacement de meuble + recalcul A\*, guide qui attend/se retourne, tracé au sol, sauvegarde/rechargement, 2 backends) ;
    3. Extrait de l'essai de la personne servie ;
    4. Chaque membre présente sa part **de vive voix**.
- **Samedi 9 janv. (Clôture Finale — marge de 24 h avant dimanche 23 h 59) :**
  - [ ] Créer la **Release GitHub `v1.0`** et y attacher : le paquet livré, la vidéo (ou lien dans `README.md` si hébergée), et les photos du hall.
  - [ ] Dernier `git push` (`journal/<matricule>.md` S6, `README.md` avec lien vidéo, tag `v1.0`).
  - [ ] **Checklist finale :** vérifier que le dépôt est public, que tous les fichiers exigés existent, et que chaque membre est prêt pour la soutenance (lancer le build + modifier son propre module en direct).
