// =============================================================================
// src/interface/GuideVirtuel.cpp — Guide virtuel VR-47, panneau spatial 3D,
// tracés comparés au sol (guide vs visiteur) et export CSV (zéro STL).
// =============================================================================
#include "interface/GuideVirtuel.h"

#include "NKFileSystem/NkFile.h"
#include "NKLogger/NkLog.h"

#include <cstdio>

namespace vr47 {

    using namespace nkentseu;
    using namespace nkentseu::math;
    using namespace nkentseu::renderer;

    namespace {

        constexpr float32 kPi = 3.14159265358979323846f;
        constexpr float32 kDeuxPi = 6.28318530717958647692f;

        static float32 NormaliserAnglePi(float32 a) {
            while (a > kPi)  a -= kDeuxPi;
            while (a < -kPi) a += kDeuxPi;
            return a;
        }

        static float32 InterpolerAngleRad(float32 actuel, float32 cible, float32 facteur) {
            const float32 diff = NormaliserAnglePi(cible - actuel);
            return NormaliserAnglePi(actuel + diff * NkClamp(facteur, 0.f, 1.f));
        }

        static void SoumettreBoiteGuide(NkRender3D *r3d,
                                        NkMeshHandle mesh,
                                        const NkMat4f &base,
                                        const NkVec3f &posLocale,
                                        const NkVec3f &echelle,
                                        const NkVec3f &couleur,
                                        float32 rugosite = 0.55f,
                                        bool ombre = true) {
            NkDrawCall3D dc;
            dc.mesh = mesh;
            dc.transform = base * NkMat4f::Translate(posLocale) * NkMat4f::Scale(echelle);
            const NkVec4f pMonde = base * NkVec4f(posLocale.x, posLocale.y, posLocale.z, 1.f);
            const float32 r = NkMax(echelle.x, NkMax(echelle.y, echelle.z)) * 0.85f + 0.10f;
            dc.aabb = {{pMonde.x - r, pMonde.y - r, pMonde.z - r},
                       {pMonde.x + r, pMonde.y + r, pMonde.z + r}};
            dc.tint = couleur;
            dc.roughness = rugosite;
            dc.metallic = 0.06f;
            dc.castShadow = ombre;
            r3d->Submit(dc);
        }

        static void SoumettreRubanTraceSol(NkRender3D *r3d,
                                           NkMeshHandle cube,
                                           const NkVector<NkVec3f> &trace,
                                           float32 hauteurY,
                                           float32 largeurRuban,
                                           const NkVec3f &couleur) {
            if (trace.Size() < 2u) {
                return;
            }
            for (usize i = 0; i + 1u < trace.Size(); ++i) {
                const NkVec3f a = trace[i];
                const NkVec3f b = trace[i + 1u];
                const float32 dx = b.x - a.x;
                const float32 dz = b.z - a.z;
                const float32 len = NkSqrt(dx * dx + dz * dz);
                if (len < 0.015f) {
                    continue;
                }
                const float32 yaw = NkAtan2(dx, dz);
                const NkVec3f mid = {(a.x + b.x) * 0.5f, hauteurY, (a.z + b.z) * 0.5f};

                NkDrawCall3D dc;
                dc.mesh = cube;
                dc.transform = NkMat4f::Translate(mid) *
                               NkMat4f::RotationY(NkAngle::FromRad(yaw)) *
                               NkMat4f::Scale({largeurRuban, 0.010f, len + 0.02f});
                const float32 r = len * 0.5f + 0.08f;
                dc.aabb = {{mid.x - r, 0.f, mid.z - r}, {mid.x + r, 0.06f, mid.z + r}};
                dc.tint = couleur;
                dc.roughness = 0.35f;
                dc.metallic = 0.05f;
                dc.castShadow = false;
                r3d->Submit(dc);
            }
        }

    } // namespace

    void GuideVirtuel::Initialiser(const HallPiece &hall, GrilleNavigation &grille) {
        const CotesHall &c = hall.Cotes();
        mPosition = {c.departGuideX, 0.f, c.departGuideZ};
        // Au repos initial, le guide fait face au visiteur situé à departVisiteur
        const float32 dx = c.departVisiteurX - mPosition.x;
        const float32 dz = c.departVisiteurZ - mPosition.z;
        mYawRad = NkAtan2(dx, dz);

        mEtat = EtatGuide::ATTENTE_DEPART;
        mEtapeCourante = 1;
        mTraceGuide.Clear();
        mTraceVisiteur.Clear();
        mCheminCourant.Clear();
        mIndexNoeudSuivant = 0u;

        grille.ReconstruireDepuisPiece(hall);
        PlanifierVersEtape(1, hall, grille);
    }

