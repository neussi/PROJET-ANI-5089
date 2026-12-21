#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
scripts/analyser_etude.py — Agrégation statistique reproductible pour l'étude
comparative ANI-IA-5089 (docs/ETUDE.md & RAPPORT.md).

Lit les fichiers réels produits par les passations humaines :
  - docs/data/passations_etude.csv (exporté automatiquement par GuideVirtuel)
  - docs/data/questionnaires.csv   (notes Likert 1..5 saisies après chaque essai)

Affiche directement en Markdown les tableaux prêts à coller dans docs/ETUDE.md :
moyenne, écart-type, médiane, min/max par mode de déplacement et par ordre
d'essai (Essai 1 couloir ouvert vs Essai 2 contournement A*).
Aucune donnée n'est jamais générée artificiellement par ce script.
"""
import csv
import math
import os
import statistics
import sys
from collections import defaultdict


def formater_stats(valeurs):
    if not valeurs:
        return "*(aucune donnée)*"
    moy = statistics.mean(valeurs)
    med = statistics.median(valeurs)
    et = statistics.stdev(valeurs) if len(valeurs) >= 2 else 0.0
    vmin = min(valeurs)
    vmax = max(valeurs)
    return f"`{moy:.2f} ± {et:.2f}` (méd. `{med:.2f}`, `[{vmin:.2f}..{vmax:.2f}]`)"


def normaliser_mode(nom_brut: str) -> str:
    s = nom_brut.strip().lower()
    if "teleport" in s or "mode b" in s or "saut" in s:
        return "TELEPORTATION"
    return "CONTINU_CONFORT"


def main() -> int:
    racine = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    csv_obj = os.path.join(racine, "docs", "data", "passations_etude.csv")
    csv_quest = os.path.join(racine, "docs", "data", "questionnaires.csv")

    if not os.path.isfile(csv_obj):
        print(f"[INFO] Fichier introuvable : {csv_obj}")
        print("Lancez d'abord les passations réelles (touche U -> P01..P06 dans ProjetVR47).")
        return 0

    par_mode = defaultdict(lambda: defaultdict(list))
    par_sujet_essais = defaultdict(list)

    with open(csv_obj, "r", encoding="utf-8") as f:
        lecteur = csv.DictReader(f)
        for lig in lecteur:
            pid = (lig.get("participant_id") or "").strip()
            if not pid or pid == "DEV_AUTO":
                continue
            mode = normaliser_mode(lig.get("mode_locomotion", ""))
            t_tot = float(lig["temps_total_s"])
            d_g = float(lig["dist_guide_m"])
            d_v = float(lig["dist_visiteur_m"])
            n_att = float(lig["nb_attentes_guide"])

            par_mode[mode]["temps"].append(t_tot)
            par_mode[mode]["dist_v"].append(d_v)
            par_mode[mode]["ecart_d"].append(abs(d_v - d_g))
            par_mode[mode]["attentes"].append(n_att)
            par_sujet_essais[pid].append((t_tot, d_g, d_v, n_att, mode))

    if os.path.isfile(csv_quest):
        with open(csv_quest, "r", encoding="utf-8") as f:
            lecteur = csv.DictReader(f)
            for lig in lecteur:
                mode = normaliser_mode(lig.get("mode_locomotion", ""))
                if lig.get("confort_1_5"):
                    par_mode[mode]["confort"].append(float(lig["confort_1_5"]))
                if lig.get("suivi_1_5"):
                    par_mode[mode]["suivi"].append(float(lig["suivi_1_5"]))

    nb_sujets = len(par_sujet_essais)
    print(f"# Résultats agrégés sur N = {nb_sujets} participants réels\n")
    print("| Indicateur | `CONTINU_CONFORT` | `TELEPORTATION` |")
    print("| :--- | :--- | :--- |")
    for cle, titre in [
        ("temps", "Temps total (s)"),
        ("dist_v", "Distance visiteur (m)"),
        ("ecart_d", "Écart au guide |Dv - Dg| (m)"),
        ("attentes", "Attentes du guide"),
        ("confort", "Confort vestibulaire (/5)"),
        ("suivi", "Facilité de suivi (/5)"),
    ]:
        print(f"| **{titre}** | {formater_stats(par_mode['CONTINU_CONFORT'][cle])} | "
              f"{formater_stats(par_mode['TELEPORTATION'][cle])} |")

    essai1, essai2 = [], []
    for pid, lst in sorted(par_sujet_essais.items()):
        if len(lst) >= 1:
            essai1.append(lst[0])
        if len(lst) >= 2:
            essai2.append(lst[1])

    if essai1 and essai2:
        print("\n## Contrôle d'ordre (Essai 1 vs Essai 2)\n")
        for nom, grp in [("Essai 1", essai1), ("Essai 2", essai2)]:
            mt = statistics.mean(x[0] for x in grp)
            mdg = statistics.mean(x[1] for x in grp)
            mdv = statistics.mean(x[2] for x in grp)
            ma = statistics.mean(x[3] for x in grp)
            print(f"- **{nom}** (n={len(grp)}) : temps moy. `{mt:.2f} s`, "
                  f"dist. guide `{mdg:.2f} m`, dist. visiteur `{mdv:.2f} m`, attentes `{ma:.2f}`")

    return 0


if __name__ == "__main__":
    sys.exit(main())
