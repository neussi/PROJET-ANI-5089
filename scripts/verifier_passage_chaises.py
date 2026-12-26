#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
scripts/verifier_passage_chaises.py — Vérification indépendante de la grille de navigation (S4)

Reproduit, hors moteur, la règle de remplissage de GrilleNavigation::ReconstruireDepuisPiece
pour les deux chaises de assets/meubles.cfg, et vérifie si le guide peut passer entre elles.

Trois façons de bloquer une case (on teste toujours le CENTRE de la case) :
  - AABB  : boîte alignée sur les axes du meuble tourné, agrandie de la marge (ancien mode) ;
  - OBB   : rectangle tourné du meuble, agrandi de la marge dans son propre repère
            (mode actuel, collision_grille_obb = 1, fonction PointDansOBB2D) ;
  - OBB_R : rectangle tourné, case bloquée si son centre est à moins de la marge du rectangle
            (somme de Minkowski exacte : les coins de la zone interdite sont arrondis).

Lancer depuis la racine du dépôt :  python3 scripts/verifier_passage_chaises.py
"""
import math
import os
from collections import deque

RACINE = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))


def lire_cfg_moteur():
    valeurs = {}
    with open(os.path.join(RACINE, "assets", "moteur.cfg"), encoding="utf-8") as f:
        for ligne in f:
            ligne = ligne.split("#")[0].strip()
            if "=" in ligne:
                cle, val = ligne.split("=", 1)
                valeurs[cle.strip()] = val.strip()
    return float(valeurs["pas_grille_m"]), float(valeurs["rayon_securite_m"])


def lire_chaises():
    chaises = []
    with open(os.path.join(RACINE, "assets", "meubles.cfg"), encoding="utf-8") as f:
        for ligne in f:
            if ligne.strip().startswith("#") or ";" not in ligne:
                continue
            champs = [c.strip() for c in ligne.split(";")]
            if champs[1] == "chaise":
                # id ; type ; pos_x ; pos_z ; yaw_deg ; taille_x ; taille_y ; taille_z ; ...
                chaises.append({
                    "id": champs[0],
                    "x": float(champs[2]), "z": float(champs[3]), "yaw": float(champs[4]),
                    "demi_x": float(champs[5]) / 2.0, "demi_z": float(champs[7]) / 2.0,
                })
    return chaises


def repere_local(x, z, m):
    # Même rotation inverse que PointDansOBB2D (src/interface/GrilleNavigation.cpp)
    t = math.radians(m["yaw"])
    dx, dz = x - m["x"], z - m["z"]
    return dx * math.cos(t) - dz * math.sin(t), dx * math.sin(t) + dz * math.cos(t)


def bloque_aabb(x, z, m, marge):
    t = math.radians(m["yaw"])
    c, s = abs(math.cos(t)), abs(math.sin(t))
    demi_x = c * m["demi_x"] + s * m["demi_z"]
    demi_z = s * m["demi_x"] + c * m["demi_z"]
    return abs(x - m["x"]) <= demi_x + marge and abs(z - m["z"]) <= demi_z + marge


def bloque_obb(x, z, m, marge):
    lx, lz = repere_local(x, z, m)
    return abs(lx) <= m["demi_x"] + marge and abs(lz) <= m["demi_z"] + marge


def bloque_obb_arrondi(x, z, m, marge):
    lx, lz = repere_local(x, z, m)
    ex = max(abs(lx) - m["demi_x"], 0.0)   # dépassement hors du rectangle, en x local
    ez = max(abs(lz) - m["demi_z"], 0.0)   # dépassement hors du rectangle, en z local
    return ex * ex + ez * ez <= marge * marge


def analyser(regle, chaises, pas, marge):
    # Même placement des centres de cases que CelluleVersMonde (hall de 10,40 x 7,60 m)
    min_x, min_z = -5.20, -3.80
    nb_cols, nb_lignes = int(10.40 / pas + 0.999), int(7.60 / pas + 0.999)
    centre = lambda col, lig: (min_x + (col + 0.5) * pas, min_z + (lig + 0.5) * pas)
    libre = lambda col, lig: not any(regle(*centre(col, lig), m, marge) for m in chaises)

    occupees = sum(1 for col in range(nb_cols) for lig in range(nb_lignes) if not libre(col, lig))

    # Zone d'étude : la bande entre les deux chaises, d'un côté à l'autre en z
    gauche = min(chaises, key=lambda m: m["x"])
    droite = max(chaises, key=lambda m: m["x"])
    cols = [c for c in range(nb_cols) if gauche["x"] < centre(c, 0)[0] < droite["x"]]
    z_haut = max(m["z"] for m in chaises) + 0.80
    z_bas = min(m["z"] for m in chaises) - 0.80
    ligs = [l for l in range(nb_lignes) if z_bas <= centre(0, l)[1] <= z_haut]
    l_min, l_max = min(ligs), max(ligs)

    # Parcours en largeur 8-connexe sans coupe de coin (même règle que l'A* du module)
    depart = [(c, l_max) for c in cols if libre(c, l_max)]
    vus, file = set(depart), deque(depart)
    while file:
        c, l = file.popleft()
        if l == l_min:
            return occupees, True
        for dc in (-1, 0, 1):
            for dl in (-1, 0, 1):
                n = (c + dc, l + dl)
                if (dc, dl) == (0, 0) or n in vus or n[0] not in cols or not (l_min <= n[1] <= l_max):
                    continue
                if not libre(*n):
                    continue
                if dc and dl and (not libre(c + dc, l) or not libre(c, l + dl)):
                    continue
                vus.add(n)
                file.append(n)
    return occupees, False


def main():
    pas, marge = lire_cfg_moteur()
    chaises = lire_chaises()
    print(f"Pas de grille : {pas} m, marge de sécurité : {marge} m")
    for m in chaises:
        print(f"  {m['id']} : x = {m['x']} m, z = {m['z']} m, rotation = {m['yaw']} deg")
    print()
    print(f"{'Règle':<8}{'Cases bloquées (2 chaises)':>28}{'Passage entre les chaises':>28}")
    for nom, regle in (("AABB", bloque_aabb), ("OBB", bloque_obb), ("OBB_R", bloque_obb_arrondi)):
        occupees, passage = analyser(regle, chaises, pas, marge)
        print(f"{nom:<8}{occupees:>28}{('ouvert' if passage else 'FERMÉ'):>28}")


if __name__ == "__main__":
    main()
