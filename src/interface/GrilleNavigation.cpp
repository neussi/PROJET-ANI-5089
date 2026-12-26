// =============================================================================
// src/interface/GrilleNavigation.cpp — Grille dynamique 2D + A* 8-connexe +
// lissage par visibilité directe (zéro STL).
// =============================================================================
#include "interface/GrilleNavigation.h"

#include "NKTime/NkTime.h"

namespace vr47 {

    using namespace nkentseu;
    using namespace nkentseu::math;
    using namespace nkentseu::renderer;

    namespace {

        static bool PointDansAABB2DElargie(float32 x, float32 z, const NkAABB &box, float32 marge) {
            return (x >= box.min.x - marge && x <= box.max.x + marge &&
                    z >= box.min.z - marge && z <= box.max.z + marge);
        }

        struct ObstacleOriente2D {
            float32 posX = 0.f;
            float32 posZ = 0.f;
            float32 cosYaw = 1.f;
            float32 sinYaw = 0.f;
            float32 demiXElargi = 0.5f;
            float32 demiZElargi = 0.5f;
            float32 marge = 0.22f; // rayon de securite deja ajoute a demiXElargi / demiZElargi
            NkAABB aabbElargie{};
        };

        static bool PointDansOBB2D(float32 x, float32 z, const ObstacleOriente2D &ob) {
            const float32 dx = x - ob.posX;
            const float32 dz = z - ob.posZ;
            // Rotation inverse de -yawDeg dans le plan XZ du meuble :
            // localX = dx * cos(yaw) - dz * sin(yaw)
            // localZ = dx * sin(yaw) + dz * cos(yaw)
            const float32 lx =  dx * ob.cosYaw - dz * ob.sinYaw;
            const float32 lz =  dx * ob.sinYaw + dz * ob.cosYaw;
            // Decision S4-3 : zone interdite a coins arrondis. La case est bloquee si son centre
            // est a moins de la marge du rectangle REEL du meuble (demi-taille non elargie).
            // Le rectangle elargi a des coins qui depassent de marge * racine(2) et fermait le
            // passage entre chaise_1 et chaise_2 (voir docs/NAVIGATION.md, partie 5).
            const float32 ex = NkAbs(lx) - (ob.demiXElargi - ob.marge);
            const float32 ez = NkAbs(lz) - (ob.demiZElargi - ob.marge);
            const float32 exHors = (ex > 0.f) ? ex : 0.f;
            const float32 ezHors = (ez > 0.f) ? ez : 0.f;
            return exHors * exHors + ezHors * ezHors <= ob.marge * ob.marge;
        }

        // Opérations de tas binaire min sur mTasOuvert trié par mScoreF
        static void TasPousser(NkVector<int32> &tas, const NkVector<float32> &scoreF, int32 noeud) {
            tas.PushBack(noeud);
            usize i = tas.Size() - 1u;
            while (i > 0u) {
                const usize parent = (i - 1u) / 2u;
                if (scoreF[usize(tas[i])] < scoreF[usize(tas[parent])]) {
                    const int32 tmp = tas[i];
                    tas[i] = tas[parent];
                    tas[parent] = tmp;
                    i = parent;
                } else {
                    break;
                }
            }
        }

        static int32 TasExtraireMin(NkVector<int32> &tas, const NkVector<float32> &scoreF) {
            const int32 sommet = tas[0];
            const usize dernier = tas.Size() - 1u;
            tas[0] = tas[dernier];
            tas.PopBack();

            const usize n = tas.Size();
            usize i = 0u;
            while (true) {
                const usize g = 2u * i + 1u;
                const usize d = 2u * i + 2u;
                usize plusPetit = i;
                if (g < n && scoreF[usize(tas[g])] < scoreF[usize(tas[plusPetit])]) {
                    plusPetit = g;
                }
                if (d < n && scoreF[usize(tas[d])] < scoreF[usize(tas[plusPetit])]) {
                    plusPetit = d;
                }
                if (plusPetit != i) {
                    const int32 tmp = tas[i];
                    tas[i] = tas[plusPetit];
                    tas[plusPetit] = tmp;
                    i = plusPetit;
                } else {
                    break;
                }
            }
            return sommet;
        }

    } // namespace

