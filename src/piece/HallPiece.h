#pragma once
// =============================================================================
// src/piece/HallPiece.h — Modélisation 1:1 du hall, mètre virtuel, chargement
// et sauvegarde des >= 5 meubles depuis fichiers (Module Patrice Eugene).
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

namespace vr47 {

    struct ConfigMoteur {
        nkentseu::NkString backend = "opengl";
        nkentseu::uint32 largeurFenetre = 1280;
        nkentseu::uint32 hauteurFenetre = 720;
        nkentseu::float32 ipdMm = 63.0f;
        bool predictionPose = true;
        nkentseu::int32 modeDeplacement = 0; // 0 = continu confort, 1 = teleportation
        nkentseu::float32 vitesseContinueMps = 2.20f;
        bool stereo = true;
        bool instancingMeubles = true;
        nkentseu::float32 echelleRendu = 1.00f;
        nkentseu::float32 pasGrilleM = 0.15f;
        nkentseu::float32 rayonSecuriteM = 0.22f;
        bool collisionGrilleOBB = true;
        bool optimSplattingGrille = true;
        bool chargerSauvegardeAuto = true;
    };

    struct CotesHall {
        nkentseu::float32 longueurX = 10.40f;
        nkentseu::float32 largeurZ = 7.60f;
        nkentseu::float32 hauteurY = 3.20f;
        nkentseu::float32 epaisseurMur = 0.16f;
        nkentseu::float32 porteLargeur = 1.80f;
        nkentseu::float32 porteHauteur = 2.20f;
        nkentseu::float32 porteX = 0.00f;
        nkentseu::float32 pilierSection = 0.40f;
        nkentseu::float32 pilier1X = -2.20f;
        nkentseu::float32 pilier1Z = 0.20f;
        nkentseu::float32 pilier2X = 2.20f;
        nkentseu::float32 pilier2Z = 0.20f;
        nkentseu::float32 metreX = -1.35f;
        nkentseu::float32 metreZ = 2.65f;
        nkentseu::float32 departVisiteurX = 0.00f;
        nkentseu::float32 departVisiteurZ = 3.10f;
        nkentseu::float32 departGuideX = 0.00f;
        nkentseu::float32 departGuideZ = 2.15f;
        nkentseu::float32 hauteurYeux = 1.68f;
    };

    struct MeubleHall {
        nkentseu::NkString id;
        nkentseu::NkString type;
        nkentseu::float32 posX = 0.f;
        nkentseu::float32 posZ = 0.f;
        nkentseu::float32 yawDeg = 0.f;
        nkentseu::math::NkVec3f taille = {0.5f, 0.5f, 0.5f};
        nkentseu::math::NkVec3f couleur = {0.6f, 0.5f, 0.4f};
        bool mobile = true;
        nkentseu::int32 etapeCible = 0; // 1=Guichet, 2=Tableau, 3=Point d'eau

        nkentseu::renderer::NkAABB CalculerAABBMonde() const;
    };

    bool ChargerConfigMoteur(const char *chemin, ConfigMoteur &outCfg);

    class HallPiece {
        public:
            bool ChargerDepuisFichiers(const char *cheminPiece, const char *cheminMeubles);
            bool SauvegarderArrangement(const char *cheminSauvegarde) const;
            bool RechargerArrangement(const char *cheminSauvegarde);
            bool VerifierIntegritePersistance(const char *cheminTemporaire) const;
            void ReinitialiserArrangementInitial();

            const CotesHall &Cotes() const { return mCotes; }
            const nkentseu::NkVector<MeubleHall> &Meubles() const { return mMeubles; }
            nkentseu::NkVector<MeubleHall> &MeublesMutables() { return mMeubles; }

            // Point d'accueil devant la destination d'étape (1..3) pour le guide virtuel
            bool ObtenirCibleEtape(nkentseu::int32 numeroEtape, nkentseu::math::NkVec3f &posOut,
                                   nkentseu::NkString &nomOut) const;

            // Sélection au rayon 3D d'un meuble mobile (retourne l'indice ou -1)
            nkentseu::int32 TrouverMeubleVise(const nkentseu::math::NkVec3f &origine,
                                              const nkentseu::math::NkVec3f &direction,
                                              nkentseu::float32 distMax,
                                              nkentseu::float32 &distImpactOut) const;

            // Déplace un meuble mobile s'il ne chevauche ni les murs, ni les piliers, ni un autre meuble
            bool DeplacerMeuble(nkentseu::int32 indexMeuble, nkentseu::float32 nouvX,
                                nkentseu::float32 nouvZ, nkentseu::float32 deltaYawDeg = 0.f);

            // Vérifie qu'une position (x, z) au sol est libre pour le visiteur
            bool PositionVisiteurValide(nkentseu::float32 x, nkentseu::float32 z,
                                        nkentseu::float32 rayonVisiteur = 0.25f) const;

            // Applique ou retire la perturbation standardisée du protocole ANI-IA-5089 (chaise_2)
            bool AppliquerPerturbationProtocole(bool fermerPassageChaises);

            // Teste si un segment 3D coupe un pilier ou un meuble haut (occlusion acoustique 3 rayons)
            bool SegmentCoupeObstacleAcoustique(const nkentseu::math::NkVec3f &a,
                                                const nkentseu::math::NkVec3f &b) const;

            // Soumet l'architecture du hall, le mètre virtuel de 1,00 m (gradué tous les 10 cm) et les meubles
            void SoumettreGeometrie(nkentseu::renderer::NkRender3D *r3d,
                                    nkentseu::renderer::NkMeshSystem *meshes,
                                    nkentseu::int32 indexSurvole,
                                    nkentseu::int32 indexSaisi,
                                    nkentseu::int32 etapeActive,
                                    nkentseu::float32 tempsAnim,
                                    bool activerInstancing) const;

        private:
            bool PositionEstLibrePourMeuble(nkentseu::int32 indexIgnore,
                                            const nkentseu::renderer::NkAABB &boiteCandidate) const;

            CotesHall mCotes;
            nkentseu::NkVector<MeubleHall> mMeubles;
            nkentseu::NkVector<MeubleHall> mMeublesInitiaux;
    };

} // namespace vr47
