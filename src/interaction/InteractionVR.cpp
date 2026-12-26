// =============================================================================
// src/interaction/InteractionVR.cpp — Implémentation de la boucle d'interaction
// stéréo NKXR, IPD dynamique, prédiction ON/OFF, 2 déplacements confort et saisie.
// =============================================================================
#include "interaction/InteractionVR.h"
#include "NKLogger/NkLog.h"

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

namespace vr47 {

    void InteractionVR::Initialiser(nkxr::NkXrSession *session, const ConfigMoteur &cfg, const CotesHall &cotes) {
        mIpdMeters = NkClamp(cfg.ipdMm * 0.001f, 0.052f, 0.076f);
        mPredictionActive = cfg.predictionPose;
        mModeDeplacement = (cfg.modeDeplacement == 1) ? ModeDeplacement::TELEPORTATION
                                                      : ModeDeplacement::CONTINU_CONFORT;
        mVitesseContinue = cfg.vitesseContinueMps;
        ReinitialiserPoseVisiteur(cotes);

        mActSelect = mActionSet.CreateAction(
            {"saisir_ou_valider", nkxr::NkXrActionType::NK_XR_ACTION_BOOL, nkxr::NkXrActionUsage::NK_XR_USAGE_SELECT});
        mActAim = mActionSet.CreateAction(
            {"viser_rayon", nkxr::NkXrActionType::NK_XR_ACTION_POSE, nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE});
        mActGrip = mActionSet.CreateAction(
            {"paume_main", nkxr::NkXrActionType::NK_XR_ACTION_POSE, nkxr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE});
        mActMove = mActionSet.CreateAction(
            {"deplacer_continu", nkxr::NkXrActionType::NK_XR_ACTION_VEC2, nkxr::NkXrActionUsage::NK_XR_USAGE_MOVE});
        mActHaptic = mActionSet.CreateAction(
            {"retour_tactile", nkxr::NkXrActionType::NK_XR_ACTION_HAPTIC, nkxr::NkXrActionUsage::NK_XR_USAGE_HAPTIC});

        if (session != nullptr) {
            session->AttachActionSet(mActionSet);
        }
        mEchantillonsMs.Reserve(1024);
    }

    void InteractionVR::AjusterIPD(float32 deltaMm) {
        mIpdMeters = NkClamp(mIpdMeters + deltaMm * 0.001f, 0.054f, 0.074f);
        logger.Infof("[VR47] IPD regle a %.1f mm\n", mIpdMeters * 1000.f);
    }

    void InteractionVR::BasculerPredictionPose() {
        mPredictionActive = !mPredictionActive;
        logger.Infof("[VR47] Prediction de pose : %s\n", mPredictionActive ? "ACTIVE" : "INACTIVE");
    }

    void InteractionVR::DefinirPredictionPose(bool active) {
        mPredictionActive = active;
    }

    void InteractionVR::BasculerModeDeplacement() {
        mModeDeplacement = (mModeDeplacement == ModeDeplacement::CONTINU_CONFORT)
                               ? ModeDeplacement::TELEPORTATION
                               : ModeDeplacement::CONTINU_CONFORT;
        mCibleTeleportVisible = false;
        logger.Infof("[VR47] Mode de deplacement actif : %s\n", NomModeDeplacement());
    }

    void InteractionVR::DefinirModeDeplacement(ModeDeplacement mode) {
        mModeDeplacement = mode;
        mCibleTeleportVisible = false;
    }

    const char *InteractionVR::NomModeDeplacement() const {
        return (mModeDeplacement == ModeDeplacement::TELEPORTATION)
                   ? "Mode B : Teleportation par visee"
                   : "Mode A : Continu confort (vitesse constante)";
    }

    void InteractionVR::RotationParCran(float32 angleDeg) {
        // Rotation instantanée par crans (30°) sans balayage continu nauséeux
        mYawMondeRad += angleDeg * NK_PI_F / 180.f;
    }