    bool GuideVirtuel::PlanifierVersEtape(int32 numeroEtape,
                                          const HallPiece &hall,
                                          GrilleNavigation &grille) {
        NkVec3f cible = {0.f, 0.f, 0.f};
        NkString nom;
        if (!hall.ObtenirCibleEtape(numeroEtape, cible, nom)) {
            return false;
        }
        mCibleEtape = cible;
        mNomDestination = nom;

        if (!grille.CalculerCheminAStar(mPosition, mCibleEtape, mCheminCourant) ||
            mCheminCourant.Size() < 2u) {
            mIndexNoeudSuivant = 0u;
            return false;
        }
        mIndexNoeudSuivant = 1u;
        return true;
    }

    void GuideVirtuel::DemarrerVisiteGuidee(const HallPiece &hall,
                                            GrilleNavigation &grille,
                                            AudioSpatial *audio,
                                            const NkVec3f &posVisiteurMonde) {
        const CotesHall &c = hall.Cotes();
        mPosition = {c.departGuideX, 0.f, c.departGuideZ};
        mEtapeCourante = 1;
        mTempsTotalSec = 0.f;
        mChronoEtapeCouranteSec = 0.f;
        mTempsEtapesSec[0] = 0.f;
        mTempsEtapesSec[1] = 0.f;
        mTempsEtapesSec[2] = 0.f;
        mDistanceGuideM = 0.f;
        mDistanceVisiteurM = 0.f;
        mNbAttentesGuide = 0u;
        mNbRecalculsDynamiques = 0u;
        mEssaiDejaExporte = false;
        ++mNumeroEssaiSession;

        mTraceGuide.Clear();
        mTraceVisiteur.Clear();
        mTraceGuide.PushBack(mPosition);
        mTraceVisiteur.PushBack({posVisiteurMonde.x, 0.f, posVisiteurMonde.z});

        grille.ReconstruireDepuisPiece(hall);
        if (PlanifierVersEtape(1, hall, grille)) {
            mEtat = EtatGuide::EN_MARCHE;
        } else {
            mEtat = EtatGuide::CHEMIN_BLOQUE;
        }

        if (audio) {
            audio->JouerSonSpatial3D(TypeSonVR47::DEPART_VISITE, {mPosition.x, 1.45f, mPosition.z}, 0.75f);
        }

        logger.Infof("[VR47/Guide] Visite #%u demarree -> Etape 1 (%s) | grille=%.1f us | A*=%.1f us (%u->%u noeuds)\n",
                     mNumeroEssaiSession, mNomDestination.CStr(),
                     grille.DernierTempsGrilleUs(), grille.DernierTempsAStarUs(),
                     grille.DernierNbNoeudsBruts(), grille.DernierNbNoeudsLisses());
    }

    void GuideVirtuel::NotifierModificationPiece(const HallPiece &hall, GrilleNavigation &grille) {
        grille.ReconstruireDepuisPiece(hall);
        ++mNbRecalculsDynamiques;

        if (mEtat == EtatGuide::TERMINE) {
            return;
        }
        const bool ok = PlanifierVersEtape(mEtapeCourante, hall, grille);
        if (!ok && (mEtat == EtatGuide::EN_MARCHE || mEtat == EtatGuide::ATTENTE_VISITEUR)) {
            mEtat = EtatGuide::CHEMIN_BLOQUE;
        } else if (ok && mEtat == EtatGuide::CHEMIN_BLOQUE) {
            mEtat = EtatGuide::EN_MARCHE;
        }

        logger.Infof("[VR47/Guide] Recalcul dynamique #%u (etape %d) : grille=%.1f us, A*=%.1f us, chemin=%s (%u noeuds lisses)\n",
                     mNbRecalculsDynamiques, mEtapeCourante,
                     grille.DernierTempsGrilleUs(), grille.DernierTempsAStarUs(),
                     ok ? "OK" : "BLOQUE", grille.DernierNbNoeudsLisses());
    }

