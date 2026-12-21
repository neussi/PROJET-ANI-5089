#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
scripts/creer_paquet_livraison.py — Assemblage reproductible du paquet livrable
Release v1.0 (Linux & Windows) hors historique Git (dossier dist/ ignoré par .gitignore).

Ce script rassemble dans une archive .zip autonome :
  - l'exécutable compilé en Release (ProjetVR47 ou ProjetVR47.exe),
  - les fichiers de données assets/ (moteur.cfg, piece.cfg, meubles.cfg),
  - les nuanceurs nécessaires de Resources/NKRenderer/,
  - un lanceur direct (lancer_vr47.sh / lancer_vr47.bat) et README.md.
Aucun binaire généré dans dist/ ne doit être commité dans Git : il s'attache
exclusivement à la Release GitHub v1.0.
"""
import argparse
import os
import shutil
import sys
import zipfile


def main() -> int:
    ap = argparse.ArgumentParser(description="Créer l'archive portable Release v1.0 de ProjetVR47")
    ap.add_argument("--platform", choices=["linux", "windows"], default="linux",
                    help="Plateforme cible à empaqueter (linux ou windows)")
    ap.add_argument("--output", default="dist", help="Dossier de sortie ignoré par Git (défaut: dist)")
    args = ap.parse_args()

    racine = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    nk_root = os.environ.get("NKENTSEU_ROOT", os.path.abspath(os.path.join(racine, "..", "Nkentseu")))

    if args.platform == "windows":
        bin_rel = os.path.join(racine, "Build", "Bin", "Release-Windows", "ProjetVR47", "ProjetVR47.exe")
        nom_exe = "ProjetVR47.exe"
        nom_zip = "ProjetVR47-v1.0-Windows-x64.zip"
    else:
        bin_rel = os.path.join(racine, "Build", "Bin", "Release-Linux", "ProjetVR47", "ProjetVR47")
        nom_exe = "ProjetVR47"
        nom_zip = "ProjetVR47-v1.0-Linux-x64.zip"

    if not os.path.isfile(bin_rel):
        print(f"[ERREUR] Exécutable introuvable : {bin_rel}", file=sys.stderr)
        print(f"Compilez d'abord avec : python3 -m Jenga build --platform {args.platform} --config Release",
              file=sys.stderr)
        return 1

    dossier_dist = os.path.abspath(os.path.join(racine, args.output))
    os.makedirs(dossier_dist, exist_ok=True)
    stage = os.path.join(dossier_dist, f"_stage_{args.platform}")
    if os.path.exists(stage):
        shutil.rmtree(stage)

    racine_pkg = os.path.join(stage, "ProjetVR47-v1.0")
    os.makedirs(os.path.join(racine_pkg, "assets"), exist_ok=True)
    os.makedirs(os.path.join(racine_pkg, "docs", "data"), exist_ok=True)
    os.makedirs(os.path.join(racine_pkg, "logs"), exist_ok=True)

    shutil.copy2(bin_rel, os.path.join(racine_pkg, nom_exe))
    shutil.copy2(os.path.join(racine, "README.md"), os.path.join(racine_pkg, "README.md"))
    shutil.copy2(os.path.join(racine, "CREDITS.md"), os.path.join(racine_pkg, "CREDITS.md"))

    for cfg in ("moteur.cfg", "piece.cfg", "meubles.cfg"):
        src_cfg = os.path.join(racine, "assets", cfg)
        if os.path.isfile(src_cfg):
            shutil.copy2(src_cfg, os.path.join(racine_pkg, "assets", cfg))

    # Inclusion des seuls shaders et LUT runtime nécessaires (sans les 209 Mo de textures démo inutilisées)
    for sous_dir in ("Shaders", "LUT"):
        res_src = os.path.join(nk_root, "Resources", "NKRenderer", sous_dir)
        if os.path.isdir(res_src):
            shutil.copytree(res_src, os.path.join(racine_pkg, "Resources", "NKRenderer", sous_dir))

    if args.platform == "windows":
        bat = os.path.join(racine_pkg, "lancer_vr47.bat")
        with open(bat, "w", encoding="utf-8", newline="\r\n") as f:
            f.write("@echo off\r\ncd /d \"%~dp0\"\r\nstart \"\" \"ProjetVR47.exe\"\r\n")
    else:
        sh = os.path.join(racine_pkg, "lancer_vr47.sh")
        with open(sh, "w", encoding="utf-8") as f:
            f.write("#!/usr/bin/env bash\ncd \"$(dirname \"$0\")\" && exec ./ProjetVR47 \"$@\"\n")
        os.chmod(sh, 0o755)

    chemin_zip = os.path.join(dossier_dist, nom_zip)
    with zipfile.ZipFile(chemin_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for dossier, _, fichiers in os.walk(racine_pkg):
            for fich in sorted(fichiers):
                plein = os.path.join(dossier, fich)
                arc = os.path.relpath(plein, stage)
                zf.write(plein, arc)

    shutil.rmtree(stage)
    taille_mo = os.path.getsize(chemin_zip) / (1024.0 * 1024.0)
    print(f"[OK] Paquet livrable créé : {chemin_zip} ({taille_mo:.2f} Mo)")
    print("[RAPPEL] Attachez ce fichier .zip à la Release GitHub v1.0 (ne jamais le commiter dans Git).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