    void GrilleNavigation::Configurer(float32 pasCelluleM,
                                      float32 rayonSecuriteM,
                                      bool utiliserOBB,
                                      bool utiliserSplattingLocal) {
        mPasCellule = NkClamp(pasCelluleM, 0.05f, 0.50f);
        mRayonSecurite = NkClamp(rayonSecuriteM, 0.10f, 0.60f);
        mUtiliserOBB = utiliserOBB;
        mOptimSplatting = utiliserSplattingLocal;
    }

    void GrilleNavigation::ReconstruireDepuisPiece(const HallPiece &hall) {
        NkChrono chrono;
        const CotesHall &c = hall.Cotes();

        mMinX = -c.longueurX * 0.5f;
        mMaxX =  c.longueurX * 0.5f;
        mMinZ = -c.largeurZ * 0.5f;
        mMaxZ =  c.largeurZ * 0.5f;

        mNbCols = int32((c.longueurX / mPasCellule) + 0.999f);
        mNbLignes = int32((c.largeurZ / mPasCellule) + 0.999f);
        if (mNbCols < 4) mNbCols = 4;
        if (mNbLignes < 4) mNbLignes = 4;

        const usize total = usize(mNbCols * mNbLignes);
        mOccupation.Resize(total);
        for (usize i = 0; i < total; ++i) {
            mOccupation[i] = 0u;
        }

        // Pré-calcul des obstacles orientés (OBB) et de leurs boîtes englobantes (AABB)
        const NkVector<MeubleHall> &meubles = hall.Meubles();
        NkVector<ObstacleOriente2D> obstacles;
        obstacles.Reserve(meubles.Size() + 2u);

        for (usize i = 0; i < meubles.Size(); ++i) {
            const MeubleHall &m = meubles[i];
            ObstacleOriente2D ob;
            ob.posX = m.posX;
            ob.posZ = m.posZ;
            const float32 rad = m.yawDeg * NK_PI_F / 180.f;
            ob.cosYaw = NkCos(rad);
            ob.sinYaw = NkSin(rad);
            ob.demiXElargi = m.taille.x * 0.5f + mRayonSecurite;
            ob.demiZElargi = m.taille.z * 0.5f + mRayonSecurite;
            ob.marge = mRayonSecurite;
            NkAABB b = m.CalculerAABBMonde();
            b.min.x -= mRayonSecurite;
            b.max.x += mRayonSecurite;
            b.min.z -= mRayonSecurite;
            b.max.z += mRayonSecurite;
            ob.aabbElargie = b;
            obstacles.PushBack(ob);
        }

        const float32 demiPilierElargi = c.pilierSection * 0.5f + mRayonSecurite;
        for (int p = 0; p < 2; ++p) {
            const float32 px = (p == 0) ? c.pilier1X : c.pilier2X;
            const float32 pz = (p == 0) ? c.pilier1Z : c.pilier2Z;
            ObstacleOriente2D ob;
            ob.posX = px;
            ob.posZ = pz;
            ob.cosYaw = 1.f;
            ob.sinYaw = 0.f;
            ob.demiXElargi = demiPilierElargi;
            ob.demiZElargi = demiPilierElargi;
            ob.marge = mRayonSecurite;
            ob.aabbElargie.min = {px - demiPilierElargi, 0.f, pz - demiPilierElargi};
            ob.aabbElargie.max = {px + demiPilierElargi, c.hauteurY, pz + demiPilierElargi};
            obstacles.PushBack(ob);
        }

        const float32 limiteMurX = c.longueurX * 0.5f - mRayonSecurite;
        const float32 limiteMurZ = c.largeurZ * 0.5f - mRayonSecurite;
        int32 occupees = 0;

        if (!mOptimSplatting) {
            // Mode de référence avant optimisation S4 : balayage exhaustif O(nbCellules * nbObstacles)
            for (int32 lig = 0; lig < mNbLignes; ++lig) {
                for (int32 col = 0; col < mNbCols; ++col) {
                    const NkVec3f centre = CelluleVersMonde(col, lig);
                    bool bloque = false;

                    if (centre.x <= -limiteMurX || centre.x >= limiteMurX ||
                        centre.z <= -limiteMurZ || centre.z >= limiteMurZ) {
                        bloque = true;
                    } else {
                        for (usize k = 0; k < obstacles.Size(); ++k) {
                            const bool touche = mUtiliserOBB
                                ? PointDansOBB2D(centre.x, centre.z, obstacles[k])
                                : PointDansAABB2DElargie(centre.x, centre.z, obstacles[k].aabbElargie, 0.f);
                            if (touche) {
                                bloque = true;
                                break;
                            }
                        }
                    }

                    if (bloque) {
                        mOccupation[usize(lig * mNbCols + col)] = 1u;
                        ++occupees;
                    }
                }
            }
        } else {
            // Mode optimisé S4 (Localized Bounding-Box Splatting) :
            // 1) Marquage direct des bordures de murs sans parcourir l'intérieur libre
            for (int32 lig = 0; lig < mNbLignes; ++lig) {
                const float32 cz = mMinZ + (float32(lig) + 0.5f) * mPasCellule;
                if (cz <= -limiteMurZ || cz >= limiteMurZ) {
                    const usize baseLig = usize(lig * mNbCols);
                    for (int32 col = 0; col < mNbCols; ++col) {
                        if (mOccupation[baseLig + usize(col)] == 0u) {
                            mOccupation[baseLig + usize(col)] = 1u;
                            ++occupees;
                        }
                    }
                } else {
                    for (int32 col = 0; col < mNbCols; ++col) {
                        const float32 cx = mMinX + (float32(col) + 0.5f) * mPasCellule;
                        if (cx <= -limiteMurX) {
                            const usize idx = usize(lig * mNbCols + col);
                            if (mOccupation[idx] == 0u) {
                                mOccupation[idx] = 1u;
                                ++occupees;
                            }
                        } else {
                            break;
                        }
                    }
                    for (int32 col = mNbCols - 1; col >= 0; --col) {
                        const float32 cx = mMinX + (float32(col) + 0.5f) * mPasCellule;
                        if (cx >= limiteMurX) {
                            const usize idx = usize(lig * mNbCols + col);
                            if (mOccupation[idx] == 0u) {
                                mOccupation[idx] = 1u;
                                ++occupees;
                            }
                        } else {
                            break;
                        }
                    }
                }
            }

            // 2) Projection locale de chaque obstacle uniquement sur sa sous-fenêtre de cellules
            const float32 invPas = 1.0f / mPasCellule;
            for (usize k = 0; k < obstacles.Size(); ++k) {
                const ObstacleOriente2D &ob = obstacles[k];
                int32 cMin = int32((ob.aabbElargie.min.x - mMinX) * invPas) - 1;
                int32 cMax = int32((ob.aabbElargie.max.x - mMinX) * invPas) + 1;
                int32 lMin = int32((ob.aabbElargie.min.z - mMinZ) * invPas) - 1;
                int32 lMax = int32((ob.aabbElargie.max.z - mMinZ) * invPas) + 1;
                cMin = NkClamp(cMin, 0, mNbCols - 1);
                cMax = NkClamp(cMax, 0, mNbCols - 1);
                lMin = NkClamp(lMin, 0, mNbLignes - 1);
                lMax = NkClamp(lMax, 0, mNbLignes - 1);

                for (int32 lig = lMin; lig <= lMax; ++lig) {
                    const float32 cz = mMinZ + (float32(lig) + 0.5f) * mPasCellule;
                    const usize baseLig = usize(lig * mNbCols);
                    for (int32 col = cMin; col <= cMax; ++col) {
                        const usize idx = baseLig + usize(col);
                        if (mOccupation[idx] != 0u) {
                            continue;
                        }
                        const float32 cx = mMinX + (float32(col) + 0.5f) * mPasCellule;
                        const bool touche = mUtiliserOBB
                            ? PointDansOBB2D(cx, cz, ob)
                            : PointDansAABB2DElargie(cx, cz, ob.aabbElargie, 0.f);
                        if (touche) {
                            mOccupation[idx] = 1u;
                            ++occupees;
                        }
                    }
                }
            }
        }

        mNbOccupees = occupees;
        mDernierTempsGrilleUs = chrono.Elapsed().seconds * 1e6;
    }

