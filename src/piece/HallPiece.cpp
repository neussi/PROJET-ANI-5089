// =============================================================================
// src/piece/HallPiece.cpp — Implémentation du hall coté, du mètre virtuel 1,00 m
// et de la gestion persistante des meubles (zéro STL).
// =============================================================================
#include "piece/HallPiece.h"
#include "piece/ConfigParse.h"

#include "NKFileSystem/NkFile.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;

namespace vr47 {

    namespace {

        bool RayonContreAABB(const NkVec3f &orig, const NkVec3f &dir, const NkAABB &box,
                             float32 distMax, float32 &tHitOut) {
            float32 tMin = 0.0f;
            float32 tMax = distMax;

            const float32 o[3] = {orig.x, orig.y, orig.z};
            const float32 d[3] = {dir.x, dir.y, dir.z};
            const float32 bMin[3] = {box.min.x, box.min.y, box.min.z};
            const float32 bMax[3] = {box.max.x, box.max.y, box.max.z};

            for (int axe = 0; axe < 3; ++axe) {
                if (NkAbs(d[axe]) < 1e-6f) {
                    if (o[axe] < bMin[axe] || o[axe] > bMax[axe]) {
                        return false;
                    }
                } else {
                    const float32 invD = 1.0f / d[axe];
                    float32 t1 = (bMin[axe] - o[axe]) * invD;
                    float32 t2 = (bMax[axe] - o[axe]) * invD;
                    if (t1 > t2) {
                        const float32 tmp = t1;
                        t1 = t2;
                        t2 = tmp;
                    }
                    if (t1 > tMin) tMin = t1;
                    if (t2 < tMax) tMax = t2;
                    if (tMin > tMax) return false;
                }
            }
            tHitOut = tMin;
            return tMin >= 0.0f && tMin <= distMax;
        }

        bool ChevauchementXZ(const NkAABB &a, const NkAABB &b, float32 marge = 0.02f) {
            return (a.min.x - marge < b.max.x) && (a.max.x + marge > b.min.x) &&
                   (a.min.z - marge < b.max.z) && (a.max.z + marge > b.min.z);
        }

        void SoumettreBoite(NkRender3D *r3d, NkMeshHandle mesh, const NkMat4f &mat,
                            const NkVec3f &teinte, float32 rugosite = 0.65f,
                            float32 metallique = 0.0f, bool ombre = true) {
            NkDrawCall3D dc;
            dc.mesh = mesh;
            dc.transform = mat;
            dc.aabb = NkAABB::Unit().Transformed(mat);
            dc.tint = teinte;
            dc.roughness = rugosite;
            dc.metallic = metallique;
            dc.castShadow = ombre;
            r3d->Submit(dc);
        }

    } // namespace

    NkAABB MeubleHall::CalculerAABBMonde() const {
        const NkMat4f m = NkMat4f::Translate({posX, taille.y * 0.5f, posZ})
                        * NkMat4f::RotationY(NkAngle::FromDeg(yawDeg))
                        * NkMat4f::Scale(taille);
        return NkAABB::Unit().Transformed(m);
    }

    bool ChargerConfigMoteur(const char *chemin, ConfigMoteur &outCfg) {
        const NkString contenu = NkFile::ReadAllText(chemin);
        if (contenu.Empty()) {
            logger.Warn("[VR47] Fichier moteur.cfg introuvable ou vide ({0}), valeurs par defaut.", chemin);
            return false;
        }
        NkVector<NkString> lignes;
        DecouperLignes(contenu, lignes);
        for (usize i = 0; i < lignes.Size(); ++i) {
            NkString cle, val;
            if (!LireCleValeur(lignes[i], cle, val)) continue;
            if (ChaineEgale(cle, "backend")) outCfg.backend = val;
            else if (ChaineEgale(cle, "largeur_fenetre")) outCfg.largeurFenetre = static_cast<uint32>(LireEntier(val, 1280));
            else if (ChaineEgale(cle, "hauteur_fenetre")) outCfg.hauteurFenetre = static_cast<uint32>(LireEntier(val, 720));
            else if (ChaineEgale(cle, "ipd_mm")) outCfg.ipdMm = NkClamp(LireFlottant(val, 63.f), 52.f, 76.f);
            else if (ChaineEgale(cle, "prediction_pose")) outCfg.predictionPose = (LireEntier(val, 1) != 0);
            else if (ChaineEgale(cle, "mode_deplacement")) outCfg.modeDeplacement = LireEntier(val, 0);
            else if (ChaineEgale(cle, "vitesse_continue_mps")) outCfg.vitesseContinueMps = NkClamp(LireFlottant(val, 2.2f), 0.5f, 5.f);
            else if (ChaineEgale(cle, "stereo")) outCfg.stereo = (LireEntier(val, 1) != 0);
            else if (ChaineEgale(cle, "instancing_meubles")) outCfg.instancingMeubles = (LireEntier(val, 1) != 0);
            else if (ChaineEgale(cle, "echelle_rendu")) outCfg.echelleRendu = NkClamp(LireFlottant(val, 1.00f), 0.50f, 1.25f);
            else if (ChaineEgale(cle, "pas_grille_m")) outCfg.pasGrilleM = NkClamp(LireFlottant(val, 0.15f), 0.08f, 0.50f);
            else if (ChaineEgale(cle, "rayon_securite_m")) outCfg.rayonSecuriteM = NkClamp(LireFlottant(val, 0.22f), 0.10f, 0.50f);
            else if (ChaineEgale(cle, "collision_grille_obb")) outCfg.collisionGrilleOBB = (LireEntier(val, 1) != 0);
            else if (ChaineEgale(cle, "optim_splatting_grille")) outCfg.optimSplattingGrille = (LireEntier(val, 1) != 0);
            else if (ChaineEgale(cle, "charger_sauvegarde_auto")) outCfg.chargerSauvegardeAuto = (LireEntier(val, 1) != 0);
        }
        return true;
    }

