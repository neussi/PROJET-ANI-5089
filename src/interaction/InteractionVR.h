#pragma once
// =============================================================================
// src/interaction/InteractionVR.h — Tête, deux yeux (IPD réglable, projection
// par œil), prédiction ON/OFF, 2 modes de déplacement et saisie/pose des meubles
// (Module Patrice Eugene — zéro STL).
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKXR/NKXR.h"

#include "piece/HallPiece.h"

namespace vr47 {

    enum class ModeDeplacement : nkentseu::int32 {
        CONTINU_CONFORT = 0,
        TELEPORTATION = 1
    };

    struct BilanCadence {
        nkentseu::uint32 nbEchantillons = 0;
        nkentseu::float32 moyenMs = 0.f;
        nkentseu::float32 medianeMs = 0.f;
        nkentseu::float32 minMs = 0.f;
        nkentseu::float32 maxMs = 0.f;
        nkentseu::float32 p99Ms = 0.f;
        nkentseu::float32 fpsEquivalent = 0.f;
        nkentseu::uint32 nbDepassements90Hz = 0; // > 11.111 ms (budget 90 Hz)
        nkentseu::uint32 nbDepassements72Hz = 0; // > 13.889 ms (budget 72 Hz)
        nkentseu::uint32 nbDepassements60Hz = 0; // > 16.667 ms (budget 60 Hz)
    };

    class InteractionVR {
        public:
            void Initialiser(nkentseu::xr::NkXrSession *session, const ConfigMoteur &cfg, const CotesHall &cotes);

            // Réglages dynamiques (clavier / protocole d'étude)
            void AjusterIPD(nkentseu::float32 deltaMm);
            nkentseu::float32 ObtenirIPDMm() const { return mIpdMeters * 1000.f; }

            void BasculerPredictionPose();
            void DefinirPredictionPose(bool active);
            bool PredictionPoseActive() const { return mPredictionActive; }

            void BasculerModeDeplacement();
            void DefinirModeDeplacement(ModeDeplacement mode);
            ModeDeplacement ObtenirModeDeplacement() const { return mModeDeplacement; }
            const char *NomModeDeplacement() const;

            void RotationParCran(nkentseu::float32 angleDeg);
            void ReinitialiserPoseVisiteur(const CotesHall &cotes);

            // Mise à jour par trame XR : retourne true si un meuble a bougé (déclenche recalcul grille + A*)
            bool MettreAJourTrame(nkentseu::xr::NkXrSession *session,
                                  const nkentseu::xr::NkXrFrameState &frameState,
                                  const nkentseu::xr::NkXrSpace &stageSpace,
                                  nkentseu::float32 dtSec,
                                  bool toucheTeleportFront,
                                  nkentseu::float32 rotationMeubleDeg,
                                  bool bloquerSelectPourUI,
                                  HallPiece &hall,
                                  nkentseu::xr::NkXrView outViews[nkentseu::xr::NK_XR_EYE_COUNT],
                                  bool &outHaveViews);

            // Accès au rayon de visée AIM_POSE et au front d'action Select pour le panneau spatial 3D
            nkentseu::math::NkVec3f OrigineRayonMonde() const { return mOrigineRayon; }
            nkentseu::math::NkVec3f DirectionRayonMonde() const { return mDirRayon; }
            bool FrontMontantSelect() const { return mFrontMontantSelect; }
            void DeclencherVibrationCourte(nkentseu::xr::NkXrSession *session,
                                           nkentseu::float32 amplitude = 0.30f,
                                           nkentseu::float32 dureeSec = 0.04f) const;

            // Caméra 3D propre à chaque œil (FOV asymétrique + décalage monde sans jamais réécrire la pose XR)
            nkentseu::renderer::NkCamera3D ConstruireCameraOeil(const nkentseu::xr::NkXrView &vueOeil) const;

            // Position monde des pieds et pose 6DoF de l'écouteur audio (position yeux + avant + haut réel)
            nkentseu::math::NkVec3f PositionMondeVisiteur() const { return mPositionPiedsMonde; }
            nkentseu::math::NkVec3f PositionTeteMonde() const { return mPositionTeteMonde; }
            nkentseu::math::NkVec3f DirectionRegardMonde() const { return mDirectionRegardMonde; }
            nkentseu::math::NkVec3f DirectionHautTeteMonde() const { return mDirectionHautMonde; }

