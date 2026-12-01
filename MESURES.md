# Cahier des Mesures (`MESURES.md`)

> **Règle stricte :** Chaque chiffre doit être accompagné de **la machine**, **la méthode de mesure** et **la date**. Aucune valeur estimée ou inventée.

---

## 1. Machines de test de l'équipe

- **Machine 1 (Patrice Eugene) :**
  - OS : *(ex. Ubuntu 24.04 / Windows 11)*
  - CPU : *(à compléter)*
  - GPU : *(à compléter)*
  - RAM : *(à compléter)*
- **Machine 2 (Armel Kevin) :**
  - OS : *(à compléter)*
  - CPU : *(à compléter)*
  - GPU : *(à compléter)*
  - RAM : *(à compléter)*

---

## 2. Jalons S1 — Temps d'image & Prédiction de pose (Active vs Inactive)

- **Méthode :** *(ex. chronométrage haute résolution sur N images consécutives dans le simulateur `NKXR` en scène vide aux cotes, moyenne et p99).*

| Membre / Machine | Date | Prédiction de pose | Temps moyen (ms) | Temps min / max (ms) | FPS équivalent |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Patrice (Machine 1) | *AAAA-MM-JJ* | Active | *à mesurer* | *à mesurer* | *à mesurer* |
| Patrice (Machine 1) | *AAAA-MM-JJ* | Inactive | *à mesurer* | *à mesurer* | *à mesurer* |
| Armel (Machine 2) | *AAAA-MM-JJ* | Active | *à mesurer* | *à mesurer* | *à mesurer* |
| Armel (Machine 2) | *AAAA-MM-JJ* | Inactive | *à mesurer* | *à mesurer* | *à mesurer* |

---

## 3. Jalon S3 — Performance Grille Dynamique & A\* (`VR-47`)

- **Méthode :** *(à compléter en S3 : temps de reconstruction de grille + A\* + lissage lors du déplacement d'un meuble).*

| Résolution grille | Nb cellules | Temps recalcul grille (ms) | Temps A\* + lissage (ms) | Machine & Date |
| :--- | :--- | :--- | :--- | :--- |
| *ex. 0,15 m* | *à mesurer* | *à mesurer* | *à mesurer* | *à compléter* |

---

## 4. Jalon S4 — Coût de la Stéréo & Optimisation (Avant vs Après)

- **Méthode :** *(comparaison rendu mono vs stéréo deux yeux, puis mesure avant/après optimisation).*

| Configuration | Temps d'image moyen (ms) | Gain (ms / %) | Machine & Date |
| :--- | :--- | :--- | :--- |
| Mono (1 œil) | *à mesurer* | — | *à compléter* |
| Stéréo (2 yeux) — Avant optimisation | *à mesurer* | — | *à compléter* |
| Stéréo (2 yeux) — Après optimisation | *à mesurer* | *à mesurer* | *à compléter* |