    void InteractionVR::ReinitialiserPoseVisiteur(const CotesHall &cotes) {
        mDecalageMonde = {cotes.departVisiteurX, 0.f, cotes.departVisiteurZ};
        mYawMondeRad = 0.f;
        mPositionPiedsMonde = mDecalageMonde;
        mPositionTeteMonde = {cotes.departVisiteurX, cotes.hauteurYeux, cotes.departVisiteurZ};
        mDirectionRegardMonde = {0.f, 0.f, -1.f};
        mDirectionHautMonde = {0.f, 1.f, 0.f};
        mIndexMeubleSaisi = -1;
        mIndexMeubleSurvole = -1;
        mTeleportEnCours = false;
        mAlphaFonduNoir = 0.f;
        mVignettageCourant = 0.f;
    }

    NkVec3f InteractionVR::AppliquerMonde(const NkVec3f &posStage) const {
        const float32 c = NkCos(mYawMondeRad);
        const float32 s = NkSin(mYawMondeRad);
        return {
            posStage.x * c + posStage.z * s + mDecalageMonde.x,
            posStage.y + mDecalageMonde.y,
            -posStage.x * s + posStage.z * c + mDecalageMonde.z
        };
    }

    NkQuatf InteractionVR::AppliquerOrientationMonde(const NkQuatf &oriStage) const {
        const NkQuatf rotMonde(NkMat4f::RotationY(NkAngle::FromRad(mYawMondeRad)));
        return (rotMonde * oriStage).Normalized();
    }

    NkCamera3D InteractionVR::ConstruireCameraOeil(const nkxr::NkXrView &vueOeil) const {
        NkCamera3DData cd;
        const NkQuatf oriMonde = AppliquerOrientationMonde(vueOeil.orientation);
        cd.position = AppliquerMonde(vueOeil.position);
        cd.target = cd.position + nkxr::NkXrForward(oriMonde);
        cd.up = nkxr::NkXrUp(oriMonde);
        cd.fovY = (vueOeil.fov.angleUp - vueOeil.fov.angleDown) * 180.f / NK_PI_F;
        const float32 tanW = NkTan(vueOeil.fov.angleRight) - NkTan(vueOeil.fov.angleLeft);
        const float32 tanH = NkTan(vueOeil.fov.angleUp) - NkTan(vueOeil.fov.angleDown);
        cd.aspect = (tanH > 1e-6f) ? (tanW / tanH) : 1.f;
        cd.nearPlane = 0.05f;
        cd.farPlane = 200.f;
        cd.useFovAsym = true;
        cd.fovLeft = vueOeil.fov.angleLeft;
        cd.fovRight = vueOeil.fov.angleRight;
        cd.fovUp = vueOeil.fov.angleUp;
        cd.fovDown = vueOeil.fov.angleDown;
        return NkCamera3D(cd);
    }

    void InteractionVR::DeclencherVibrationCourte(nkxr::NkXrSession *session,
                                                  float32 amplitude,
                                                  float32 dureeSec) const {
        if (session != nullptr) {
            session->ApplyHaptic(mActHaptic, NkClamp(amplitude, 0.05f, 1.0f), dureeSec);
        }
    }

