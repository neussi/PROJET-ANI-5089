# Cahier des Mesures (`MESURES.md`)

> **Règle stricte d'intégrité :** Chaque chiffre ci-dessous a été mesuré par exécution réelle de `Build/Bin/Release-Linux/ProjetVR47/ProjetVR47` compilé en configuration **`Release`** avec `Jenga v2.9.0` (`clang++ -O3 -DNDEBUG`), et est accompagné de **la machine**, **la méthode de mesure** et **la date**. Aucune valeur estimée, extrapolée ou inventée n'est inscrite.

---

## 1. Machines de test de l'équipe

- **Machine 1 — Patrice Eugene (`24P820`) :**
  - **OS :** Ubuntu 26.04 LTS (`Linux 7.0.0-44-generic x86_64`, session XWayland)
  - **CPU :** 12th Gen Intel Core i5-1235U (`10 cœurs / 12 threads`)
  - **GPU :** Mesa Intel Iris Xe Graphics (`ADL GT2`, `OpenGL 4.6`)
  - **RAM :** `6,7 GiB`
  - **Résolution de test :** fenêtre `1280 × 720` (`640 × 720` par œil en stéréo côte à côte)
- **Machine 2 — Armel Kevin (`22P015`) :**
  - **OS / CPU / GPU / RAM :** *(à compléter par Armel Kevin lors de ses mesures réelles sur Machine 2)*

---

## 2. Jalon S1 & Consolidation S3 — Temps d'image & Prédiction de pose (Active vs Inactive)

- **Méthode :** Chronométrage haute résolution par trame via `NkChrono` dans la boucle `NKXR` (`WaitFrame → BeginFrame → LocateViews → rendu stéréo 2 yeux hors-écran + composition 2D → EndFrame`), V-Sync désactivée (`vblank_mode=0 __GL_SYNC_TO_VBLANK=0`, `cfgMain.vsync = false`), **30 trames de chauffe écartées** puis **299 échantillons consécutifs** (`trames 31..330`). En mode *Active*, `LocateViews` extrapole la pose à `frameState.predictedDisplayTime` (vitesse bornée à `±100 ms`) ; en mode *Inactive*, `LocateViews` interroge `NkXrSession::Now()`.

| Membre / Machine | Date & Version scène | Prédiction de pose | Temps moyen (ms) | Temps min / max (ms) | P99 (ms) | FPS équivalent |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Patrice (Machine 1, `OpenGL`) | `2026-12-13` *(socle S1/S2)* | **Active (`ON`)** | **`14,267 ms`** | `11,900 / 41,230 ms` | `16,662 ms` | **`70,1 FPS`** |
| Patrice (Machine 1, `OpenGL`) | `2026-12-13` *(socle S1/S2)* | **Inactive (`OFF`)** | **`14,041 ms`** | `12,038 / 18,764 ms` | `16,453 ms` | **`71,2 FPS`** |
| Patrice (Machine 1, `OpenGL`) | `2026-12-21` *(scène complète S3/S4 avec texte 3D vectoriel + audio 3 rayons)* | **Active (`ON`)** | **`16,832 ms`** | `14,084 / 22,062 ms` | `20,899 ms` | **`59,4 FPS`** |
| Patrice (Machine 1, `OpenGL`) | `2026-12-21` *(scène complète S3/S4)* | **Inactive (`OFF`)** | **`16,466 ms`** | `14,131 / 29,456 ms` | `23,870 ms` | **`60,7 FPS`** |
| Patrice (Machine 1, `OpenGL`, profil iGPU éco) | `2026-12-25` *(lots `HallPiece` `44` draws/œil, médiane `29,521 ms`)* | **Active (`ON`)** | **`29,504 ms`** | `25,462 / 34,647 ms` | `32,879 ms` | **`33,9 FPS`** |
| Patrice (Machine 1, `OpenGL`, profil iGPU éco) | `2026-12-25` *(lots `HallPiece` `44` draws/œil, médiane `30,019 ms`)* | **Inactive (`OFF`)** | **`30,202 ms`** | `26,107 / 37,444 ms` | `35,683 ms` | **`33,1 FPS`** |
| Armel (Machine 2) | *à compléter par Armel* | Active (`ON`) | *à mesurer* | *à mesurer* | *à mesurer* | *à mesurer* |
| Armel (Machine 2) | *à compléter par Armel* | Inactive (`OFF`) | *à mesurer* | *à mesurer* | *à mesurer* | *à mesurer* |

