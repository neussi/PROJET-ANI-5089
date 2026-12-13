# Protocole de l'Étude Comparative (`docs/PROTOCOLE_ETUDE.md`)

> **Exigence `ANI-IA-5089` (Jalon S2) :** Ce protocole expérimental complet est **arrêté et commité avant toute passation utilisateur**. Aucune donnée de participant n'est collectée avant ce commit.

---

## 1. Objectif & Hypothèses expérimentales

- **Question de recherche :** Dans une tâche de guidage piéton intérieur (`VR-47` : suivre un guide virtuel à travers un hall meublé jusqu'à trois stations successives, dont une perturbation dynamique du mobilier), quel est le compromis entre **efficacité de suivi** et **confort vestibulaire** entre un déplacement continu sécurisé et une téléportation par pointage au sol ?
- **Deux conditions comparées (implémentées dans `src/interaction/InteractionVR.cpp`, bascule touche `Tab`) :**
  1. **Condition A — `CONTINU_CONFORT` (Déplacement continu orienté regard aplati) :**
     - Direction projetée sur le plan horizontal (`y = 0`) et renormalisée (regarder le sol ne fait jamais plonger ni ralentir ; garde-fou si regard vertical).
     - **Vitesse constante de `2,20 m/s` sans aucune rampe d'accélération ni d'inertie** (suppression du conflit visuo-vestibulaire d'accélération, chapitre 17).
     - Zone morte de `15 %` soustraite et remise à l'échelle (aucune dérive au repos).
     - **Vignettage périphérique progressif** se fermant doucement pendant le mouvement et **rotation exclusivement par crans instantanés de `30°`** (`Q`/`E` ou `PgUp`/`PgDn`).
  2. **Condition B — `TELEPORTATION` (Téléportation au rayon avec validation au sol) :**
     - Rayon 3D issu de la pose de visée (`NK_XR_USAGE_AIM_POSE`), portée maximale `7,50 m`.
     - Anneau cible au sol **vert** si l'emplacement respecte un dégagement de `0,28 m` vis-à-vis des murs, piliers et meubles, **rouge** sinon (saut refusé).
     - **Fondu au noir symétrique très court (`80 ms`)** encadrant le saut instantané, et **conservation stricte de l'orientation lacet (`yaw`)** de l'utilisateur à l'arrivée.
- **Hypothèses formulées a priori :**
  - **H1 (Temps & continuité du suivi) :** La condition `CONTINU_CONFORT` produira une trajectoire visiteur plus proche en longueur de celle du guide virtuel (`|dist_visiteur - dist_guide|` plus faible) qu'en `TELEPORTATION`.
  - **H2 (Attentes du guide) :** Le nombre d'arrêts d'attente du guide (`distance > 2,60 m`) sera inférieur ou égal en `TELEPORTATION` sur les grands segments droits, mais plus sensible aux obstacles proches lors d'un contournement étroit.
  - **H3 (Confort perçu) :** La condition `TELEPORTATION` obtiendra un score moyen de confort vestibulaire supérieur ou égal sur l'échelle de Likert `1..5`, en particulier chez les participants déclarant une sensibilité au mal des transports.

---

## 2. Participants et éthique

- **Effectif prévu :** **6 participants volontaires** minimum (seuil réglementaire `ANI-IA-5089` : $\ge 5$ personnes ; un effectif pair de 6 ou 8 équilibre exactement le contre-balancement).
- **Anonymisation stricte :** Aucun nom ni matricule de participant n'est enregistré. Les fichiers utilisent uniquement les codes `P01` à `P06`.
- **Droit d'arrêt immédiat :** Chaque participant est informé avant de commencer qu'il peut interrompre l'essai à tout instant au moindre inconfort sans justification.

---

## 3. Plan expérimental contre-balancé (*Within-Subjects*)

Chaque participant réalise le parcours guidé complet des **3 destinations** (**1. Guichet d'accueil** → **2. Tableau d'affichage** → **3. Point d'eau**) dans les **deux modes de déplacement**, avec une perturbation standardisée du mobilier avant le départ du second essai (rapprochement de `chaise_2` de `0,33 m` fermant le passage direct de `0,70 m` pour éprouver le contournement A\* en situation réelle) :

| Groupe | Participants | Essai 1 (Configuration initiale) | Essai 2 (Passage chaises refermé → recalcul A\*) |
| :--- | :--- | :--- | :--- |
| **Ordre AB** | `P01`, `P03`, `P05` | Condition A (`CONTINU_CONFORT`) | Condition B (`TELEPORTATION`) |
| **Ordre BA** | `P02`, `P04`, `P06` | Condition B (`TELEPORTATION`) | Condition A (`CONTINU_CONFORT`) |

---

## 4. Variables dépendantes et schéma CSV exporté automatiquement

À la validation de la 3ᵉ destination (`EtatGuide::TERMINE`), `GuideVirtuel::ExporterLigneEssaiCSV` ajoute automatiquement une ligne horodatée au fichier CSV dans `docs/data/` selon le schéma exact suivant :

```text
essai_session,participant_id,mode_locomotion,temps_total_s,temps_etape1_s,temps_etape2_s,temps_etape3_s,dist_guide_m,dist_visiteur_m,nb_attentes_guide,nb_recalculs_astar
```

Variables subjectives recueillies immédiatement après chaque essai dans `docs/data/questionnaires.csv` :
1. **Confort vestibulaire (`1` à `5`) :** `1 = inconfort net / nausée`, `3 = léger inconfort passager`, `5 = parfaitement confortable`.
2. **Facilité à suivre le guide (`1` à `5`) :** `1 = très difficile`, `5 = très intuitive`.
3. **Mode préféré global (`CONTINU_CONFORT` ou `TELEPORTATION`)** et commentaire libre en une phrase.

---

## 5. Déroulement standardisé d'une passation (12 minutes)

1. **Accueil & réglage IPD (2 min) :** Explication de la tâche (suivre le guide virtuel jusqu'aux 3 stations signalées visuellement et par un carillon 3D spatialisé), ajustement éventuel de l'IPD (`F3`/`F4`), et **1 minute de familiarisation libre** hors chronomètre (`Retour arrière` pour réinitialiser ensuite la scène).
2. **Essai 1 (3 min) :** Sélection du premier mode selon la table de contre-balancement (`Tab`), lancement de la visite (`G`), parcours complet jusqu'à l'affichage automatique des deux tracés au sol, puis réponse aux 2 questions Likert (`1..5`).
3. **Pause courte & perturbation standardisée (2 min) :** Saisie au rayon de `chaise_2` pour réduire l'écartement central sous `0,40 m` (vérification immédiate du recalcul A\*).
4. **Essai 2 (3 min) :** Bascule vers le second mode (`Tab`), relance de la visite (`G`), parcours des 3 stations, réponse aux 2 questions Likert + choix du mode préféré.
5. **Clôture (2 min) :** Vérification de la ligne enregistrée dans `docs/data/` et sauvegarde du questionnaire anonymisé.
