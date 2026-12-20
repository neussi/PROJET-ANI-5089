# Grille de navigation du guide (`src/interface/GrilleNavigation`)

> Rédigé en S3 par Armel Kevin (22P015), responsable du module `src/interface/`.
> Objet : comprendre comment la grille est construite, et répondre par le calcul au « point difficile » du sujet VR-47 : une grille assez fine pour passer entre deux chaises.

---

## 1. Comment la grille est construite (`ReconstruireDepuisPiece`)

Le guide ne voit pas les meubles : il voit un damier posé au sol. Chaque case vaut 0 (libre) ou 1 (bloquée), et A\* ne cherche un chemin que sur les cases libres. La fonction `ReconstruireDepuisPiece` refait ce damier à chaque fois qu'un meuble bouge.

| Étape | Ce que fait le code | Valeur dans notre hall |
| :--- | :--- | :--- |
| Bords | Le damier couvre tout le hall, origine au centre | x de -5,20 à +5,20 m, z de -3,80 à +3,80 m |
| Nombre de cases | `longueur / pas`, arrondi vers le haut (`+ 0.999f`) | 10,40 / 0,15 = 69,3 → **70 colonnes** ; 7,60 / 0,15 = 50,7 → **51 lignes** ; **3 570 cases** |
| Obstacles | Chaque meuble est remplacé par sa boîte englobante dans le monde (`CalculerAABBMonde`), plus les deux piliers | 8 meubles + 2 piliers |
| Marge des murs | Une case dont le centre est à moins de `rayon_securite_m` d'un mur est bloquée | 0,22 m (`assets/moteur.cfg`) |
| Remplissage | Pour chaque case, on prend **son centre** (`CelluleVersMonde`) ; elle est bloquée si ce centre tombe dans la boîte d'un obstacle **agrandie de 0,22 m** de chaque côté (`PointDansAABB2DElargie`) | — |
| Bilan | Nombre de cases bloquées et temps de reconstruction en µs (`NkChrono`) | à mesurer en S4 |

Au lieu de grossir le guide, on grossit les obstacles de sa demi-largeur (0,22 m). Il suffit alors de tester le centre de chaque case.

---

## 2. À partir de quel écart le guide passe-t-il entre deux meubles ?

Soit deux obstacles dont les boîtes sont séparées par un écart **g** (en mètres).

1. Chaque boîte est agrandie de 0,22 m. Il reste donc une bande de largeur **g - 0,44** où un centre de case peut être libre.
2. Les centres de case sont espacés de **0,15 m**.
3. Si la bande est plus large que 0,15 m, au moins un centre de case tombe forcément dedans, quelle que soit la position de la grille.

D'où trois cas :

| Écart g entre les boîtes | Passage |
| :--- | :--- |
| g ≤ 0,44 m | **Toujours fermé** : la bande libre est nulle |
| 0,44 m < g ≤ 0,59 m | **Dépend de l'alignement de la grille** : déplacer un meuble de quelques centimètres peut ouvrir ou fermer le passage |
| g > 0,59 m | **Toujours ouvert** |

La valeur 0,59 m vient de 0,44 + 0,15. Avec un pas de 0,10 m, elle descendrait à 0,54 m.

**Conséquence :** il n'y a pas un seuil unique à 0,44 m, mais une zone d'incertitude de 15 cm (la taille d'une case). Dans cette zone, le guide peut passer ou contourner selon la position exacte des meubles. Ce n'est pas un bug d'A\*, c'est la conséquence de la taille des cases.

---

## 3. Application aux deux chaises du hall (`assets/meubles.cfg`)

| Meuble | Position x | Rotation | Taille | Largeur de sa boîte en x |
| :--- | :--- | :--- | :--- | :--- |
| `chaise_1` | -1,45 m | 12° | 0,50 × 0,50 m | 0,50 × (cos 12° + sin 12°) = **0,593 m** |
| `chaise_2` | -0,25 m | -10° | 0,50 × 0,50 m | 0,50 × (cos 10° + sin 10°) = **0,579 m** |

Les deux chaises sont à la même profondeur (z = -0,35 m). L'écart entre leurs boîtes vaut :

1,20 - 0,593 / 2 - 0,579 / 2 = **0,61 m**

- 0,61 m > 0,59 m : le passage est **garanti**, mais avec seulement **2 cm** de marge.
- Sans les rotations, l'écart serait de 1,20 - 0,50 = **0,70 m**. Les rotations font perdre **9 cm**, uniquement parce qu'une chaise tournée a une boîte englobante plus grande qu'elle.
- La décision S2-1 parlait d'un écart de 0,70 m et d'un couloir de 0,26 m. En tenant compte des rotations, le couloir réel est de 0,61 - 0,44 = **0,17 m**, soit un peu plus d'une case.

---

## 4. Ce que je vérifie en S4 sur ma machine

1. Rapprocher `chaise_2` de `chaise_1` par pas de 2 cm dans le simulateur, avec la touche `N` (cases occupées) affichée, et noter l'écart auquel le passage se ferme. Il doit se fermer dans la zone 0,44 – 0,59 m.
2. Remettre les deux chaises sans rotation (yaw = 0) et vérifier que le couloir s'élargit.
3. Mesurer le temps de reconstruction de la grille et de A\* sur ma machine (Machine 2), avec 0,15 m puis 0,10 m, et les reporter dans `MESURES.md` avec la méthode et la date.