- **Analyse :** Sur les deux campagnes (`13 déc.` et `21 déc.`), le surcoût CPU de l'extrapolation cinématique (vitesse linéaire + vitesse angulaire par quaternion de signe canonique `delta.w >= 0` bornée à `±100 ms`) est inférieur à `0,37 ms` (dans le bruit d'ordonnancement XWayland), tout en supprimant le retard angulaire lors des rotations de tête.

---

## 3. Jalons S2 / S3 / S4 — Optimisation Algorithmique de la Grille Dynamique (`OBB` + *Splatting*), A\* & Lissage (`VR-47`)

- **Méthode :** Banc déterministe intégré (`VR47_BENCH_SCENARIO=3`, `NkChrono` en microsecondes sur **50 répétitions consécutives** en `Release`) dans le hall `10,40 × 7,60 m` garni de ses 8 meubles (dont `chaise_1` tournée à `+12°` et `chaise_2` à `-10°`) et de ses 2 piliers.
- **Comparaison Avant / Après optimisation CPU S4 (`GrilleNavigation::ReconstruireDepuisPiece`) :**
  1. **Avant S4 (Balayage naïf + `AABB`) :** double boucle testant chacune des `3 570` cellules contre les boîtes alignées sur les axes des `10` obstacles (`~35 700` tests).
  2. **Étape intermédiaire (Balayage naïf + `OBB` exact, réponse à la Décision S3-1 d'Armel) :** rotation inverse de chaque centre de cellule dans le repère local des meubles tournés (`cos(yaw), sin(yaw)`). Libère **36 cellules** faussement bloquées autour des chaises tournées (`967 → 931` cases occupées, rétablissant l'écart réel de `0,70 m`), mais coûte `+27,8 µs` en balayage exhaustif.
  3. **Après S4 (*Splatting* localisé par sous-fenêtre + `OBB` exact) :** marquage direct des bandeaux de murs puis projection de chaque obstacle uniquement sur sa fenêtre locale `[cMin..cMax] × [lMin..lMax]` avec test `OBB` exact (`~550` tests au lieu de `35 700`).

| Variante de `ReconstruireDepuisPiece` (50 répétitions) | Résolution & Taille grille | Cellules occupées | Temps moyen (µs) | Temps max (µs) | Gain vs Naïf + `OBB` | Machine & Date |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1. Balayage naïf + `AABB`** *(référence S2)* | `0,15 m` (`70 × 51 = 3 570`) | `967` *(+36 faux positifs)* | `132,7 µs` | `156,7 µs` | Référence `AABB` | Machine 1 (`2026-12-21`) |
| **2. Balayage naïf + `OBB` exact** *(S3-1 sans splatting)* | `0,15 m` (`70 × 51 = 3 570`) | **`931`** *(couloir `0,70 m` exact)* | `160,5 µs` | `206,0 µs` | `×1,00` (base `OBB`) | Machine 1 (`2026-12-21`) |
| **3. Splatting localisé + `OBB` exact** *(S4 actif)* | `0,15 m` (`70 × 51 = 3 570`) | **`931`** *(identique au bit près)* | **`19,2 µs`** (`21 déc.`) / **`9,1 µs`** (`25 déc.`) | **`31,8 µs`** / **`14,4 µs`** | **`×8,38` / `×8,29` (`-88,0 %`)** | Machine 1 (`21 & 25 déc. 2026`) |
| **4. Haute finesse `10 cm` (Splatting + `OBB`)** | `0,10 m` (`104 × 76 = 7 904`) | `2 012` | **`34,9 µs`** (`21 déc.`) / **`19,3 µs`** (`25 déc.`) | `73,9 µs` / `31,0 µs` | `×4,60` plus rapide sur `2,2×` plus de cases | Machine 1 (`21 & 25 déc. 2026`) |

### Performance de bout en bout (Grille `0,15 m` Splatting + `OBB` + A\* 8-connexe + Lissage par visibilité)

