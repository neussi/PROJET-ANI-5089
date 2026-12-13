# Cahier des Mesures (`MESURES.md`)

> **Règle stricte :** Chaque chiffre ci-dessous a été mesuré par exécution réelle de `Build/Bin/Release-Linux/ProjetVR47/ProjetVR47` compilé en `Release` avec `Jenga v2.9.0`, et est accompagné de **la machine**, **la méthode de mesure** et **la date**. Aucune valeur estimée ou inventée.

---

## 1. Machines de test de l'équipe

- **Machine 1 — Patrice Eugene (`24P820`) :**
  - **OS :** Ubuntu 26.04 LTS (`Linux 7.0.0-44-generic x86_64`, session XWayland)
  - **CPU :** 12th Gen Intel Core i5-1235U (`10 cœurs / 12 threads`)
  - **GPU :** Mesa Intel Iris Xe Graphics (`ADL GT2`, `OpenGL 4.6`)
  - **RAM :** `6,7 GiB`
  - **Résolution de test :** fenêtre `1280 × 720` (`640 × 720` par œil en stéréo côte à côte)
- **Machine 2 — Armel Kevin :**
  - **OS :** *(à compléter par Armel lors de ses mesures sur Machine 2)*
  - **CPU :** *(à compléter par Armel)*
  - **GPU :** *(à compléter par Armel)*
  - **RAM :** *(à compléter par Armel)*

---

## 2. Jalon S1 — Temps d'image & Prédiction de pose (Active vs Inactive)

- **Méthode :** Chronométrage haute résolution par trame via `NkChrono` dans la boucle `NKXR` (`WaitFrame → BeginFrame → LocateViews → rendu stéréo 2 yeux du hall 1:1 meublé + mètre virtuel + guide → EndFrame`), V-Sync désactivée (`vblank_mode=0 __GL_SYNC_TO_VBLANK=0`, `cfgMain.vsync = false`), **30 trames de chauffe écartées** puis **299 échantillons consécutifs** (`trames 31..330`). En mode *Active*, `LocateViews` extrapole la pose à `frameState.predictedDisplayTime` (vitesse bornée à `±100 ms`) ; en mode *Inactive*, `LocateViews` interroge l'instant courant non prédit (`displayTime = 0`).

| Membre / Machine | Date | Prédiction de pose | Temps moyen (ms) | Temps min / max (ms) | P99 (ms) | FPS équivalent |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Patrice (Machine 1, `OpenGL`) | `2026-12-13` | **Active (`ON`)** | **`14,267 ms`** | `11,900 / 41,230 ms` | `16,662 ms` | **`70,1 FPS`** |
| Patrice (Machine 1, `OpenGL`) | `2026-12-13` | **Inactive (`OFF`)** | **`14,041 ms`** | `12,038 / 18,764 ms` | `16,453 ms` | **`71,2 FPS`** |
| Armel (Machine 2) | *à compléter* | Active (`ON`) | *à mesurer* | *à mesurer* | *à mesurer* | *à mesurer* |
| Armel (Machine 2) | *à compléter* | Inactive (`OFF`) | *à mesurer* | *à mesurer* | *à mesurer* | *à mesurer* |

- **Observation :** L'écart CPU entre prédiction active et inactive est négligeable (`0,226 ms`, dans la gigue normale d'ordonnancement XWayland), confirmant que l'extrapolation cinématique linéaire + quaternion ne dégrade pas la cadence tout en compensant la latence mouvement-vers-photon lors des rotations de tête.

---

## 3. Jalons S2 / S3 — Performance Grille Dynamique 2D, A\* & Lissage (`VR-47`)

- **Méthode :** Banc déterministe intégré (`VR47_BENCH_SCENARIO=3`, `NkChrono` en microsecondes sur **50 répétitions** consécutives) dans le hall `10,40 × 7,60 m` garni de ses 8 meubles et 2 piliers :
  1. Itinéraire initial Départ Guide `(-0,45 ; +1,60)` → Étape 1 Guichet passant **au milieu des deux chaises `chaise_1` et `chaise_2` écartées de `0,70 m`** ;
  2. Itinéraires Étape 1 → Étape 2 (`Tableau`) et Étape 2 → Étape 3 (`Point d'eau`) ;
  3. Déplacement dynamique de `chaise_2` vers `x = -0,58 m` (écart réduit à `0,37 m < 2 × 0,22 m`), reconstruction complète de la grille et recalcul A\* + lissage par visibilité contournant les chaises.