    bool InteractionVR::MettreAJourTrame(nkxr::NkXrSession *session,
                                         const nkxr::NkXrFrameState &frameState,
                                         const nkxr::NkXrSpace &stageSpace,
                                         float32 dtSec,
                                         bool toucheTeleportFront,
                                         float32 rotationMeubleDeg,
                                         bool bloquerSelectPourUI,
                                         HallPiece &hall,
                                         nkxr::NkXrView outViews[nkxr::NK_XR_EYE_COUNT],
                                         bool &outHaveViews) {
        bool meubleABouge = false;
        // Borne stricte du pas de temps (évite tout saut lors d'un chargement ou pause débogueur)
        const float32 dt = NkClamp(dtSec, 0.0f, 0.10f);

        session->SyncActions();

        nkxr::NkXrActionStateBool selectState{};
        session->GetActionStateBool(mActSelect, selectState);
        mFrontMontantSelect = (selectState.active && selectState.current && selectState.changed);
        nkxr::NkXrActionStateVec2 moveState{};
        session->GetActionStateVec2(mActMove, moveState);

        // Journalisation unique au démarrage des actions éventuellement inactives (discipline Sprint 9)
        if (!mActionsJournalisees) {
            mActionsJournalisees = true;
            if (!selectState.active) logger.Info("[VR47] Action 'saisir_ou_valider' inactive au demarrage.");
            if (!moveState.active) logger.Info("[VR47] Action 'deplacer_continu' inactive au demarrage.");
        }

        // Choix explicite de l'instant de pose : prédit (predictedDisplayTime) vs instant présent (Now)
        const nkxr::NkXrTime instantPose = mPredictionActive ? frameState.predictedDisplayTime : nkxr::NkXrSession::Now();
        outHaveViews = session->LocateViews(stageSpace, instantPose, outViews);

        if (outHaveViews) {
            // Application dynamique de l'écart interpupillaire réglable autour du centre inter-oculaire
            const NkVec3f centreTete = (outViews[0].position + outViews[1].position) * 0.5f;
            const NkVec3f droiteTete = nkxr::NkXrRight(outViews[0].orientation);
            outViews[0].position = centreTete - droiteTete * (mIpdMeters * 0.5f);
            outViews[1].position = centreTete + droiteTete * (mIpdMeters * 0.5f);

            const NkVec3f teteMonde = AppliquerMonde(centreTete);
            mPositionTeteMonde = teteMonde;
            mPositionPiedsMonde = {teteMonde.x, 0.f, teteMonde.z};
            const NkQuatf oriTeteMonde = AppliquerOrientationMonde(outViews[0].orientation);
            mDirectionRegardMonde = nkxr::NkXrForward(oriTeteMonde);
            mDirectionHautMonde = nkxr::NkXrUp(oriTeteMonde);
        }

        // Localisation de la visée (manette ou main simulée) au même instant de pose
        nkxr::NkXrPose poseVisee{};
        mMainValide = session->LocateActionPose(mActAim, stageSpace, instantPose, poseVisee);
        if (mMainValide) {
            mPosMainMonde = AppliquerMonde(poseVisee.position);
            mOriMainMonde = AppliquerOrientationMonde(poseVisee.orientation);
            mOrigineRayon = mPosMainMonde;
            mDirRayon = nkxr::NkXrForward(mOriMainMonde).Normalized();
        } else if (outHaveViews) {
            const NkVec3f centreTete = (outViews[0].position + outViews[1].position) * 0.5f;
            mOrigineRayon = AppliquerMonde(centreTete);
            mDirRayon = mDirectionRegardMonde.Normalized();
        }

        // ── 1. Saisie, déplacement au sol et pose des meubles ────────────────
        float32 distMeuble = 4.2f;
        mIndexMeubleSurvole = hall.TrouverMeubleVise(mOrigineRayon, mDirRayon, 4.2f, distMeuble);

        if (mIndexMeubleSaisi < 0) {
            // Front montant sur un meuble survolé : prise de l'objet (sauf si le rayon vise un bouton du panneau 3D)
            if (!bloquerSelectPourUI && selectState.active && selectState.current && selectState.changed && mIndexMeubleSurvole >= 0) {
                mIndexMeubleSaisi = mIndexMeubleSurvole;
                const MeubleHall &m = hall.Meubles()[static_cast<usize>(mIndexMeubleSaisi)];
                // Intersection du rayon avec le plan horizontal passant par la base (ou distance courante)
                NkVec3f impact = mOrigineRayon + mDirRayon * distMeuble;
                if (NkAbs(mDirRayon.y) > 1e-4f) {
                    const float32 tSol = -mOrigineRayon.y / mDirRayon.y;
                    if (tSol > 0.2f && tSol < 8.0f) {
                        impact = mOrigineRayon + mDirRayon * tSol;
                    }
                }
                mDecalagePriseXZ = {m.posX - impact.x, 0.f, m.posZ - impact.z};
                session->ApplyHaptic(mActHaptic, 0.65f, 0.06f);
            }
        } else {
            // Niveau maintenu (avec garde sur active pour qu'une extinction manette ne soit pas confondue sans trace)
            if (selectState.active && selectState.current) {
                NkVec3f cibleSol = mPosMainMonde + NkVec3f{mDirRayon.x, 0.f, mDirRayon.z} * 1.5f;
                if (NkAbs(mDirRayon.y) > 1e-4f) {
                    const float32 tSol = -mOrigineRayon.y / mDirRayon.y;
                    if (tSol > 0.2f && tSol < 9.0f) {
                        cibleSol = mOrigineRayon + mDirRayon * tSol;
                    }
                }
                const float32 candX = cibleSol.x + mDecalagePriseXZ.x;
                const float32 candZ = cibleSol.z + mDecalagePriseXZ.z;
                const MeubleHall &avant = hall.Meubles()[static_cast<usize>(mIndexMeubleSaisi)];
                const float32 ancX = avant.posX;
                const float32 ancZ = avant.posZ;
                if (hall.DeplacerMeuble(mIndexMeubleSaisi, candX, candZ, rotationMeubleDeg)) {
                    const MeubleHall &apres = hall.Meubles()[static_cast<usize>(mIndexMeubleSaisi)];
                    if (NkAbs(apres.posX - ancX) > 1e-4f || NkAbs(apres.posZ - ancZ) > 1e-4f ||
                        NkAbs(rotationMeubleDeg) > 1e-3f) {
                        meubleABouge = true;
                    }
                }
            } else if (!selectState.active || (!selectState.current && selectState.changed)) {
                // Relâchement franc : pose du meuble
                mIndexMeubleSaisi = -1;
                session->ApplyHaptic(mActHaptic, 0.40f, 0.05f);
            }
        }

        // ── 2. Locomotion : Mode A (Continu confort) vs Mode B (Téléportation) ─
        bool enMouvementContinu = false;
        if (mModeDeplacement == ModeDeplacement::CONTINU_CONFORT) {
            mCibleTeleportVisible = false;
            if (moveState.active && outHaveViews) {
                NkVec2f stick = moveState.current;
                const float32 mag = NkSqrt(stick.x * stick.x + stick.y * stick.y);
                // Zone morte retirée et remise à l'échelle (15 % -> 0..1 sans dérive ni marche)
                const float32 zoneMorte = 0.15f;
                if (mag > zoneMorte) {
                    const float32 magUtile = NkClamp((mag - zoneMorte) / (1.0f - zoneMorte), 0.f, 1.f);
                    stick = stick * (magUtile / mag);

                    // Direction du regard aplatie au sol et renormalisée (garde regard vertical)
                    NkVec3f avantPlat = mDirectionRegardMonde;
                    avantPlat.y = 0.f;
                    const float32 lenAvant = avantPlat.Len();
                    if (lenAvant > 1e-4f) {
                        avantPlat = avantPlat * (1.f / lenAvant);
                        // Vecteur droite horizontal construit par quart de tour (insensible au roulis de tête)
                        const NkVec3f droitePlat(-avantPlat.z, 0.f, avantPlat.x);
                        const NkVec3f dep = (avantPlat * stick.y + droitePlat * stick.x) * (mVitesseContinue * dt);

                        // Glissement propre le long des obstacles sur X puis sur Z
                        if (hall.PositionVisiteurValide(mPositionPiedsMonde.x + dep.x, mPositionPiedsMonde.z)) {
                            mDecalageMonde.x += dep.x;
                            mPositionPiedsMonde.x += dep.x;
                            mPositionTeteMonde.x += dep.x;
                            enMouvementContinu = true;
                        }
                        if (hall.PositionVisiteurValide(mPositionPiedsMonde.x, mPositionPiedsMonde.z + dep.z)) {
                            mDecalageMonde.z += dep.z;
                            mPositionPiedsMonde.z += dep.z;
                            mPositionTeteMonde.z += dep.z;
                            enMouvementContinu = true;
                        }
                    }
                }
            }
        } else {
            // Mode B : Téléportation par visée au sol avec court fondu au noir (80 ms) sans rotation imposée
            mCibleTeleportVisible = false;
            mCibleTeleportValide = false;
            if (mDirRayon.y < -0.04f) {
                const float32 tSol = -mOrigineRayon.y / mDirRayon.y;
                if (tSol >= 0.45f && tSol <= 7.50f) {
                    mPointCibleTeleport = mOrigineRayon + mDirRayon * tSol;
                    mPointCibleTeleport.y = 0.f;
                    mCibleTeleportVisible = true;
                    mCibleTeleportValide = hall.PositionVisiteurValide(mPointCibleTeleport.x, mPointCibleTeleport.z);
                }
            }

            const bool clicTeleport = toucheTeleportFront ||
                                      (!bloquerSelectPourUI && mIndexMeubleSaisi < 0 && mIndexMeubleSurvole < 0 &&
                                       selectState.active && !selectState.current && selectState.changed);
            if (!mTeleportEnCours && clicTeleport && mCibleTeleportVisible && mCibleTeleportValide) {
                mTeleportEnCours = true;
                mDestinationTeleportAttente = mPointCibleTeleport;
            }
        }

        // Gestion du fondu court de téléportation (fermeture ~60 ms, saut instantané, ouverture ~60 ms)
        if (mTeleportEnCours) {
            mAlphaFonduNoir += dt * 16.0f;
            if (mAlphaFonduNoir >= 1.0f) {
                mAlphaFonduNoir = 1.0f;
                const NkVec3f deltaXZ = {
                    mDestinationTeleportAttente.x - mPositionPiedsMonde.x,
                    0.f,
                    mDestinationTeleportAttente.z - mPositionPiedsMonde.z
                };
                mDecalageMonde = mDecalageMonde + deltaXZ;
                mPositionPiedsMonde = mDestinationTeleportAttente;
                mPositionTeteMonde = mPositionTeteMonde + deltaXZ;
                mTeleportEnCours = false;
            }
        } else if (mAlphaFonduNoir > 0.f) {
            mAlphaFonduNoir = NkClamp(mAlphaFonduNoir - dt * 14.0f, 0.f, 1.f);
        }

        // Vignettage périphérique progressif (~0,25 s) pendant la translation continue
        const float32 cibleVignette = enMouvementContinu ? 0.42f : 0.0f;
        const float32 vitesseVignette = 4.2f * dt;
        if (mVignettageCourant < cibleVignette) {
            mVignettageCourant = NkClamp(mVignettageCourant + vitesseVignette, 0.f, cibleVignette);
        } else {
            mVignettageCourant = NkClamp(mVignettageCourant - vitesseVignette, cibleVignette, 1.f);
        }

        return meubleABouge;
    }