    bool GrilleNavigation::MondeVersCellule(float32 x, float32 z, int32 &colOut, int32 &ligOut) const {
        if (mNbCols <= 0 || mNbLignes <= 0) {
            return false;
        }
        colOut = int32((x - mMinX) / mPasCellule);
        ligOut = int32((z - mMinZ) / mPasCellule);
        colOut = NkClamp(colOut, 0, mNbCols - 1);
        ligOut = NkClamp(ligOut, 0, mNbLignes - 1);
        return true;
    }

    NkVec3f GrilleNavigation::CelluleVersMonde(int32 col, int32 lig) const {
        return {
            mMinX + (float32(col) + 0.5f) * mPasCellule,
            0.f,
            mMinZ + (float32(lig) + 0.5f) * mPasCellule
        };
    }

    bool GrilleNavigation::CelluleValide(int32 col, int32 lig) const {
        return col >= 0 && col < mNbCols && lig >= 0 && lig < mNbLignes;
    }

    bool GrilleNavigation::CelluleLibre(int32 col, int32 lig) const {
        if (!CelluleValide(col, lig)) {
            return false;
        }
        return mOccupation[usize(lig * mNbCols + col)] == 0u;
    }

    bool GrilleNavigation::PointMondeEstLibre(float32 x, float32 z) const {
        if (x < mMinX || x > mMaxX || z < mMinZ || z > mMaxZ) {
            return false;
        }
        int32 col = 0, lig = 0;
        if (!MondeVersCellule(x, z, col, lig)) {
            return false;
        }
        return CelluleLibre(col, lig);
    }