| Scénario mesuré (Grille `0,15 m`, marge `0,22 m`) | Dimensions grille (`occupées`) | Temps recalcul grille moy. / max | Temps A\* + lissage moy. / max | Nœuds bruts → lissés | Machine & Date |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Passage fin entre 2 chaises (`écart 0,70 m`, Étape 1) | `70 × 51 = 3 570` (`967` occ.) | **`0,141 ms`** / `0,165 ms` | **`0,100 ms`** / `0,179 ms` | `30 → 3` segments | Machine 1 (`2026-12-13`) |
| Étape 1 (`Guichet`) → Étape 2 (`Tableau`) | `70 × 51 = 3 570` (`967` occ.) | *(grille déjà à jour)* | **`0,108 ms`** | `42 → 3` segments | Machine 1 (`2026-12-13`) |
| Étape 2 (`Tableau`) → Étape 3 (`Point d'eau`) | `70 × 51 = 3 570` (`967` occ.) | *(grille déjà à jour)* | **`0,056 ms`** | `29 → 2` segments | Machine 1 (`2026-12-13`) |
| **Recalcul complet après déplacement de `chaise_2`** (contournement) | `70 × 51 = 3 570` | **`0,135 ms`** | **`0,082 ms`** (**total `0,217 ms` moy.**, `0,322 ms` max) | `30 → 4` segments | Machine 1 (`2026-12-13`) |

- **Conclusion `VR-47` :** Le recalcul complet (reconstruction des `3 570` cellules + A\* 8-connexe + lissage par visibilité) s'exécute en **`0,217 ms` en moyenne (`0,322 ms` au pire)**, soit moins de **`2 %`** d'un budget trame VR de `11,1 ms` (`90 Hz`), garantissant zéro blocage lors de la manipulation des meubles en direct.

---

## 4. Jalon S4 — Coût de la Stéréo, Optimisation VR & Comparaison de 2 Backends `NKRHI`

- **Méthode :** `299` échantillons après `30` trames de chauffe sur `OpenGL` (`vblank_mode=0`), puis `29` échantillons après `30` trames de chauffe sur `Software` (activé uniquement en remplaçant `backend = opengl` par `backend = software` dans `assets/moteur.cfg`, sans recompilation).
- **Leviers d'optimisation appliqués entre *Avant* et *Après* :**
  1. Coupure des effets écran coûteux et inadaptés à la VR sur chaque œil (`SSAO = OFF`, `Bloom 11 passes = OFF`, `TAA = OFF`) et calibrage de la carte d'ombres directionnelle à `1024` (`2` cascades auto-ajustées au monde) au lieu du profil `ForGame` brut (`2048`, `4` cascades) + désactivation des sous-systèmes inutilisés (`VFX`, `Animation`, `Simulation`).
  2. Regroupement des sous-parties répétitives des meubles par `SubmitInstanced` (`78 → 63` groupes d'ordres visibles par œil) et renseignement à `100 %` des boîtes englobantes `NkAABB` (`0` boîte manquante, `26` objets hors champ éliminés par œil).

| Configuration & Backend `NKRHI` | Ordres visibles / éliminés par œil | Temps moyen (ms) | P99 (ms) | FPS | Gain vs Stéréo non optimisée | Machine & Date |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Mono (1 œil)** — `OpenGL` optimisé | `63` visibles / `26` éliminés | **`7,738 ms`** | `11,874 ms` | `129,2 FPS` | Référence 1 œil (×1,84 en stéréo) | Machine 1 (`2026-12-13`) |
| **Stéréo (2 yeux) — Avant optimisation** (`OpenGL`, `ForGame` brut, sans lots) | `78` visibles / `33` éliminés | **`17,453 ms`** | `20,489 ms` | `57,3 FPS` | — | Machine 1 (`2026-12-13`) |
| **Stéréo (2 yeux) — Après optimisation VR** (`OpenGL`) | `63` visibles / `26` éliminés | **`14,267 ms`** | `16,662 ms` | `70,1 FPS` | **`-3,186 ms` (`-18,3 %` tps, `+22,3 %` FPS, `-15` groupes/œil)** | Machine 1 (`2026-12-13`) |
| **Stéréo (2 yeux) — Second Backend (`backend = software`)** | `63` visibles / `24` éliminés | **`641,955 ms`** | `754,691 ms` | `1,6 FPS` | Validation CPU 12 threads SSE sans GPU | Machine 1 (`2026-12-13`) |

- **Vérification du journal système (`logs/app.log`) :** `0` message `[ERR]` de validation `NKXR` / `NKRHI` / `NKRenderer` sur les deux backends (`OpenGL` et `Software`).