    void InteractionVR::SoumettreRepereInteraction3D(NkRender3D *r3d, NkMeshSystem *meshes) const {
        const NkMeshHandle cube = meshes->GetCube();
        const NkMeshHandle sphere = meshes->GetSphere();

        if (mMainValide) {
            NkDrawCall3D mainDc;
            mainDc.mesh = cube;
            mainDc.transform = NkMat4f::Translate(mPosMainMonde)
                             * mOriMainMonde.ToMat4()
                             * NkMat4f::Scale({0.05f, 0.05f, 0.16f});
            mainDc.aabb = NkAABB::Unit().Transformed(mainDc.transform);
            mainDc.tint = (mIndexMeubleSaisi >= 0) ? NkVec3f{0.98f, 0.55f, 0.12f} : NkVec3f{0.18f, 0.85f, 0.96f};
            mainDc.roughness = 0.35f;
            mainDc.castShadow = false;
            r3d->Submit(mainDc);

            // Fin rayon laser de pointage (1,20 m devant la main)
            const NkVec3f milieuRayon = mPosMainMonde + mDirRayon * 0.65f;
            NkDrawCall3D rayonDc;
            rayonDc.mesh = cube;
            rayonDc.transform = NkMat4f::Translate(milieuRayon)
                              * mOriMainMonde.ToMat4()
                              * NkMat4f::Scale({0.008f, 0.008f, 1.30f});
            rayonDc.aabb = NkAABB::Unit().Transformed(rayonDc.transform);
            rayonDc.tint = (mIndexMeubleSurvole >= 0) ? NkVec3f{0.98f, 0.88f, 0.22f} : NkVec3f{0.25f, 0.78f, 0.95f};
            rayonDc.roughness = 0.25f;
            rayonDc.castShadow = false;
            r3d->Submit(rayonDc);
        }

        if (mCibleTeleportVisible) {
            const NkVec3f colCible = mCibleTeleportValide ? NkVec3f{0.16f, 0.92f, 0.42f} : NkVec3f{0.94f, 0.22f, 0.20f};
            NkDrawCall3D disque;
            disque.mesh = sphere;
            disque.transform = NkMat4f::Translate({mPointCibleTeleport.x, 0.015f, mPointCibleTeleport.z})
                             * NkMat4f::Scale({0.46f, 0.03f, 0.46f});
            disque.aabb = NkAABB::Unit().Transformed(disque.transform);
            disque.tint = colCible;
            disque.roughness = 0.30f;
            disque.castShadow = false;
            r3d->Submit(disque);
        }
    }

