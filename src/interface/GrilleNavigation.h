#pragma once
// =============================================================================
// src/interface/GrilleNavigation.h — Grille dynamique 2D, recherche de chemin
// A* 8-connexe (tas binaire sur NkVector, zéro STL) et lissage par visibilité
// (string-pulling) pour le sujet VR-47.
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NKMath.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include "piece/HallPiece.h"

namespace vr47 {

    class GrilleNavigation {
        public:
            void Configurer(nkentseu::float32 pasCelluleM,
                            nkentseu::float32 rayonSecuriteM,
                            bool utiliserOBB = true,
                            bool utiliserSplattingLocal = true);

            void DefinirModeOBB(bool actif) { mUtiliserOBB = actif; }
            bool ModeOBBActif() const { return mUtiliserOBB; }
            void DefinirOptimSplatting(bool actif) { mOptimSplatting = actif; }
            bool OptimSplattingActive() const { return mOptimSplatting; }

            // Reconstruit la grille d'occupation 2D à partir des murs, piliers et meubles du hall.
            // Mesure exactement le temps de reconstruction en microsecondes via NkChrono.
            void ReconstruireDepuisPiece(const HallPiece &hall);

            // Calcule un chemin A* 8-connexe sans coupe de coin puis le lisse par visibilité directe.
            // Retourne true si un itinéraire valide est trouvé.
            bool CalculerCheminAStar(const nkentseu::math::NkVec3f &departMonde,
                                     const nkentseu::math::NkVec3f &arriveeMonde,
                                     nkentseu::NkVector<nkentseu::math::NkVec3f> &cheminLisseOut);

            bool PointMondeEstLibre(nkentseu::float32 x, nkentseu::float32 z) const;
            bool LigneDeVueLibre(const nkentseu::math::NkVec3f &a, const nkentseu::math::NkVec3f &b) const;

            // Métrologie temps réel (microsecondes et dimensions de la grille)
            nkentseu::int32 NbColonnes() const { return mNbCols; }
            nkentseu::int32 NbLignes() const { return mNbLignes; }
            nkentseu::int32 NbCellulesTotales() const { return mNbCols * mNbLignes; }
            nkentseu::int32 NbCellulesOccupees() const { return mNbOccupees; }
            nkentseu::float32 PasCelluleM() const { return mPasCellule; }
            nkentseu::float32 RayonSecuriteM() const { return mRayonSecurite; }
            nkentseu::float64 DernierTempsGrilleUs() const { return mDernierTempsGrilleUs; }
            nkentseu::float64 DernierTempsAStarUs() const { return mDernierTempsAStarUs; }
            nkentseu::uint32 DernierNbNoeudsBruts() const { return mDernierNbNoeudsBruts; }
            nkentseu::uint32 DernierNbNoeudsLisses() const { return mDernierNbNoeudsLisses; }

            // Rendu 3D au sol du chemin actif et (en option) des cellules occupées de la grille
            void SoumettreCheminEtGrille3D(nkentseu::renderer::NkRender3D *r3d,
                                           nkentseu::renderer::NkMeshSystem *meshes,
                                           const nkentseu::NkVector<nkentseu::math::NkVec3f> &cheminActif,
                                           nkentseu::uint32 indexSegmentCourant,
                                           bool afficherCellulesOccupees) const;

        private:
            bool MondeVersCellule(nkentseu::float32 x, nkentseu::float32 z,
                                  nkentseu::int32 &colOut, nkentseu::int32 &ligOut) const;
            nkentseu::math::NkVec3f CelluleVersMonde(nkentseu::int32 col, nkentseu::int32 lig) const;
            bool CelluleValide(nkentseu::int32 col, nkentseu::int32 lig) const;
            bool CelluleLibre(nkentseu::int32 col, nkentseu::int32 lig) const;
            bool TrouverCelluleLibreProche(nkentseu::int32 colCible, nkentseu::int32 ligCible,
                                           nkentseu::int32 rayonMaxCellules,
                                           nkentseu::int32 &colLibreOut, nkentseu::int32 &ligLibreOut) const;
            void LisserCheminParVisibilite(const nkentseu::NkVector<nkentseu::math::NkVec3f> &brut,
                                           nkentseu::NkVector<nkentseu::math::NkVec3f> &lisseOut) const;

            nkentseu::float32 mPasCellule = 0.15f;
            nkentseu::float32 mRayonSecurite = 0.22f;
            bool mUtiliserOBB = true;
            bool mOptimSplatting = true;
            nkentseu::float32 mMinX = -5.20f;
            nkentseu::float32 mMinZ = -3.80f;
            nkentseu::float32 mMaxX = 5.20f;
            nkentseu::float32 mMaxZ = 3.80f;
            nkentseu::int32 mNbCols = 0;
            nkentseu::int32 mNbLignes = 0;
            nkentseu::int32 mNbOccupees = 0;

            nkentseu::NkVector<nkentseu::uint8> mOccupation; // 0 = libre, 1 = occupé

            // Tampons de travail A* réutilisés sans réallocation à chaque recalcul
            nkentseu::NkVector<nkentseu::float32> mScoreG;
            nkentseu::NkVector<nkentseu::float32> mScoreF;
            nkentseu::NkVector<nkentseu::int32> mParent;
            nkentseu::NkVector<nkentseu::uint8> mEtatNoeud; // 0 = vierge, 1 = ouvert, 2 = fermé
            nkentseu::NkVector<nkentseu::int32> mTasOuvert;

            nkentseu::float64 mDernierTempsGrilleUs = 0.0;
            nkentseu::float64 mDernierTempsAStarUs = 0.0;
            nkentseu::uint32 mDernierNbNoeudsBruts = 0;
            nkentseu::uint32 mDernierNbNoeudsLisses = 0;
    };

} // namespace vr47