    bool HallPiece::ChargerDepuisFichiers(const char *cheminPiece, const char *cheminMeubles) {
        const NkString txtPiece = NkFile::ReadAllText(cheminPiece);
        if (!txtPiece.Empty()) {
            NkVector<NkString> lignes;
            DecouperLignes(txtPiece, lignes);
            for (usize i = 0; i < lignes.Size(); ++i) {
                NkString cle, val;
                if (!LireCleValeur(lignes[i], cle, val)) continue;
                if (ChaineEgale(cle, "longueur_x")) mCotes.longueurX = LireFlottant(val, mCotes.longueurX);
                else if (ChaineEgale(cle, "largeur_z")) mCotes.largeurZ = LireFlottant(val, mCotes.largeurZ);
                else if (ChaineEgale(cle, "hauteur_y")) mCotes.hauteurY = LireFlottant(val, mCotes.hauteurY);
                else if (ChaineEgale(cle, "epaisseur_mur")) mCotes.epaisseurMur = LireFlottant(val, mCotes.epaisseurMur);
                else if (ChaineEgale(cle, "porte_largeur")) mCotes.porteLargeur = LireFlottant(val, mCotes.porteLargeur);
                else if (ChaineEgale(cle, "porte_hauteur")) mCotes.porteHauteur = LireFlottant(val, mCotes.porteHauteur);
                else if (ChaineEgale(cle, "porte_x")) mCotes.porteX = LireFlottant(val, mCotes.porteX);
                else if (ChaineEgale(cle, "pilier_section")) mCotes.pilierSection = LireFlottant(val, mCotes.pilierSection);
                else if (ChaineEgale(cle, "pilier1_x")) mCotes.pilier1X = LireFlottant(val, mCotes.pilier1X);
                else if (ChaineEgale(cle, "pilier1_z")) mCotes.pilier1Z = LireFlottant(val, mCotes.pilier1Z);
                else if (ChaineEgale(cle, "pilier2_x")) mCotes.pilier2X = LireFlottant(val, mCotes.pilier2X);
                else if (ChaineEgale(cle, "pilier2_z")) mCotes.pilier2Z = LireFlottant(val, mCotes.pilier2Z);
                else if (ChaineEgale(cle, "metre_x")) mCotes.metreX = LireFlottant(val, mCotes.metreX);
                else if (ChaineEgale(cle, "metre_z")) mCotes.metreZ = LireFlottant(val, mCotes.metreZ);
                else if (ChaineEgale(cle, "depart_visiteur_x")) mCotes.departVisiteurX = LireFlottant(val, mCotes.departVisiteurX);
                else if (ChaineEgale(cle, "depart_visiteur_z")) mCotes.departVisiteurZ = LireFlottant(val, mCotes.departVisiteurZ);
                else if (ChaineEgale(cle, "depart_guide_x")) mCotes.departGuideX = LireFlottant(val, mCotes.departGuideX);
                else if (ChaineEgale(cle, "depart_guide_z")) mCotes.departGuideZ = LireFlottant(val, mCotes.departGuideZ);
                else if (ChaineEgale(cle, "hauteur_yeux")) mCotes.hauteurYeux = LireFlottant(val, mCotes.hauteurYeux);
            }
        }

        mMeubles.Clear();
        const NkString txtMeubles = NkFile::ReadAllText(cheminMeubles);
        if (!txtMeubles.Empty()) {
            NkVector<NkString> lignes;
            DecouperLignes(txtMeubles, lignes);
            NkVector<NkString> ch;
            for (usize i = 0; i < lignes.Size(); ++i) {
                DecouperChamps(lignes[i], ';', ch);
                if (ch.Size() < 13) continue;
                MeubleHall m;
                m.id = ch[0];
                m.type = ch[1];
                m.posX = LireFlottant(ch[2]);
                m.posZ = LireFlottant(ch[3]);
                m.yawDeg = LireFlottant(ch[4]);
                m.taille = {LireFlottant(ch[5], 0.5f), LireFlottant(ch[6], 0.5f), LireFlottant(ch[7], 0.5f)};
                m.couleur = {LireFlottant(ch[8], 0.6f), LireFlottant(ch[9], 0.5f), LireFlottant(ch[10], 0.4f)};
                m.mobile = (LireEntier(ch[11], 1) != 0);
                m.etapeCible = LireEntier(ch[12], 0);
                mMeubles.PushBack(m);
            }
        }

        mMeublesInitiaux = mMeubles;
        logger.Infof("[VR47] Hall charge : %.2f m x %.2f m x %.2f m | %u meubles depuis fichier.\n",
                     mCotes.longueurX, mCotes.largeurZ, mCotes.hauteurY, static_cast<uint32>(mMeubles.Size()));
        return mMeubles.Size() >= 5;
    }