    void GuideVirtuel::EnregistrerPointTrace(NkVector<NkVec3f> &trace,
                                             const NkVec3f &pos,
                                             float32 &cumulDistM) {
        const NkVec3f pSol = {pos.x, 0.f, pos.z};
        if (trace.Empty()) {
            trace.PushBack(pSol);
            return;
        }
        const NkVec3f dernier = trace[trace.Size() - 1u];
        const float32 dx = pSol.x - dernier.x;
        const float32 dz = pSol.z - dernier.z;
        const float32 dist = NkSqrt(dx * dx + dz * dz);
        if (dist >= 0.18f) {
            cumulDistM += dist;
            trace.PushBack(pSol);
        }
    }

    void GuideVirtuel::MettreAJour(float32 dtSec,
                                   const NkVec3f &posVisiteurMonde,
                                   const HallPiece &hall,
                                   GrilleNavigation &grille,
                                   AudioSpatial *audio,
                                   const char *nomModeLocomotion) {
        const float32 dt = NkClamp(dtSec, 0.f, 0.1f);
        const float32 dxVis = posVisiteurMonde.x - mPosition.x;
        const float32 dzVis = posVisiteurMonde.z - mPosition.z;
        mDerniereDistVisiteurM = NkSqrt(dxVis * dxVis + dzVis * dzVis);

        const bool visiteEnCours = (mEtat == EtatGuide::EN_MARCHE ||
                                    mEtat == EtatGuide::ATTENTE_VISITEUR ||
                                    mEtat == EtatGuide::PAUSE_ETAPE ||
                                    mEtat == EtatGuide::CHEMIN_BLOQUE);

        if (audio) {
            audio->MettreAJourBaliseGuide(mPosition, mEtat == EtatGuide::EN_MARCHE || mEtat == EtatGuide::ATTENTE_VISITEUR);
        }

        if (!visiteEnCours) {
            // Au repos ou terminé : regarde doucement vers le visiteur
            if (mDerniereDistVisiteurM > 0.10f) {
                const float32 yawVersVisiteur = NkAtan2(dxVis, dzVis);
                mYawRad = InterpolerAngleRad(mYawRad, yawVersVisiteur, dt * 4.0f);
            }
            return;
        }

        mTempsTotalSec += dt;
        mChronoEtapeCouranteSec += dt;
        EnregistrerPointTrace(mTraceVisiteur, posVisiteurMonde, mDistanceVisiteurM);

        if (mEtat == EtatGuide::CHEMIN_BLOQUE) {
            if (mDerniereDistVisiteurM > 0.10f) {
                mYawRad = InterpolerAngleRad(mYawRad, NkAtan2(dxVis, dzVis), dt * 5.0f);
            }
            return;
        }

        if (mEtat == EtatGuide::PAUSE_ETAPE) {
            mMinuteurPauseSec -= dt;
            if (mDerniereDistVisiteurM > 0.10f) {
                mYawRad = InterpolerAngleRad(mYawRad, NkAtan2(dxVis, dzVis), dt * 6.0f);
            }
            if (mMinuteurPauseSec <= 0.f) {
                ++mEtapeCourante;
                mChronoEtapeCouranteSec = 0.f;
                if (mEtapeCourante > 3) {
                    mEtat = EtatGuide::TERMINE;
                    mAfficherTracesSol = true;
                    if (audio) {
                        audio->JouerSonSpatial3D(TypeSonVR47::VISITE_TERMINEE,
                                                 {mPosition.x, 1.50f, mPosition.z}, 0.85f);
                        audio->MettreAJourBaliseGuide(mPosition, false);
                    }
                    if (!mEssaiDejaExporte) {
                        mEssaiDejaExporte = true;
                        ExporterLigneEssaiCSV("docs/data/passations_essais_dev.csv", "DEV_AUTO", nomModeLocomotion);
                    }
                    logger.Infof("[VR47/Guide] Parcours termine en %.2f s | distGuide=%.2f m | distVisiteur=%.2f m | attentes=%u\n",
                                 mTempsTotalSec, mDistanceGuideM, mDistanceVisiteurM, mNbAttentesGuide);
                } else if (PlanifierVersEtape(mEtapeCourante, hall, grille)) {
                    mEtat = EtatGuide::EN_MARCHE;
                } else {
                    mEtat = EtatGuide::CHEMIN_BLOQUE;
                }
            }
            return;
        }

        if (mEtat == EtatGuide::ATTENTE_VISITEUR) {
            // Le guide s'est arrêté et s'oriente vers le visiteur jusqu'à ce qu'il se rapproche
            if (mDerniereDistVisiteurM > 0.10f) {
                const float32 yawVersVisiteur = NkAtan2(dxVis, dzVis);
                mYawRad = InterpolerAngleRad(mYawRad, yawVersVisiteur, dt * 6.5f);
            }
            if (mDerniereDistVisiteurM <= mSeuilRepriseM) {
                mEtat = EtatGuide::EN_MARCHE;
            }
            return;
        }

        // État EN_MARCHE : vérifier d'abord si le visiteur a pris trop de retard
        if (mDerniereDistVisiteurM > mSeuilAttenteM) {
            mEtat = EtatGuide::ATTENTE_VISITEUR;
            ++mNbAttentesGuide;
            if (audio) {
                audio->JouerSonSpatial3D(TypeSonVR47::APPEL_ATTENTE_GUIDE,
                                         {mPosition.x, 1.50f, mPosition.z}, 0.72f);
            }
            return;
        }

        if (mIndexNoeudSuivant >= mCheminCourant.Size()) {
            // Étape atteinte !
            if (mEtapeCourante >= 1 && mEtapeCourante <= 3) {
                mTempsEtapesSec[mEtapeCourante - 1] = mChronoEtapeCouranteSec;
            }
            EnregistrerPointTrace(mTraceGuide, mPosition, mDistanceGuideM);
            if (audio) {
                audio->JouerSonSpatial3D(TypeSonVR47::ETAPE_ATTEINTE,
                                         {mCibleEtape.x, 1.30f, mCibleEtape.z}, 0.80f);
            }
            mEtat = EtatGuide::PAUSE_ETAPE;
            mMinuteurPauseSec = 1.10f;
            logger.Infof("[VR47/Guide] Etape %d (%s) atteinte en %.2f s\n",
                         mEtapeCourante, mNomDestination.CStr(), mChronoEtapeCouranteSec);
            return;
        }

        // Avancée fluide le long du segment lissé courant
        float32 budgetPas = mVitesseMarcheMps * dt;
        while (budgetPas > 1e-5f && mIndexNoeudSuivant < mCheminCourant.Size()) {
            const NkVec3f cible = mCheminCourant[mIndexNoeudSuivant];
            const float32 dx = cible.x - mPosition.x;
            const float32 dz = cible.z - mPosition.z;
            const float32 dist = NkSqrt(dx * dx + dz * dz);

            if (dist <= 0.05f) {
                mPosition.x = cible.x;
                mPosition.z = cible.z;
                ++mIndexNoeudSuivant;
                continue;
            }

            const float32 yawMarche = NkAtan2(dx, dz);
            mYawRad = InterpolerAngleRad(mYawRad, yawMarche, NkClamp(dt * 9.0f, 0.05f, 1.f));

            if (dist <= budgetPas) {
                mPosition.x = cible.x;
                mPosition.z = cible.z;
                budgetPas -= dist;
                ++mIndexNoeudSuivant;
            } else {
                const float32 inv = 1.f / dist;
                mPosition.x += dx * inv * budgetPas;
                mPosition.z += dz * inv * budgetPas;
                budgetPas = 0.f;
            }
        }

        mPhasePas += dt * 7.5f;
        EnregistrerPointTrace(mTraceGuide, mPosition, mDistanceGuideM);
    }