    bool GrilleNavigation::TrouverCelluleLibreProche(int32 colCible, int32 ligCible,
                                                     int32 rayonMaxCellules,
                                                     int32 &colLibreOut, int32 &ligLibreOut) const {
        if (CelluleLibre(colCible, ligCible)) {
            colLibreOut = colCible;
            ligLibreOut = ligCible;
            return true;
        }
        float32 meilleureDist2 = 1e9f;
        bool trouve = false;
        for (int32 r = 1; r <= rayonMaxCellules; ++r) {
            for (int32 dz = -r; dz <= r; ++dz) {
                for (int32 dx = -r; dx <= r; ++dx) {
                    if (dx != -r && dx != r && dz != -r && dz != r) {
                        continue;
                    }
                    const int32 c = colCible + dx;
                    const int32 l = ligCible + dz;
                    if (CelluleLibre(c, l)) {
                        const float32 d2 = float32(dx * dx + dz * dz);
                        if (d2 < meilleureDist2) {
                            meilleureDist2 = d2;
                            colLibreOut = c;
                            ligLibreOut = l;
                            trouve = true;
                        }
                    }
                }
            }
            if (trouve) {
                return true;
            }
        }
        return false;
    }

    bool GrilleNavigation::LigneDeVueLibre(const NkVec3f &a, const NkVec3f &b) const {
        const float32 dx = b.x - a.x;
        const float32 dz = b.z - a.z;
        const float32 dist = NkSqrt(dx * dx + dz * dz);
        if (dist <= 1e-4f) {
            return PointMondeEstLibre(a.x, a.z);
        }

        const float32 invDist = 1.f / dist;
        const float32 nx = -dz * invDist;
        const float32 nz =  dx * invDist;
        const float32 demiLargeurFaisceau = 0.05f;

        const float32 pas = mPasCellule * 0.35f;
        const int32 nbPas = int32(dist / pas) + 1;
        for (int32 s = 0; s <= nbPas; ++s) {
            const float32 t = float32(s) / float32(nbPas);
            const float32 px = a.x + dx * t;
            const float32 pz = a.z + dz * t;
            if (!PointMondeEstLibre(px, pz) ||
                !PointMondeEstLibre(px + nx * demiLargeurFaisceau, pz + nz * demiLargeurFaisceau) ||
                !PointMondeEstLibre(px - nx * demiLargeurFaisceau, pz - nz * demiLargeurFaisceau)) {
                return false;
            }
        }
        return true;
    }

