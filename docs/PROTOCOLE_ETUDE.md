# Protocole de l'Étude Comparative (`docs/PROTOCOLE_ETUDE.md`)

> **Exigence `ANI-IA-5089` (Jalon S2) :** Ce protocole doit être **écrit et commité avant la première passation**.

---

## 1. Objectif & Hypothèses
- **Question de recherche :** Comparer deux modes de déplacement VR sur la tâche chronométrée de `VR-47` (rejoindre successivement le guichet, le tableau d'affichage et le point d'eau à la suite du guide virtuel).
- **Mode 1 :** *(à préciser : ex. Déplacement continu)*
- **Mode 2 :** *(à préciser : ex. Téléportation par arc/pointage)*
- **Hypothèses :** *(temps de parcours, nombre d'arrêts du guide, confort perçu).*

## 2. Participants
- **Nombre :** Au moins **5 participants** volontaires (idéalement 6 à 8 pour équilibrer l'ordre).
- **Anonymisation :** Identifiants `P01`, `P02`, ..., `P06` dans `docs/data/`.

## 3. Plan expérimental (Contre-balancé)
- Chaque participant effectue la tâche avec les **2 modes** (plan *within-subjects*).
- **Ordre contre-balancé** pour éviter l'effet d'apprentissage :
  - Participants impairs (`P01`, `P03`, `P05`) : Mode 1 puis Mode 2.
  - Participants pairs (`P02`, `P04`, `P06`) : Mode 2 puis Mode 1.
- Deux configurations de meubles équivalentes (Config A / Config B) si nécessaire pour limiter la mémorisation.

## 4. Variables mesurées (exportées automatiquement dans `docs/data/`)
1. **Temps total** de la tâche (secondes).
2. **Temps par étape** (Guichet, Tableau, Point d'eau).
3. **Distance parcourue** (mètres) comparée à la distance du guide.
4. **Nombre d'attentes du guide** (fois où le participant s'est éloigné au-delà du seuil).
5. **Confort perçu** (échelle de 1 à 5 après chaque essai) + préférence finale.

## 5. Déroulement d'une passation (10–15 min/personne)
1. Accueil, consentement et brève prise en main (1 min hors mesure).
2. Passation Mode A + questionnaire rapide.
3. Passation Mode B + questionnaire rapide.
4. Enregistrement des fichiers bruts dans `docs/data/`.