    const char *GuideVirtuel::NomEtat() const {
        switch (mEtat) {
            case EtatGuide::ATTENTE_DEPART:   return "PRET (Touche G pour lancer)";
            case EtatGuide::EN_MARCHE:        return "GUIDE EN MARCHE";
            case EtatGuide::ATTENTE_VISITEUR: return "ATTEND LE VISITEUR (approche < 1.8 m)";
            case EtatGuide::PAUSE_ETAPE:      return "DESTINATION ATTEINTE";
            case EtatGuide::CHEMIN_BLOQUE:    return "CHEMIN OBSTRUE (deplacez un meuble)";
            case EtatGuide::TERMINE:          return "VISITE TERMINEE (traces affichees)";
        }
        return "INCONNU";
    }

    void GuideVirtuel::SoumettreGuideEtTraces3D(NkRender3D *r3d,
                                                NkMeshSystem *meshes,
                                                float32 tempsAnim) const {
        if (!r3d || !meshes) {
            return;
        }
        const NkMeshHandle cube = meshes->GetCube();
        const NkMeshHandle sphere = meshes->GetSphere();

        // 1) Tracés comparés au sol : cyan = guide (A* lissé), orange = visiteur
        if (mAfficherTracesSol) {
            SoumettreRubanTraceSol(r3d, cube, mTraceGuide,    0.018f, 0.060f, {0.12f, 0.82f, 0.95f});
            SoumettreRubanTraceSol(r3d, cube, mTraceVisiteur, 0.024f, 0.055f, {0.96f, 0.52f, 0.14f});
        }

        // 2) Personnage 3D articulé du guide virtuel (taille réaliste ~1,72 m)
        const NkMat4f baseGuide = NkMat4f::Translate(mPosition) * NkMat4f::RotationY(NkAngle::FromRad(mYawRad));
        const bool marche = (mEtat == EtatGuide::EN_MARCHE);
        const bool attend = (mEtat == EtatGuide::ATTENTE_VISITEUR);
        const float32 balancementJambe = marche ? NkSin(mPhasePas) * 0.11f : 0.f;
        const float32 salutMain = attend ? (0.28f + 0.10f * NkSin(tempsAnim * 5.5f)) : 0.f;

        // Anneau d'emprise au sol sous le guide
        NkVec3f coulEtat = {0.18f, 0.85f, 0.62f};
        if (attend)                           coulEtat = {0.98f, 0.72f, 0.16f};
        else if (mEtat == EtatGuide::TERMINE) coulEtat = {0.25f, 0.95f, 0.35f};
        else if (mEtat == EtatGuide::CHEMIN_BLOQUE) coulEtat = {0.95f, 0.22f, 0.20f};

        SoumettreBoiteGuide(r3d, cube, baseGuide, {0.f, 0.012f, 0.f}, {0.46f, 0.02f, 0.46f}, coulEtat, 0.3f, false);

        // Jambes
        SoumettreBoiteGuide(r3d, cube, baseGuide, {-0.10f, 0.40f,  balancementJambe}, {0.11f, 0.78f, 0.12f}, {0.18f, 0.22f, 0.28f});
        SoumettreBoiteGuide(r3d, cube, baseGuide, { 0.10f, 0.40f, -balancementJambe}, {0.11f, 0.78f, 0.12f}, {0.18f, 0.22f, 0.28f});

        // Buste (veste d'accueil bleu-vert) et badge poitrine
        SoumettreBoiteGuide(r3d, cube, baseGuide, {0.f, 1.07f, 0.f}, {0.36f, 0.56f, 0.20f}, {0.12f, 0.54f, 0.62f}, 0.45f);
        SoumettreBoiteGuide(r3d, cube, baseGuide, {0.10f, 1.20f, 0.105f}, {0.08f, 0.05f, 0.02f}, coulEtat, 0.25f, false);

        // Bras (le bras droit se lève pour appeler le visiteur quand il est trop loin)
        SoumettreBoiteGuide(r3d, cube, baseGuide, {-0.24f, 1.05f, -balancementJambe * 0.7f}, {0.09f, 0.48f, 0.10f}, {0.12f, 0.48f, 0.56f});
        SoumettreBoiteGuide(r3d, cube, baseGuide, { 0.24f, 1.05f + salutMain, balancementJambe * 0.7f}, {0.09f, 0.48f, 0.10f}, {0.12f, 0.48f, 0.56f});

        // Tête + visière indiquant clairement la direction du regard du guide
        NkDrawCall3D tete;
        tete.mesh = sphere;
        const NkVec4f pTete = baseGuide * NkVec4f(0.f, 1.50f, 0.f, 1.f);
        tete.transform = baseGuide * NkMat4f::Translate({0.f, 1.50f, 0.f}) * NkMat4f::Scale({0.23f, 0.25f, 0.23f});
        tete.aabb = {{pTete.x - 0.2f, pTete.y - 0.2f, pTete.z - 0.2f},
                     {pTete.x + 0.2f, pTete.y + 0.2f, pTete.z + 0.2f}};
        tete.tint = {0.88f, 0.78f, 0.68f};
        tete.roughness = 0.5f;
        tete.metallic = 0.02f;
        tete.castShadow = true;
        r3d->Submit(tete);

        // Visière frontale (+Z local = avant du guide)
        SoumettreBoiteGuide(r3d, cube, baseGuide, {0.f, 1.52f, 0.105f}, {0.16f, 0.05f, 0.04f}, {0.10f, 0.14f, 0.20f}, 0.25f, false);

        // Balise lumineuse flottante au-dessus du guide
        const float32 yBalise = 1.84f + 0.03f * NkSin(tempsAnim * 3.2f);
        NkDrawCall3D balise;
        balise.mesh = sphere;
        balise.transform = NkMat4f::Translate({mPosition.x, yBalise, mPosition.z}) *
                           NkMat4f::Scale({0.11f, 0.11f, 0.11f});
        balise.aabb = {{mPosition.x - 0.1f, yBalise - 0.1f, mPosition.z - 0.1f},
                       {mPosition.x + 0.1f, yBalise + 0.1f, mPosition.z + 0.1f}};
        balise.tint = coulEtat;
        balise.roughness = 0.2f;
        balise.metallic = 0.f;
        balise.castShadow = false;
        r3d->Submit(balise);

        // 3) Panneau spatial 3D d'accueil et de progression dans le hall (à droite du départ)
        const NkMat4f basePanneau = NkMat4f::Translate({1.35f, 0.f, 1.30f}) *
                                    NkMat4f::RotationY(NkAngle::FromRad(-0.48f));
        // Pieds et cadre du pupitre d'information spatial
        SoumettreBoiteGuide(r3d, cube, basePanneau, {-0.42f, 0.78f, 0.f}, {0.05f, 1.56f, 0.05f}, {0.24f, 0.26f, 0.30f});
        SoumettreBoiteGuide(r3d, cube, basePanneau, { 0.42f, 0.78f, 0.f}, {0.05f, 1.56f, 0.05f}, {0.24f, 0.26f, 0.30f});
        SoumettreBoiteGuide(r3d, cube, basePanneau, { 0.00f, 1.36f, 0.f}, {0.94f, 0.62f, 0.04f}, {0.12f, 0.15f, 0.20f}, 0.40f);
        // Bandeau titre supérieur (couleur d'état du guide)
        SoumettreBoiteGuide(r3d, cube, basePanneau, { 0.00f, 1.58f, 0.025f}, {0.84f, 0.09f, 0.02f}, coulEtat, 0.25f, false);

        // Trois barres d'étapes lisibles dans l'espace 3D (1: Guichet, 2: Tableau, 3: Point d'eau)
        for (int32 e = 1; e <= 3; ++e) {
            const float32 yLigne = 1.43f - float32(e - 1) * 0.14f;
            NkVec3f coulLigne = {0.30f, 0.34f, 0.40f}; // à venir
            if (mEtat == EtatGuide::TERMINE || e < mEtapeCourante) {
                coulLigne = {0.18f, 0.84f, 0.42f}; // validée
            } else if (e == mEtapeCourante && mEtat != EtatGuide::ATTENTE_DEPART) {
                coulLigne = {0.98f, 0.78f, 0.18f}; // étape active
            }
            // Pastille numéro + barre de progression
            SoumettreBoiteGuide(r3d, cube, basePanneau, {-0.34f, yLigne, 0.028f}, {0.09f, 0.09f, 0.02f}, coulLigne, 0.25f, false);
            SoumettreBoiteGuide(r3d, cube, basePanneau, { 0.06f, yLigne, 0.026f}, {0.64f, 0.07f, 0.018f}, coulLigne * 0.85f, 0.30f, false);
        }
    }