    void GrilleNavigation::LisserCheminParVisibilite(const NkVector<NkVec3f> &brut,
                                                     NkVector<NkVec3f> &lisseOut) const {
        lisseOut.Clear();
        if (brut.Empty()) {
            return;
        }
        if (brut.Size() <= 2u) {
            for (usize i = 0; i < brut.Size(); ++i) {
                lisseOut.PushBack(brut[i]);
            }
            return;
        }

        usize ancrage = 0u;
        lisseOut.PushBack(brut[0]);

        while (ancrage + 1u < brut.Size()) {
            usize plusLoin = ancrage + 1u;
            for (usize candidat = brut.Size() - 1u; candidat > ancrage + 1u; --candidat) {
                if (LigneDeVueLibre(brut[ancrage], brut[candidat])) {
                    plusLoin = candidat;
                    break;
                }
            }
            lisseOut.PushBack(brut[plusLoin]);
            ancrage = plusLoin;
        }
    }

    bool GrilleNavigation::CalculerCheminAStar(const NkVec3f &departMonde,
                                               const NkVec3f &arriveeMonde,
                                               NkVector<NkVec3f> &cheminLisseOut) {
        NkChrono chrono;
        cheminLisseOut.Clear();
        mDernierNbNoeudsBruts = 0;
        mDernierNbNoeudsLisses = 0;

        if (mNbCols <= 0 || mNbLignes <= 0) {
            mDernierTempsAStarUs = chrono.Elapsed().seconds * 1e6;
            return false;
        }

        int32 colDep = 0, ligDep = 0;
        int32 colArr = 0, ligArr = 0;
        MondeVersCellule(departMonde.x, departMonde.z, colDep, ligDep);
        MondeVersCellule(arriveeMonde.x, arriveeMonde.z, colArr, ligArr);

        if (!TrouverCelluleLibreProche(colDep, ligDep, 6, colDep, ligDep) ||
            !TrouverCelluleLibreProche(colArr, ligArr, 6, colArr, ligArr)) {
            mDernierTempsAStarUs = chrono.Elapsed().seconds * 1e6;
            return false;
        }

        const int32 idxDep = ligDep * mNbCols + colDep;
        const int32 idxArr = ligArr * mNbCols + colArr;

        if (idxDep == idxArr) {
            cheminLisseOut.PushBack({departMonde.x, 0.f, departMonde.z});
            const NkVec3f cibleExacte = PointMondeEstLibre(arriveeMonde.x, arriveeMonde.z)
                                            ? NkVec3f{arriveeMonde.x, 0.f, arriveeMonde.z}
                                            : CelluleVersMonde(colArr, ligArr);
            cheminLisseOut.PushBack(cibleExacte);
            mDernierNbNoeudsBruts = 2;
            mDernierNbNoeudsLisses = 2;
            mDernierTempsAStarUs = chrono.Elapsed().seconds * 1e6;
            return true;
        }

        const usize total = usize(mNbCols * mNbLignes);
        mScoreG.Resize(total);
        mScoreF.Resize(total);
        mParent.Resize(total);
        mEtatNoeud.Resize(total);
        for (usize i = 0; i < total; ++i) {
            mScoreG[i] = 1e9f;
            mScoreF[i] = 1e9f;
            mParent[i] = -1;
            mEtatNoeud[i] = 0u;
        }
        mTasOuvert.Clear();

        auto heuristiqueOctile = [&](int32 c, int32 l) -> float32 {
            const int32 dx = (c > colArr) ? (c - colArr) : (colArr - c);
            const int32 dz = (l > ligArr) ? (l - ligArr) : (ligArr - l);
            const int32 dMin = (dx < dz) ? dx : dz;
            const int32 dMax = (dx > dz) ? dx : dz;
            return float32(dMin) * 1.41421356f + float32(dMax - dMin);
        };

        mScoreG[usize(idxDep)] = 0.f;
        mScoreF[usize(idxDep)] = heuristiqueOctile(colDep, ligDep);
        mEtatNoeud[usize(idxDep)] = 1u;
        TasPousser(mTasOuvert, mScoreF, idxDep);

        static const int32 kDirs[8][2] = {
            { 1,  0}, {-1,  0}, { 0,  1}, { 0, -1},
            { 1,  1}, { 1, -1}, {-1,  1}, {-1, -1}
        };
        static const float32 kCouts[8] = {
            1.f, 1.f, 1.f, 1.f,
            1.41421356f, 1.41421356f, 1.41421356f, 1.41421356f
        };

        bool atteint = false;
        while (!mTasOuvert.Empty()) {
            const int32 courant = TasExtraireMin(mTasOuvert, mScoreF);
            if (mEtatNoeud[usize(courant)] == 2u) {
                continue;
            }
            mEtatNoeud[usize(courant)] = 2u;

            if (courant == idxArr) {
                atteint = true;
                break;
            }

            const int32 cc = courant % mNbCols;
            const int32 cl = courant / mNbCols;
            const float32 gCourant = mScoreG[usize(courant)];

            for (int32 d = 0; d < 8; ++d) {
                const int32 dx = kDirs[d][0];
                const int32 dz = kDirs[d][1];
                const int32 vc = cc + dx;
                const int32 vl = cl + dz;
                if (!CelluleLibre(vc, vl)) {
                    continue;
                }
                // Interdire de couper les coins d'obstacles en diagonale
                if (dx != 0 && dz != 0) {
                    if (!CelluleLibre(cc + dx, cl) || !CelluleLibre(cc, cl + dz)) {
                        continue;
                    }
                }

                const int32 idxVoisin = vl * mNbCols + vc;
                if (mEtatNoeud[usize(idxVoisin)] == 2u) {
                    continue;
                }

                const float32 nouvG = gCourant + kCouts[d];
                if (nouvG < mScoreG[usize(idxVoisin)]) {
                    mScoreG[usize(idxVoisin)] = nouvG;
                    mScoreF[usize(idxVoisin)] = nouvG + heuristiqueOctile(vc, vl);
                    mParent[usize(idxVoisin)] = courant;
                    mEtatNoeud[usize(idxVoisin)] = 1u;
                    TasPousser(mTasOuvert, mScoreF, idxVoisin);
                }
            }
        }

        if (!atteint) {
            mDernierTempsAStarUs = chrono.Elapsed().seconds * 1e6;
            return false;
        }

        // Reconstruction à rebours puis inversion
        NkVector<int32> pileCellules;
        for (int32 cur = idxArr; cur != -1; cur = mParent[usize(cur)]) {
            pileCellules.PushBack(cur);
        }

        NkVector<NkVec3f> cheminBrut;
        cheminBrut.Reserve(pileCellules.Size() + 1u);
        if (PointMondeEstLibre(departMonde.x, departMonde.z)) {
            cheminBrut.PushBack({departMonde.x, 0.f, departMonde.z});
        }
        for (usize k = pileCellules.Size(); k > 0u; --k) {
            const int32 cell = pileCellules[k - 1u];
            if (k == pileCellules.Size() && !cheminBrut.Empty()) {
                continue;
            }
            cheminBrut.PushBack(CelluleVersMonde(cell % mNbCols, cell / mNbCols));
        }
        if (PointMondeEstLibre(arriveeMonde.x, arriveeMonde.z) && !cheminBrut.Empty()) {
            cheminBrut[cheminBrut.Size() - 1u] = {arriveeMonde.x, 0.f, arriveeMonde.z};
        }

        mDernierNbNoeudsBruts = uint32(cheminBrut.Size());
        LisserCheminParVisibilite(cheminBrut, cheminLisseOut);
        mDernierNbNoeudsLisses = uint32(cheminLisseOut.Size());
        mDernierTempsAStarUs = chrono.Elapsed().seconds * 1e6;
        return !cheminLisseOut.Empty();
    }