    void InteractionVR::ReinitialiserMesuresCadence() {
        mEchantillonsMs.Clear();
    }

    void InteractionVR::EnregistrerTempsImage(float32 dtMs) {
        if (dtMs <= 0.f || dtMs > 2000.f) return;
        if (mEchantillonsMs.Size() >= 2000) {
            mEchantillonsMs.RemoveAt(0);
        }
        mEchantillonsMs.PushBack(dtMs);
    }

    BilanCadence InteractionVR::CalculerBilanCadence() const {
        BilanCadence b{};
        const usize n = mEchantillonsMs.Size();
        if (n == 0) return b;

        NkVector<float32> tries = mEchantillonsMs;
        // Tri par insertion (rapide et zéro allocation supplémentaire pour n <= 2000)
        for (usize i = 1; i < n; ++i) {
            const float32 cle = tries[i];
            usize j = i;
            while (j > 0 && tries[j - 1] > cle) {
                tries[j] = tries[j - 1];
                --j;
            }
            tries[j] = cle;
        }

        float64 somme = 0.0;
        for (usize i = 0; i < n; ++i) {
            const float32 valMs = tries[i];
            somme += static_cast<float64>(valMs);
            if (valMs > 11.111f) ++b.nbDepassements90Hz;
            if (valMs > 13.889f) ++b.nbDepassements72Hz;
            if (valMs > 16.667f) ++b.nbDepassements60Hz;
        }

        b.nbEchantillons = static_cast<uint32>(n);
        b.moyenMs = static_cast<float32>(somme / static_cast<float64>(n));
        if ((n % 2u) == 1u) {
            b.medianeMs = tries[n / 2u];
        } else {
            b.medianeMs = 0.5f * (tries[(n / 2u) - 1u] + tries[n / 2u]);
        }
        b.minMs = tries[0];
        b.maxMs = tries[n - 1];
        usize idxP99 = static_cast<usize>(static_cast<float64>(n - 1) * 0.99);
        if (idxP99 >= n) idxP99 = n - 1;
        b.p99Ms = tries[idxP99];
        b.fpsEquivalent = (b.moyenMs > 1e-4f) ? (1000.f / b.moyenMs) : 0.f;
        return b;
    }

} // namespace vr47