    bool GuideVirtuel::ExporterLigneEssaiCSV(const char *cheminCsv,
                                             const char *idParticipant,
                                             const char *nomModeLocomotion) const {
        if (!cheminCsv) {
            return false;
        }
        if (!NkFile::Exists(cheminCsv)) {
            const char *entete =
                "essai_session,participant_id,mode_locomotion,temps_total_s,"
                "temps_etape1_s,temps_etape2_s,temps_etape3_s,"
                "dist_guide_m,dist_visiteur_m,nb_attentes_guide,nb_recalculs_astar\n";
            NkFile::WriteAllText(cheminCsv, entete);
        }

        char ligne[512];
        std::snprintf(ligne, sizeof(ligne),
                      "%u,%s,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%u,%u\n",
                      mNumeroEssaiSession,
                      idParticipant ? idParticipant : "ANONYME",
                      nomModeLocomotion ? nomModeLocomotion : "INCONNU",
                      mTempsTotalSec,
                      mTempsEtapesSec[0],
                      mTempsEtapesSec[1],
                      mTempsEtapesSec[2],
                      mDistanceGuideM,
                      mDistanceVisiteurM,
                      mNbAttentesGuide,
                      mNbRecalculsDynamiques);
        return NkFile::AppendAllText(cheminCsv, ligne);
    }

} // namespace vr47