    void GrilleNavigation::SoumettreCheminEtGrille3D(NkRender3D *r3d,
                                                     NkMeshSystem *meshes,
                                                     const NkVector<NkVec3f> &cheminActif,
                                                     uint32 indexSegmentCourant,
                                                     bool afficherCellulesOccupees) const {
        if (!r3d || !meshes) {
            return;
        }
        const NkMeshHandle cube = meshes->GetCube();
        const NkMeshHandle sphere = meshes->GetSphere();

        // Option de diagnostic : pavés rouges plats sur les cellules occupées de la grille
        if (afficherCellulesOccupees && mNbCols > 0 && mNbLignes > 0) {
            const float32 taillePave = mPasCellule * 0.72f;
            for (int32 lig = 0; lig < mNbLignes; lig += 1) {
                for (int32 col = 0; col < mNbCols; col += 1) {
                    if (mOccupation[usize(lig * mNbCols + col)] != 0u) {
                        const NkVec3f p = CelluleVersMonde(col, lig);
                        NkDrawCall3D dc;
                        dc.mesh = cube;
                        dc.transform = NkMat4f::Translate({p.x, 0.008f, p.z}) *
                                       NkMat4f::Scale({taillePave, 0.008f, taillePave});
                        dc.aabb = {{p.x - taillePave, 0.f, p.z - taillePave},
                                   {p.x + taillePave, 0.03f, p.z + taillePave}};
                        dc.tint = {0.82f, 0.22f, 0.18f};
                        dc.roughness = 0.8f;
                        dc.metallic = 0.f;
                        dc.castShadow = false;
                        r3d->Submit(dc);
                    }
                }
            }
        }

        // Ruban directionnel de l'itinéraire A* lissé actif devant le guide
        if (cheminActif.Size() < 2u) {
            return;
        }
        const usize debut = (indexSegmentCourant < cheminActif.Size()) ? usize(indexSegmentCourant) : 0u;
        for (usize i = debut; i + 1u < cheminActif.Size(); ++i) {
            const NkVec3f a = cheminActif[i];
            const NkVec3f b = cheminActif[i + 1u];
            const float32 dx = b.x - a.x;
            const float32 dz = b.z - a.z;
            const float32 len = NkSqrt(dx * dx + dz * dz);
            if (len < 0.02f) {
                continue;
            }
            const float32 angleYaw = NkAtan2(dx, dz);
            const NkVec3f mid = {(a.x + b.x) * 0.5f, 0.014f, (a.z + b.z) * 0.5f};

            NkDrawCall3D seg;
            seg.mesh = cube;
            seg.transform = NkMat4f::Translate(mid) *
                            NkMat4f::RotationY(NkAngle::FromRad(angleYaw)) *
                            NkMat4f::Scale({0.075f, 0.012f, len});
            const float32 r = len * 0.5f + 0.1f;
            seg.aabb = {{mid.x - r, 0.f, mid.z - r}, {mid.x + r, 0.05f, mid.z + r}};
            seg.tint = {0.20f, 0.88f, 0.55f};
            seg.roughness = 0.35f;
            seg.metallic = 0.05f;
            seg.castShadow = false;
            r3d->Submit(seg);

            NkDrawCall3D jalon;
            jalon.mesh = sphere;
            jalon.transform = NkMat4f::Translate({b.x, 0.03f, b.z}) *
                              NkMat4f::Scale({0.08f, 0.04f, 0.08f});
            jalon.aabb = {{b.x - 0.08f, 0.f, b.z - 0.08f}, {b.x + 0.08f, 0.08f, b.z + 0.08f}};
            jalon.tint = {0.30f, 0.96f, 0.72f};
            jalon.roughness = 0.3f;
            jalon.metallic = 0.f;
            jalon.castShadow = false;
            r3d->Submit(jalon);
        }
    }

} // namespace vr47