    bool HallPiece::SauvegarderArrangement(const char *cheminSauvegarde) const {
        NkString sortie;
        sortie.Append("# Sauvegarde de l'arrangement des meubles du hall VR-47\n", 56);
        char ligne[256];
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            const MeubleHall &m = mMeubles[i];
            const int n = NkSnprintf(
                ligne, sizeof(ligne),
                "%s ; %s ; %.3f ; %.3f ; %.1f ; %.3f ; %.3f ; %.3f ; %.2f ; %.2f ; %.2f ; %d ; %d\n",
                m.id.CStr(), m.type.CStr(), m.posX, m.posZ, m.yawDeg,
                m.taille.x, m.taille.y, m.taille.z,
                m.couleur.x, m.couleur.y, m.couleur.z,
                m.mobile ? 1 : 0, m.etapeCible);
            if (n > 0) {
                sortie.Append(ligne, static_cast<usize>(n));
            }
        }
        const bool ok = NkFile::WriteAllText(cheminSauvegarde, sortie.CStr());
        logger.Infof("[VR47] Sauvegarde arrangement -> %s : %s\n", cheminSauvegarde, ok ? "OK" : "ECHEC");
        return ok;
    }

    bool HallPiece::RechargerArrangement(const char *cheminSauvegarde) {
        const NkString txt = NkFile::ReadAllText(cheminSauvegarde);
        if (txt.Empty()) {
            logger.Warn("[VR47] Aucune sauvegarde trouvee dans {0}", cheminSauvegarde);
            return false;
        }
        NkVector<NkString> lignes;
        DecouperLignes(txt, lignes);
        NkVector<MeubleHall> nouveaux;
        NkVector<NkString> ch;
        for (usize i = 0; i < lignes.Size(); ++i) {
            DecouperChamps(lignes[i], ';', ch);
            if (ch.Size() < 13) continue;
            MeubleHall m;
            m.id = ch[0];
            m.type = ch[1];
            m.posX = LireFlottant(ch[2]);
            m.posZ = LireFlottant(ch[3]);
            m.yawDeg = LireFlottant(ch[4]);
            m.taille = {LireFlottant(ch[5], 0.5f), LireFlottant(ch[6], 0.5f), LireFlottant(ch[7], 0.5f)};
            m.couleur = {LireFlottant(ch[8], 0.6f), LireFlottant(ch[9], 0.5f), LireFlottant(ch[10], 0.4f)};
            m.mobile = (LireEntier(ch[11], 1) != 0);
            m.etapeCible = LireEntier(ch[12], 0);
            nouveaux.PushBack(m);
        }
        if (nouveaux.Empty()) return false;
        mMeubles = nouveaux;
        logger.Infof("[VR47] Arrangement recharge (%u meubles) depuis %s\n",
                     static_cast<uint32>(mMeubles.Size()), cheminSauvegarde);
        return true;
    }

    void HallPiece::ReinitialiserArrangementInitial() {
        mMeubles = mMeublesInitiaux;
    }

    bool HallPiece::VerifierIntegritePersistance(const char *cheminTemporaire) const {
        if (!cheminTemporaire || !*cheminTemporaire) return false;
        if (!SauvegarderArrangement(cheminTemporaire)) return false;

        HallPiece copie;
        copie.mCotes = mCotes;
        const bool okLecture = copie.RechargerArrangement(cheminTemporaire);
        if (!okLecture || copie.mMeubles.Size() != mMeubles.Size()) {
            return false;
        }
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            const MeubleHall &a = mMeubles[i];
            const MeubleHall &b = copie.mMeubles[i];
            if (!ChaineEgale(a.id, b.id.CStr()) || !ChaineEgale(a.type, b.type.CStr())) return false;
            if (NkAbs(a.posX - b.posX) > 1e-3f || NkAbs(a.posZ - b.posZ) > 1e-3f) return false;
            if (NkAbs(a.yawDeg - b.yawDeg) > 0.15f) return false;
            if (a.mobile != b.mobile || a.etapeCible != b.etapeCible) return false;
        }
        return true;
    }

    bool HallPiece::ObtenirCibleEtape(int32 numeroEtape, NkVec3f &posOut, NkString &nomOut) const {
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            const MeubleHall &m = mMeubles[i];
            if (m.etapeCible == numeroEtape) {
                // Point de rendez-vous à 0,85 m devant la façade du poste cible, ramené dans l'enceinte
                const float32 rad = m.yawDeg * NK_PI_F / 180.f;
                const float32 devantX = NkSin(rad);
                const float32 devantZ = NkCos(rad);
                const float32 recul = m.taille.z * 0.5f + 0.72f;
                const float32 demiX = mCotes.longueurX * 0.5f - 0.55f;
                const float32 demiZ = mCotes.largeurZ * 0.5f - 0.55f;
                posOut.x = NkClamp(m.posX + devantX * recul, -demiX, demiX);
                posOut.y = 0.0f;
                posOut.z = NkClamp(m.posZ + devantZ * recul, -demiZ, demiZ);

                if (numeroEtape == 1) nomOut = "1/3 Guichet d'accueil";
                else if (numeroEtape == 2) nomOut = "2/3 Tableau d'affichage";
                else if (numeroEtape == 3) nomOut = "3/3 Point d'eau";
                else nomOut = m.id;
                return true;
            }
        }
        return false;
    }

    int32 HallPiece::TrouverMeubleVise(const NkVec3f &origine, const NkVec3f &direction,
                                       float32 distMax, float32 &distImpactOut) const {
        int32 meilleur = -1;
        float32 meilleureDist = distMax;
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            if (!mMeubles[i].mobile) continue;
            float32 t = 0.f;
            if (RayonContreAABB(origine, direction, mMeubles[i].CalculerAABBMonde(), meilleureDist, t)) {
                meilleureDist = t;
                meilleur = static_cast<int32>(i);
            }
        }
        distImpactOut = meilleureDist;
        return meilleur;
    }

    bool HallPiece::PositionEstLibrePourMeuble(int32 indexIgnore, const NkAABB &boite) const {
        const float32 demiX = mCotes.longueurX * 0.5f - 0.05f;
        const float32 demiZ = mCotes.largeurZ * 0.5f - 0.05f;
        if (boite.min.x < -demiX || boite.max.x > demiX || boite.min.z < -demiZ || boite.max.z > demiZ) {
            return false;
        }
        const float32 ps = mCotes.pilierSection * 0.5f;
        const NkAABB p1{{mCotes.pilier1X - ps, 0.f, mCotes.pilier1Z - ps},
                        {mCotes.pilier1X + ps, mCotes.hauteurY, mCotes.pilier1Z + ps}};
        const NkAABB p2{{mCotes.pilier2X - ps, 0.f, mCotes.pilier2Z - ps},
                        {mCotes.pilier2X + ps, mCotes.hauteurY, mCotes.pilier2Z + ps}};
        if (ChevauchementXZ(boite, p1, 0.03f) || ChevauchementXZ(boite, p2, 0.03f)) {
            return false;
        }
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            if (static_cast<int32>(i) == indexIgnore) continue;
            if (ChevauchementXZ(boite, mMeubles[i].CalculerAABBMonde(), 0.02f)) {
                return false;
            }
        }
        return true;
    }

    bool HallPiece::DeplacerMeuble(int32 indexMeuble, float32 nouvX, float32 nouvZ, float32 deltaYawDeg) {
        if (indexMeuble < 0 || static_cast<usize>(indexMeuble) >= mMeubles.Size()) return false;
        MeubleHall cand = mMeubles[static_cast<usize>(indexMeuble)];
        if (!cand.mobile) return false;
        cand.posX = nouvX;
        cand.posZ = nouvZ;
        cand.yawDeg += deltaYawDeg;
        if (!PositionEstLibrePourMeuble(indexMeuble, cand.CalculerAABBMonde())) {
            return false;
        }
        mMeubles[static_cast<usize>(indexMeuble)] = cand;
        return true;
    }

    bool HallPiece::PositionVisiteurValide(float32 x, float32 z, float32 r) const {
        const float32 demiX = mCotes.longueurX * 0.5f - r;
        const float32 demiZ = mCotes.largeurZ * 0.5f - r;
        if (x < -demiX || x > demiX || z < -demiZ || z > demiZ) return false;

        const NkAABB boiteJoueur{{x - r, 0.f, z - r}, {x + r, 1.8f, z + r}};
        const float32 ps = mCotes.pilierSection * 0.5f;
        const NkAABB p1{{mCotes.pilier1X - ps, 0.f, mCotes.pilier1Z - ps},
                        {mCotes.pilier1X + ps, mCotes.hauteurY, mCotes.pilier1Z + ps}};
        const NkAABB p2{{mCotes.pilier2X - ps, 0.f, mCotes.pilier2Z - ps},
                        {mCotes.pilier2X + ps, mCotes.hauteurY, mCotes.pilier2Z + ps}};
        if (ChevauchementXZ(boiteJoueur, p1, 0.0f) || ChevauchementXZ(boiteJoueur, p2, 0.0f)) return false;

        for (usize i = 0; i < mMeubles.Size(); ++i) {
            if (ChevauchementXZ(boiteJoueur, mMeubles[i].CalculerAABBMonde(), 0.0f)) {
                return false;
            }
        }
        return true;
    }

    bool HallPiece::AppliquerPerturbationProtocole(bool fermerPassageChaises) {
        for (usize i = 0; i < mMeubles.Size(); ++i) {
            if (ChaineEgale(mMeubles[i].id, "chaise_2")) {
                const float32 cibleX = fermerPassageChaises ? -0.60f : -0.25f;
                const float32 cibleZ = (i < mMeublesInitiaux.Size()) ? mMeublesInitiaux[i].posZ : -0.35f;
                return DeplacerMeuble(static_cast<int32>(i), cibleX, cibleZ, 0.f);
            }
        }
        return false;
    }

    bool HallPiece::SegmentCoupeObstacleAcoustique(const NkVec3f &a, const NkVec3f &b) const {
        const NkVec3f dir = b - a;
        const float32 dist = dir.Len();
        if (dist <= 1e-4f) {
            return false;
        }
        const NkVec3f dirNorm = dir * (1.0f / dist);
        float32 tHit = 0.f;

        const float32 ps = mCotes.pilierSection * 0.5f;
        const NkAABB p1{{mCotes.pilier1X - ps, 0.f, mCotes.pilier1Z - ps},
                        {mCotes.pilier1X + ps, mCotes.hauteurY, mCotes.pilier1Z + ps}};
        const NkAABB p2{{mCotes.pilier2X - ps, 0.f, mCotes.pilier2Z - ps},
                        {mCotes.pilier2X + ps, mCotes.hauteurY, mCotes.pilier2Z + ps}};
        if (RayonContreAABB(a, dirNorm, p1, dist, tHit) ||
            RayonContreAABB(a, dirNorm, p2, dist, tHit)) {
            return true;
        }

        for (usize i = 0; i < mMeubles.Size(); ++i) {
            // Seuls les meubles hauts (>= 1,00 m : guichet, tableau, fontaine) occultent significativement la voix/balise
            if (mMeubles[i].taille.y < 1.00f) {
                continue;
            }
            if (RayonContreAABB(a, dirNorm, mMeubles[i].CalculerAABBMonde(), dist, tHit)) {
                return true;
            }
        }
        return false;
    }

    void HallPiece::SoumettreGeometrie(NkRender3D *r3d, NkMeshSystem *meshes,
                                       int32 indexSurvole, int32 indexSaisi,
                                       int32 etapeActive, float32 tempsAnim,
                                       bool activerInstancing) const {
        const NkMeshHandle cube = meshes->GetCube();
        const NkMeshHandle plan = meshes->GetPlane();
        const NkMeshHandle sphere = meshes->GetSphere();

        const float32 Lx = mCotes.longueurX;
        const float32 Lz = mCotes.largeurZ;
        const float32 Hy = mCotes.hauteurY;
        const float32 ep = mCotes.epaisseurMur;
        const float32 demiX = Lx * 0.5f;
        const float32 demiZ = Lz * 0.5f;

        // ── 1. Sol du hall (plan à y = 0) + tapis d'accueil central ──────────
        {
            NkDrawCall3D sol;
            sol.mesh = plan;
            sol.transform = NkMat4f::Translate({0.f, 0.f, 0.f}) * NkMat4f::Scale({Lx, 1.f, Lz});
            sol.aabb = {{-demiX, -0.02f, -demiZ}, {demiX, 0.02f, demiZ}};
            sol.tint = {0.48f, 0.46f, 0.42f};
            sol.roughness = 0.85f;
            sol.castShadow = false;
            r3d->Submit(sol);
        }
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({0.f, 0.003f, 2.35f}) * NkMat4f::Scale({1.80f, 0.006f, 2.20f}),
                       {0.25f, 0.34f, 0.44f}, 0.90f, 0.0f, false);

        // Plafond (sans projeter d'ombre pour laisser entrer l'éclairage directionnel du simulateur)
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({0.f, Hy + ep * 0.5f, 0.f}) * NkMat4f::Scale({Lx + ep * 2.f, ep, Lz + ep * 2.f}),
                       {0.84f, 0.83f, 0.80f}, 0.90f, 0.0f, false);

        // Lots instanciés localisés spatialement (S4 — Chapitre 16 Leviers 1 & 2) :
        // garder des NkAABB locales par sous-ensemble préserve l'élimination hors champ (frustum culling)
        // tout en regroupant les 27 pavés répétitifs d'architecture/mètre + les 18 pieds de meubles.
        NkDrawCallInstanced lotBandeauxPlafond;
        lotBandeauxPlafond.mesh = cube;
        lotBandeauxPlafond.aabb = NkAABB::Empty();

        NkDrawCallInstanced lotVitragesOuest;
        lotVitragesOuest.mesh = cube;
        lotVitragesOuest.aabb = NkAABB::Empty();

        NkDrawCallInstanced lotMetreEtalon;
        lotMetreEtalon.mesh = cube;
        lotMetreEtalon.aabb = NkAABB::Empty();

        auto ajouterAuLotLocal = [&](NkDrawCallInstanced &lot, const NkMat4f &mat, const NkVec3f &col,
                                     float32 rugosite, float32 metallique, bool ombreFallback) {
            if (activerInstancing) {
                lot.transforms.PushBack(mat);
                lot.tints.PushBack(col);
                lot.aabb.Merge(NkAABB::Unit().Transformed(mat));
            } else {
                SoumettreBoite(r3d, cube, mat, col, rugosite, metallique, ombreFallback);
            }
        };

        // Quatre bandeaux lumineux au plafond (repères visuels de perspective)
        for (int lx = -1; lx <= 1; lx += 2) {
            for (int lz = -1; lz <= 1; lz += 2) {
                ajouterAuLotLocal(
                    lotBandeauxPlafond,
                    NkMat4f::Translate({lx * 2.40f, Hy - 0.02f, lz * 1.80f}) * NkMat4f::Scale({1.20f, 0.04f, 0.24f}),
                    {0.96f, 0.95f, 0.90f}, 0.25f, 0.0f, false);
            }
        }

        // ── 2. Murs aux cotes exactes + encadrement de la porte d'entrée (+Z) ─
        const NkVec3f teinteMurFond = {0.75f, 0.73f, 0.69f};
        const NkVec3f teinteMurCote = {0.69f, 0.72f, 0.76f};
        // Mur du fond (-Z)
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({0.f, Hy * 0.5f, -demiZ - ep * 0.5f}) * NkMat4f::Scale({Lx + ep * 2.f, Hy, ep}),
                       teinteMurFond, 0.78f, 0.0f, false);
        // Murs latéraux (-X et +X)
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({-demiX - ep * 0.5f, Hy * 0.5f, 0.f}) * NkMat4f::Scale({ep, Hy, Lz}),
                       teinteMurCote, 0.78f, 0.0f, false);
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({demiX + ep * 0.5f, Hy * 0.5f, 0.f}) * NkMat4f::Scale({ep, Hy, Lz}),
                       teinteMurCote, 0.78f, 0.0f, false);

        // Mur d'entrée (+Z) découpé autour de la porte (porteLargeur x porteHauteur)
        const float32 gPorte = mCotes.porteX - mCotes.porteLargeur * 0.5f;
        const float32 dPorte = mCotes.porteX + mCotes.porteLargeur * 0.5f;
        const float32 largGauche = gPorte - (-demiX);
        const float32 largDroite = demiX - dPorte;
        const float32 zEntree = demiZ + ep * 0.5f;
        if (largGauche > 0.05f) {
            SoumettreBoite(r3d, cube,
                           NkMat4f::Translate({-demiX + largGauche * 0.5f, Hy * 0.5f, zEntree})
                               * NkMat4f::Scale({largGauche, Hy, ep}),
                           teinteMurFond, 0.78f, 0.0f, false);
        }
        if (largDroite > 0.05f) {
            SoumettreBoite(r3d, cube,
                           NkMat4f::Translate({dPorte + largDroite * 0.5f, Hy * 0.5f, zEntree})
                               * NkMat4f::Scale({largDroite, Hy, ep}),
                           teinteMurFond, 0.78f, 0.0f, false);
        }
        const float32 hLinteau = Hy - mCotes.porteHauteur;
        if (hLinteau > 0.05f) {
            SoumettreBoite(r3d, cube,
                           NkMat4f::Translate({mCotes.porteX, mCotes.porteHauteur + hLinteau * 0.5f, zEntree})
                               * NkMat4f::Scale({mCotes.porteLargeur, hLinteau, ep}),
                           teinteMurFond, 0.78f, 0.0f, false);
        }
        // Vantail vitré de la porte d'entrée (plaqué à +5 mm sans Z-fighting)
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({mCotes.porteX, mCotes.porteHauteur * 0.5f, demiZ - 0.015f})
                           * NkMat4f::Scale({mCotes.porteLargeur, mCotes.porteHauteur, 0.02f}),
                       {0.36f, 0.52f, 0.64f}, 0.30f, 0.1f, false);

        // Baies vitrées sur le mur gauche (-X, avancées de 5 mm vers l'intérieur)
        for (int w = -1; w <= 1; ++w) {
            ajouterAuLotLocal(
                lotVitragesOuest,
                NkMat4f::Translate({-demiX + 0.015f, 1.65f, w * 2.15f})
                    * NkMat4f::Scale({0.02f, 1.25f, 1.45f}),
                {0.52f, 0.76f, 0.92f}, 0.25f, 0.1f, false);
        }

        // Deux piliers porteurs intérieurs aux cotes exactes (conservés en SoumettreBoite pour ombres portées)
        const float32 ps = mCotes.pilierSection;
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({mCotes.pilier1X, Hy * 0.5f, mCotes.pilier1Z}) * NkMat4f::Scale({ps, Hy, ps}),
                       {0.62f, 0.61f, 0.58f}, 0.75f, 0.0f, true);
        SoumettreBoite(r3d, cube,
                       NkMat4f::Translate({mCotes.pilier2X, Hy * 0.5f, mCotes.pilier2Z}) * NkMat4f::Scale({ps, Hy, ps}),
                       {0.62f, 0.61f, 0.58f}, 0.75f, 0.0f, true);

        // ── 3. MÈTRE VIRTUEL ÉTALON DE 1,00 m (10 segments de 0,10 m = 1,000 m) ─
        // Règle horizontale posée au sol + pige verticale de 1,00 m graduée tous les 10 cm
        // Regroupée dans lotMetreEtalon (NkAABB locale 1,15 x 1,05 x 0,10 m) : économise 20 ordres/œil
        // et 40 passes de cascades d'ombres inutiles sur des graduations de 4 cm au sol.
        for (int seg = 0; seg < 10; ++seg) {
            const bool pair = (seg % 2 == 0);
            const NkVec3f colRegle = pair ? NkVec3f{0.96f, 0.82f, 0.12f} : NkVec3f{0.14f, 0.14f, 0.16f};
            const float32 xSeg = mCotes.metreX - 0.45f + static_cast<float32>(seg) * 0.10f;
            ajouterAuLotLocal(
                lotMetreEtalon,
                NkMat4f::Translate({xSeg, 0.02f, mCotes.metreZ}) * NkMat4f::Scale({0.10f, 0.04f, 0.08f}),
                colRegle, 0.45f, 0.0f, true);

            const float32 ySeg = 0.05f + static_cast<float32>(seg) * 0.10f;
            ajouterAuLotLocal(
                lotMetreEtalon,
                NkMat4f::Translate({mCotes.metreX - 0.56f, ySeg, mCotes.metreZ})
                    * NkMat4f::Scale({0.05f, 0.10f, 0.05f}),
                colRegle, 0.45f, 0.0f, true);
        }

        // ── 4. Mobilier chargé depuis fichier (>= 5 objets saisissables) ─────
        NkDrawCallInstanced lotPieds;
        lotPieds.mesh = cube;
        lotPieds.aabb = NkAABB::Empty();

        auto ajouterElementStructure = [&](const NkMat4f &mat, const NkVec3f &col) {
            if (activerInstancing) {
                lotPieds.transforms.PushBack(mat);
                lotPieds.tints.PushBack(col);
                lotPieds.aabb.Merge(NkAABB::Unit().Transformed(mat));
            } else {
                SoumettreBoite(r3d, cube, mat, col, 0.60f, 0.05f, true);
            }
        };

        for (usize i = 0; i < mMeubles.Size(); ++i) {
            const MeubleHall &m = mMeubles[i];
            const bool estSaisi = (static_cast<int32>(i) == indexSaisi);
            const bool estSurvole = (static_cast<int32>(i) == indexSurvole);

            NkVec3f col = m.couleur;
            if (estSaisi) {
                col = {0.98f, 0.62f, 0.14f};
            } else if (estSurvole) {
                col = {NkClamp(col.x + 0.22f, 0.f, 1.f),
                       NkClamp(col.y + 0.22f, 0.f, 1.f),
                       NkClamp(col.z + 0.22f, 0.f, 1.f)};
            }

            const NkMat4f base = NkMat4f::Translate({m.posX, 0.f, m.posZ})
                               * NkMat4f::RotationY(NkAngle::FromDeg(m.yawDeg));
            const float32 sx = m.taille.x;
            const float32 sy = m.taille.y;
            const float32 sz = m.taille.z;

            if (ChaineEgale(m.type, "comptoir")) {
                // Guichet d'accueil : corps + plateau supérieur débordant + bandeau d'accueil
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, (sy - 0.06f) * 0.5f, 0.f})
                                    * NkMat4f::Scale({sx - 0.06f, sy - 0.06f, sz - 0.08f}),
                               col, 0.60f, 0.0f, true);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, sy - 0.03f, 0.03f})
                                    * NkMat4f::Scale({sx, 0.06f, sz}),
                               {0.82f, 0.72f, 0.56f}, 0.40f, 0.0f, true);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, sy * 0.65f, sz * 0.5f - 0.02f})
                                    * NkMat4f::Scale({sx * 0.75f, 0.22f, 0.03f}),
                               {0.16f, 0.42f, 0.68f}, 0.35f, 0.0f, false);
            } else if (ChaineEgale(m.type, "panneau")) {
                // Tableau d'affichage sur deux montants métalliques + surface + affiches
                const float32 dx = sx * 0.5f - 0.04f;
                ajouterElementStructure(base * NkMat4f::Translate({-dx, sy * 0.5f, 0.f}) * NkMat4f::Scale({0.05f, sy, 0.06f}),
                                        {0.25f, 0.26f, 0.28f});
                ajouterElementStructure(base * NkMat4f::Translate({ dx, sy * 0.5f, 0.f}) * NkMat4f::Scale({0.05f, sy, 0.06f}),
                                        {0.25f, 0.26f, 0.28f});
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, sy - 0.48f, 0.f}) * NkMat4f::Scale({sx - 0.06f, 0.92f, 0.05f}),
                               col, 0.65f, 0.0f, true);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({-0.28f, sy - 0.44f, 0.032f}) * NkMat4f::Scale({0.34f, 0.44f, 0.01f}),
                               {0.94f, 0.93f, 0.88f}, 0.80f, 0.0f, false);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({ 0.26f, sy - 0.50f, 0.032f}) * NkMat4f::Scale({0.38f, 0.36f, 0.01f}),
                               {0.95f, 0.84f, 0.42f}, 0.80f, 0.0f, false);
            } else if (ChaineEgale(m.type, "fontaine")) {
                // Point d'eau : colonne basse + bonbonne bleue supérieure
                const float32 hColonne = sy * 0.68f;
                const float32 hBonbonne = sy - hColonne;
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, hColonne * 0.5f, 0.f}) * NkMat4f::Scale({sx, hColonne, sz}),
                               {0.86f, 0.88f, 0.90f}, 0.40f, 0.1f, true);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, hColonne + hBonbonne * 0.5f, 0.f})
                                    * NkMat4f::Scale({sx * 0.68f, hBonbonne, sz * 0.68f}),
                               col, 0.20f, 0.1f, true);
            } else if (ChaineEgale(m.type, "chaise")) {
                const float32 hAssise = 0.44f;
                const float32 dx = sx * 0.5f - 0.03f;
                const float32 dz = sz * 0.5f - 0.03f;
                const NkVec3f colPied = {0.22f, 0.22f, 0.24f};
                ajouterElementStructure(base * NkMat4f::Translate({-dx, hAssise * 0.5f, -dz}) * NkMat4f::Scale({0.045f, hAssise, 0.045f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({ dx, hAssise * 0.5f, -dz}) * NkMat4f::Scale({0.045f, hAssise, 0.045f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({-dx, hAssise * 0.5f,  dz}) * NkMat4f::Scale({0.045f, hAssise, 0.045f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({ dx, hAssise * 0.5f,  dz}) * NkMat4f::Scale({0.045f, hAssise, 0.045f}), colPied);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, hAssise + 0.02f, 0.f}) * NkMat4f::Scale({sx, 0.04f, sz}),
                               col, 0.55f, 0.0f, true);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, hAssise + (sy - hAssise) * 0.5f, -dz})
                                    * NkMat4f::Scale({sx, sy - hAssise, 0.045f}),
                               col, 0.55f, 0.0f, true);
            } else {
                // Banc ou table : plateau supérieur + 4 pieds aux coins
                const float32 epPlat = 0.05f;
                const float32 hPied = sy - epPlat;
                const float32 dx = sx * 0.5f - 0.04f;
                const float32 dz = sz * 0.5f - 0.04f;
                const NkVec3f colPied = {0.26f, 0.20f, 0.14f};
                ajouterElementStructure(base * NkMat4f::Translate({-dx, hPied * 0.5f, -dz}) * NkMat4f::Scale({0.06f, hPied, 0.06f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({ dx, hPied * 0.5f, -dz}) * NkMat4f::Scale({0.06f, hPied, 0.06f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({-dx, hPied * 0.5f,  dz}) * NkMat4f::Scale({0.06f, hPied, 0.06f}), colPied);
                ajouterElementStructure(base * NkMat4f::Translate({ dx, hPied * 0.5f,  dz}) * NkMat4f::Scale({0.06f, hPied, 0.06f}), colPied);
                SoumettreBoite(r3d, cube,
                               base * NkMat4f::Translate({0.f, sy - epPlat * 0.5f, 0.f}) * NkMat4f::Scale({sx, epPlat, sz}),
                               col, 0.55f, 0.0f, true);
            }

            // Balise lumineuse au-dessus de la destination active (1=Guichet, 2=Tableau, 3=Point d'eau)
            if (m.etapeCible > 0) {
                const bool active = (m.etapeCible == etapeActive);
                const float32 osc = active ? (0.08f * NkSin(tempsAnim * 3.5f)) : 0.0f;
                const NkVec3f colBalise = active ? NkVec3f{0.18f, 0.95f, 0.42f} : NkVec3f{0.40f, 0.58f, 0.72f};
                const float32 diam = active ? 0.22f : 0.13f;
                SoumettreBoite(r3d, sphere,
                               NkMat4f::Translate({m.posX, sy + 0.35f + osc, m.posZ})
                                   * NkMat4f::Scale({diam, diam, diam}),
                               colBalise, 0.20f, 0.0f, false);
            }
        }

        if (activerInstancing) {
            if (!lotBandeauxPlafond.transforms.Empty()) r3d->SubmitInstanced(lotBandeauxPlafond);
            if (!lotVitragesOuest.transforms.Empty())   r3d->SubmitInstanced(lotVitragesOuest);
            if (!lotMetreEtalon.transforms.Empty())     r3d->SubmitInstanced(lotMetreEtalon);
            if (!lotPieds.transforms.Empty())           r3d->SubmitInstanced(lotPieds);
        }
    }

} // namespace vr47