            nkentseu::int32 IndexMeubleSurvole() const { return mIndexMeubleSurvole; }
            nkentseu::int32 IndexMeubleSaisi() const { return mIndexMeubleSaisi; }
            nkentseu::float32 IntensiteVignettage() const { return mVignettageCourant; }
            nkentseu::float32 AlphaFonduTeleport() const { return mAlphaFonduNoir; }

            // Dessin 3D de la main / du rayon de visée et de la cible de téléportation au sol
            void SoumettreRepereInteraction3D(nkentseu::renderer::NkRender3D *r3d,
                                              nkentseu::renderer::NkMeshSystem *meshes) const;

            // Métrologie temps d'image (Jalon S1 / S4)
            void ReinitialiserMesuresCadence();
            void EnregistrerTempsImage(nkentseu::float32 dtMs);
            BilanCadence CalculerBilanCadence() const;

        private:
            nkentseu::math::NkVec3f AppliquerMonde(const nkentseu::math::NkVec3f &posStage) const;
            nkentseu::math::NkQuatf AppliquerOrientationMonde(const nkentseu::math::NkQuatf &oriStage) const;

            nkentseu::xr::NkXrActionSet mActionSet;
            nkentseu::xr::NkXrActionHandle mActSelect{};
            nkentseu::xr::NkXrActionHandle mActAim{};
            nkentseu::xr::NkXrActionHandle mActGrip{};
            nkentseu::xr::NkXrActionHandle mActMove{};
            nkentseu::xr::NkXrActionHandle mActHaptic{};
            bool mActionsJournalisees = false;

            nkentseu::float32 mIpdMeters = 0.063f;
            bool mPredictionActive = true;
            ModeDeplacement mModeDeplacement = ModeDeplacement::CONTINU_CONFORT;
            nkentseu::float32 mVitesseContinue = 2.20f;

            // Décalage monde (on n'écrit jamais dans la pose suivie !)
            nkentseu::math::NkVec3f mDecalageMonde = {0.f, 0.f, 3.10f};
            nkentseu::float32 mYawMondeRad = 0.f;

            nkentseu::math::NkVec3f mPositionPiedsMonde = {0.f, 0.f, 3.10f};
            nkentseu::math::NkVec3f mPositionTeteMonde = {0.f, 1.68f, 3.10f};
            nkentseu::math::NkVec3f mDirectionRegardMonde = {0.f, 0.f, -1.f};
            nkentseu::math::NkVec3f mDirectionHautMonde = {0.f, 1.f, 0.f};

            // Rayon main / visée en coordonnées monde
            bool mMainValide = false;
            bool mFrontMontantSelect = false;
            nkentseu::math::NkVec3f mPosMainMonde = {0.f, 1.4f, 2.8f};
            nkentseu::math::NkQuatf mOriMainMonde = nkentseu::math::NkQuatf::Identity();
            nkentseu::math::NkVec3f mOrigineRayon = {0.f, 1.5f, 3.0f};
            nkentseu::math::NkVec3f mDirRayon = {0.f, -0.3f, -0.95f};

            // Saisie / déplacement de meuble
            nkentseu::int32 mIndexMeubleSurvole = -1;
            nkentseu::int32 mIndexMeubleSaisi = -1;
            nkentseu::math::NkVec3f mDecalagePriseXZ = {0.f, 0.f, 0.f};

            // Téléportation & confort visuel
            bool mCibleTeleportVisible = false;
            bool mCibleTeleportValide = false;
            nkentseu::math::NkVec3f mPointCibleTeleport = {0.f, 0.f, 0.f};
            bool mTeleportEnCours = false;
            nkentseu::math::NkVec3f mDestinationTeleportAttente = {0.f, 0.f, 0.f};
            nkentseu::float32 mAlphaFonduNoir = 0.f;
            nkentseu::float32 mVignettageCourant = 0.f;

            // Échantillons de temps d'image (ms)
            nkentseu::NkVector<nkentseu::float32> mEchantillonsMs;
    };

} // namespace vr47