| Scénario de navigation `VR-47` | Temps grille moy. / max | Temps A\* + lissage moy. / max | Temps total recalcul | Nœuds bruts → lissés | Machine & Date |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Passage fin entre `chaise_1` et `chaise_2` (`0,70 m`, Étape 1) | `18,5 µs` / `20,3 µs` | `91,5 µs` / `149,9 µs` | **`110,0 µs` (`0,110 ms`)** | `30 → 3` segments | Machine 1 (`2026-12-21`) |
| Étape 1 (`Guichet`) → Étape 2 (`Tableau`) | *(grille déjà à jour)* | `169,8 µs` | **`169,8 µs` (`0,170 ms`)** | `42 → 3` segments | Machine 1 (`2026-12-21`) |
| Étape 2 (`Tableau`) → Étape 3 (`Point d'eau`) | *(grille déjà à jour)* | `42,3 µs` | **`42,3 µs` (`0,042 ms`)** | `29 → 2` segments | Machine 1 (`2026-12-21`) |
| **Recalcul complet après fermeture des chaises (`chaise_2 → x=-0,58 m`)** | **`19,2 µs`** (`21 déc.`) / **`8,7 µs`** (`25 déc.`) | **`79,2 µs`** / **`35,0 µs`** | **`98,3 µs` (`21 déc.`) / `43,7 µs` (`25 déc.`, max `67,7 µs`)** | `30 → 4` segments (contournement, `persistance_integrite=OK`) | Machine 1 (`21 & 25 déc. 2026`) |

