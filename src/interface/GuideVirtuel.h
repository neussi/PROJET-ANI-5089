#pragma once
// =============================================================================
// src/interface/GuideVirtuel.h — Automate du guide virtuel VR-47 (3 étapes,
// attente et orientation vers le visiteur, recalcul dynamique A*, panneau
// spatial 3D, tracés comparés au sol et export CSV — zéro STL).
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include "piece/HallPiece.h"
#include "interface/GrilleNavigation.h"
#include "interface/AudioSpatial.h"

namespace vr47 {

    enum class EtatGuide : nkentseu::uint32 {
        ATTENTE_DEPART = 0,
        EN_MARCHE = 1,
        ATTENTE_VISITEUR = 2,
        PAUSE_ETAPE = 3,
        CHEMIN_BLOQUE = 4,
        TERMINE = 5
    };

    class GuideVirtuel {
        public:
            void Initialiser(const HallPiece &hall, GrilleNavigation &grille);

            // Lance (ou relance) le parcours guidé vers les 3 destinations successives
            void DemarrerVisiteGuidee(const HallPiece &hall,
                                      GrilleNavigation &grille,
                                      AudioSpatial *audio,
                                      const nkentseu::math::NkVec3f &posVisiteurMonde);

            // Appelé dès qu'un meuble a été déplacé ou tourné : reconstruit la grille et recalcule A*
            void NotifierModificationPiece(const HallPiece &hall, GrilleNavigation &grille);

            // Mise à jour par trame (dt borné)
            void MettreAJour(nkentseu::float32 dtSec,
                             const nkentseu::math::NkVec3f &posVisiteurMonde,
                             const HallPiece &hall,
                             GrilleNavigation &grille,
                             AudioSpatial *audio,
                             const char *nomModeLocomotion);

            void BasculerAffichageTraces() { mAfficherTracesSol = !mAfficherTracesSol; }
            void DefinirAffichageTraces(bool actif) { mAfficherTracesSol = actif; }
            bool AffichageTracesActif() const { return mAfficherTracesSol; }

            EtatGuide Etat() const { return mEtat; }
            const char *NomEtat() const;
            nkentseu::int32 EtapeCourante() const { return mEtapeCourante; } // 1..3
            const nkentseu::NkString &NomDestinationCourante() const { return mNomDestination; }

            nkentseu::math::NkVec3f PositionMonde() const { return mPosition; }
            nkentseu::float32 DistanceVisiteurM() const { return mDerniereDistVisiteurM; }
            nkentseu::float32 TempsTotalParcoursSec() const { return mTempsTotalSec; }
            nkentseu::float32 TempsEtapeSec(nkentseu::int32 idx0a2) const {
                return (idx0a2 >= 0 && idx0a2 < 3) ? mTempsEtapesSec[idx0a2] : 0.f;
            }
            nkentseu::float32 DistanceParcourueGuideM() const { return mDistanceGuideM; }
            nkentseu::float32 DistanceParcourueVisiteurM() const { return mDistanceVisiteurM; }
            nkentseu::uint32 NbAttentesGuide() const { return mNbAttentesGuide; }
            nkentseu::uint32 NbRecalculsDynamiques() const { return mNbRecalculsDynamiques; }

            const nkentseu::NkVector<nkentseu::math::NkVec3f> &CheminActif() const { return mCheminCourant; }
            nkentseu::uint32 IndexNoeudChemin() const { return mIndexNoeudSuivant > 0u ? mIndexNoeudSuivant - 1u : 0u; }

            // Dessin 3D du personnage guide, du panneau spatial 3D d'étapes et des 2 tracés comparés au sol
            void SoumettreGuideEtTraces3D(nkentseu::renderer::NkRender3D *r3d,
                                          nkentseu::renderer::NkMeshSystem *meshes,
                                          nkentseu::float32 tempsAnim) const;

            // Exporte une ligne de mesures objectives au format CSV (protocole d'étude VR-47)
            bool ExporterLigneEssaiCSV(const char *cheminCsv,
                                       const char *idParticipant,
                                       const char *nomModeLocomotion) const;

        private:
            bool PlanifierVersEtape(nkentseu::int32 numeroEtape,
                                    const HallPiece &hall,
                                    GrilleNavigation &grille);
            void EnregistrerPointTrace(nkentseu::NkVector<nkentseu::math::NkVec3f> &trace,
                                       const nkentseu::math::NkVec3f &pos,
                                       nkentseu::float32 &cumulDistM);

            EtatGuide mEtat = EtatGuide::ATTENTE_DEPART;
            nkentseu::int32 mEtapeCourante = 1;
            nkentseu::NkString mNomDestination = "Guichet d'accueil";
            nkentseu::math::NkVec3f mCibleEtape = {0.f, 0.f, 0.f};

            nkentseu::math::NkVec3f mPosition = {0.f, 0.f, 2.15f};
            nkentseu::float32 mYawRad = 0.f; // 0 = regarde vers +Z ; pi = vers -Z
            nkentseu::float32 mVitesseMarcheMps = 1.45f;
            nkentseu::float32 mSeuilAttenteM = 2.60f;
            nkentseu::float32 mSeuilRepriseM = 1.80f;
            nkentseu::float32 mPhasePas = 0.f;
            nkentseu::float32 mMinuteurPauseSec = 0.f;
            nkentseu::float32 mDerniereDistVisiteurM = 0.f;

            nkentseu::NkVector<nkentseu::math::NkVec3f> mCheminCourant;
            nkentseu::uint32 mIndexNoeudSuivant = 0u;

            // Tracés au sol et métriques objectives d'étude
            bool mAfficherTracesSol = true;
            bool mEssaiDejaExporte = false;
            nkentseu::uint32 mNumeroEssaiSession = 0u;
            nkentseu::float32 mTempsTotalSec = 0.f;
            nkentseu::float32 mChronoEtapeCouranteSec = 0.f;
            nkentseu::float32 mTempsEtapesSec[3] = {0.f, 0.f, 0.f};
            nkentseu::float32 mDistanceGuideM = 0.f;
            nkentseu::float32 mDistanceVisiteurM = 0.f;
            nkentseu::uint32 mNbAttentesGuide = 0u;
            nkentseu::uint32 mNbRecalculsDynamiques = 0u;

            nkentseu::NkVector<nkentseu::math::NkVec3f> mTraceGuide;
            nkentseu::NkVector<nkentseu::math::NkVec3f> mTraceVisiteur;
    };

} // namespace vr47