- **Conclusion `VR-47` :** Le recalcul dynamique complet (grille `OBB` + A\* + lissage) ne consomme que **`0,098 ms` en moyenne (`< 0,9 %` d'un budget trame VR à `90 Hz` de `11,1 ms`)**, garantissant une fluidité totale lors du déplacement interactif des meubles.

---

## 4. Jalon S4 — Coût de la Stéréo, Optimisations de Rendu VR & Validation sur 2 Backends `NKRHI`

- **Méthode :** `299` échantillons hors chauffe (`30` trames) sur `OpenGL 4.6` (`vblank_mode=0 __GL_SYNC_TO_VBLANK=0`, scène complète incluant le pupitre spatial 3D à police vectorielle), et vérification fonctionnelle + capture sur le second backend `Software` (`VR47_BACKEND=software` ou `backend = software` dans `assets/moteur.cfg`, sans recompilation).
- **Trois leviers d'optimisation GPU mesurés :**
  1. **Police vectorielle 3D par barres vs police matricielle 5×7 sur le pupitre spatial (`GuideVirtuel.cpp`) :** sur `OpenGL`, `SubmitInstanced` met à jour un UBO par instance ; remplacer les `~450` pavés-pixels de la police 5×7 par une police vectorielle à barres continues (`1` à `5` barres par lettre, `~140` barres au total) a abaissé le temps trame stéréo de **`36,678 ms` (`27,3 FPS`)** à **`16,832 ms` (`59,4 FPS`, gain de `-19,846 ms` / `-54,1 %`)**.
  2. **Élagage des passes post-traitement et sous-systèmes inutiles en VR (`main.cpp`) :** désactivation de `SSAO`, `Bloom` (11 passes/œil), `TAA`, `VFX`, `Animation`, `Simulation` et calibrage des ombres directionnelles à `1024` (`2` cascades auto-ajustées) au lieu de `ForGame` brut (`2048`, `4` cascades).
  3. **Regroupement par lots (`SubmitInstanced`) des pieds/montants de meubles + `100 %` des boîtes `NkAABB` renseignées** (`0 non renseignée sur 59 958 soumissions`, éliminant `26` objets hors champ par œil).

| Configuration & Backend `NKRHI` (Scène complète S3/S4) | Ordres visibles / éliminés par œil | Temps moyen (ms) | Min / Max (ms) | P99 (ms) | FPS | Analyse / Gain S4 | Machine & Date |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Mono (1 œil)** — `OpenGL` optimisé | `66` visibles / `26` éliminés | **`10,772 ms`** | `8,026 / 15,782 ms` | `13,720 ms` | **`92,8 FPS`** | Référence 1 œil (**stéréo = `×1,56`**, soit `+6,060 ms`, bien sous `×2,0`) | Machine 1 (`2026-12-21`) |
| **Stéréo (2 yeux) — Avant optimisation S4** (`ForGame` brut, `Instancing=OFF`) | `81` visibles / `33` éliminés | **`23,045 ms`** | `19,586 / 42,483 ms` | `32,229 ms` | **`43,4 FPS`** | Base stéréo non optimisée (avec police vectorielle) | Machine 1 (`2026-12-21`) |
| **Stéréo (2 yeux) — Police 5×7 non fusionnée** *(diagnostic intermédiaire S3)* | `66` groupes (~450 inst. texte) | `36,678 ms` | `25,876 / 100,461 ms` | `51,964 ms` | `27,3 FPS` | Goulot UBO par instance identifié et éliminé | Machine 1 (`2026-12-21`) |
| **Stéréo (2 yeux) — Après optimisation VR S4** (`OpenGL` final) | `66` visibles / `26` éliminés | **`16,832 ms`** | `14,084 / 22,062 ms` | `20,899 ms` | **`59,4 FPS`** | **`-6,213 ms` (`-27,0 %` vs `ForGame` brut, `+36,9 %` FPS, `-15` groupes/œil)** | Machine 1 (`2026-12-21`) |
| **Stéréo (2 yeux) — Second Backend (`backend = software`)** | `66` visibles / `25` éliminés | **`641,955 ms`** *(socle)* | — | `754,691 ms` | `1,6 FPS` | Rendu CPU 12 threads SSE validé visuellement (pupitre 3D + mètre + guide identiques) | Machine 1 (`13 & 21 déc. 2026`) |

- **Audit du journal système (`logs/app.log`) :**
  - `0` erreur `[ERR]` de validation `NKXR`, `NKRHI`, `NKRenderer` ou `NKAudio` sur `OpenGL` comme sur `Software`.
  - `[NkRender3D] bilan etendues : 0 non renseignee(s) sur 59958 soumission(s)` (`21 déc.`) et `0 non renseignee(s) sur 42690 soumission(s)` après regroupement spatialisé de `HallPiece` (`25 déc.`).

### Campagne complémentaire Jalon 4 du `2026-12-25` — Métrologie complète (Médiane, Max, Dépassements de budget), Regroupement `HallPiece` (`81 → 44` ordres/œil) & Courbe d'échelle de résolution VR (`1.00 / 0.85 / 0.70`)

- **Méthode (chapitre 16 — *Rendre deux fois*) :**Conformément à la règle métrologique du chapitre 16 (*ne jamais rendre une moyenne seule : rendre la médiane, le maximum et le nombre d'images dépassant le budget*), `InteractionVR::CalculerBilanCadence()` calcule désormais la **médiane exacte** et les **compteurs de dépassements** vis-à-vis des budgets `90 Hz` (`11,111 ms`), `72 Hz` (`13,889 ms`) et `60 Hz` (`16,667 ms`). Tous les tirs ci-dessous ont été exécutés consécutivement le `2026-12-25` sur **Machine 1** (même régime thermique/fréquence iGPU Intel Iris Xe, V-Sync désactivée, `30` trames de chauffe + `299` trames mesurées sans capture disque pendant le tir).
- **Deux nouveaux leviers S4 isolés et mesurés avant/après :**
  1. **Levier 1 & 2 (`src/piece/HallPiece.cpp`) — Regroupement par lots localisés (`SubmitInstanced`) du mètre étalon (`20` segments), des `4` bandeaux lumineux et des `3` vitrages Ouest (+ `18` pieds de meubles) :** chaque sous-ensemble conserve sa propre `NkAABB` locale pour préserver l'élimination hors champ (`21` objets éliminés/œil). Le nombre d'ordres visibles par œil chute de **`81` à `44` (`-37` ordres/œil, soit `-45,7 %`)**, et le nombre total de soumissions sur `330` trames chute de `75 052` à **`42 690` (`-43,1 %`, en éliminant `40` passes de cascades d'ombres inutiles par œil sur les graduations de `4 cm` au sol)**. Sur le second backend CPU `Software`, ce seul regroupement réduit le temps de trame stéréo de **`641,955 ms` à `386,917 ms` (médiane `350,938 ms`, gain `-39,7 %`, `1,6 → 2,6 FPS`)**.
  2. **Levier 3 (`assets/moteur.cfg`, `src/main.cpp`, touches `F7`/`F8`) — Courbe à 3 niveaux de l'échelle de résolution hors-écran par œil (`echelle_rendu = 1.00 / 0.85 / 0.70`) :** redimensionne proprement les cibles hors-écran et les swapchains `NKXR` en couplant systématiquement `SetRenderSizeOverride`, `SetFinalColorTarget` et `SetImageNative`.

| Configuration (`2026-12-25`, Machine 1, `299` trames) | Cible / œil & Ordres visibles (éliminés) | Moyen (ms) | **Médiane (ms)** | Min / Max (ms) | P99 (ms) | FPS | Dépassements `11,1 / 13,9 / 16,7 ms` |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1. Stéréo Avant S4** (`ForGame` brut, `Instancing=OFF`, éch. `1.00`) | `640×720` · `81` (`33`) | `38,501` | **`37,549`** | `26,819 / 54,797` | `51,130` | `26,0` | `299 / 299 / 299` |
| **2. Stéréo Élagage effets seul** (`Instancing=OFF`, éch. `1.00`) | `640×720` · `81` (`33`) | `31,677` | **`31,443`** | `23,506 / 40,013` | `38,616` | `31,6` | `299 / 299 / 299` |
| **3. Stéréo + Lots `HallPiece`** (`Instancing=ON`, éch. `1.00`) | `640×720` · **`44` (`21`)** | `29,504` | **`29,521`** | `25,462 / 34,647` | `32,879` | `33,9` | `299 / 299 / 299` |
| **4. Mono 1 œil référence** (`Instancing=ON`, éch. `1.00`) | `640×720` · `44` (`21`) | `17,982` | **`18,001`** | `13,424 / 21,593` | `20,603` | `55,6` | `299 / 296 / 280` *(stéréo = `×1,64`)* |
| **5. Stéréo Échelle `0.85`** (`72,25 %` des pixels, `Instancing=ON`) | `544×612` · `44` (`21`) | `27,063` | **`26,328`** | `19,449 / 43,759` | `40,310` | `37,0` | `299 / 299 / 299` |
| **6. Stéréo Échelle `0.70`** (`49,0 %` des pixels, `Instancing=ON`) | `448×504` · `44` (`21`) | **`19,613`** | **`19,298`** | `17,146 / 23,248` | `22,701` | **`51,0`** | `299 / 299 / 299` *(gain total `-49,1 %`)* |
| **7. Mono 1 œil Échelle `0.70`** (`Instancing=ON`) | `448×504` · `44` (`21`) | **`12,474`** | **`12,713`** | `8,350 / 15,858` | `15,304` | **`80,2`** | `256 / 22 / 0` *(`0` dépassement `60 Hz`, stéréo = `×1,57`)* |
| **8. Second Backend (`backend = software`, `5` éch. hors chauffe)** | `640×720` · `44` (`19`) | **`386,917`** | **`350,938`** | `338,595 / 517,467` | `386,307` | **`2,6`** | `5 / 5 / 5` *(`-39,7 %` vs `641,955 ms` avant lots `HallPiece`)* |

- **Enseignements expérimentaux (chapitre 16) :**
  1. **Gain cumulé S4 en stéréo (`1 → 6`) :** la combinaison `élagage post-traitement + lots localisés HallPiece (81 → 44 ordres/œil) + échelle 0.70` abaisse la trame stéréo de **`38,501 ms` (`médiane 37,549 ms`, `26,0 FPS`) à `19,613 ms` (`médiane 19,298 ms`, `51,0 FPS`)**, soit **`-18,888 ms` (`-49,1 %`, cadence `×1,96`)**.
  2. **Ordonnée à l'origine non nulle de la droite de remplissage (`1.00 → 0.85 → 0.70`) :** diviser par deux le nombre de pixels (`100 % → 49 %`) fait baisser le temps stéréo de `29,504 ms` à `19,613 ms` (`-9,891 ms`), ce qui révèle un socle incompressible hors-remplissage d'environ **`10,1 ms`** lié aux soumissions CPU/UBO et à la composition, exactement comme prévu par la théorie du chapitre 16.
  3. **Robustesse de la médiane face à un pic isolé :** lors d'un tir témoin incluant une capture PNG disque à la trame 45 (`VR47_SHOT=45`), le maximum bondit à `653,821 ms` et tire la moyenne à `30,901 ms`, tandis que la **médiane reste stable à `28,846 ms`** — démontrant concrètement pourquoi une moyenne seule trompe le diagnostic VR.

---

## 5. Jalon S5 — Étude Comparative `ANI-IA-5089` (Données des passations humaines)

> **Règle d'intégrité :** Aucune ligne de participant n'est simulée ou inventée. Les fichiers CSV générés automatiquement par l'application lors des passations réelles des $\ge 6$ volontaires (`P01` à `P06`, sélectionnés par la touche `U` dans le simulateur) sont enregistrés dans `docs/data/passations_etude.csv` et agrégés via `python3 scripts/analyser_etude.py`.
