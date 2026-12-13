#pragma once
// =============================================================================
// src/interface/AudioSpatial.h — Son 3D spatialisé (NKAudio + HRTF synthétique)
// placé sur le guide virtuel et les destinations du hall (zéro STL).
// =============================================================================
#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"
#include "NKAudio/NkAudio.h"

namespace vr47 {

    enum class TypeSonVR47 : nkentseu::uint32 {
        DEPART_VISITE = 0,
        ETAPE_ATTEINTE = 1,
        APPEL_ATTENTE_GUIDE = 2,
        POSE_MEUBLE = 3,
        VISITE_TERMINEE = 4
    };

    class AudioSpatial {
        public:
            bool Initialiser();
            void Fermer();

            bool EstInitialise() const { return mInitialise; }
            bool HrtfActif() const { return mHrtfActif; }
            bool ModeSilencieuxSecours() const { return mModeNullOutput; }

            // Synchronise les oreilles 3D avec la pose monde de la tête du visiteur
            void MettreAJourEcouteur(const nkentseu::math::NkVec3f &posTeteMonde,
                                     const nkentseu::math::NkVec3f &dirAvantMonde,
                                     const nkentseu::math::NkVec3f &dirHautMonde);

            // Déclenche un son ponctuel spatialisé en 3D à une coordonnée monde précise
            void JouerSonSpatial3D(TypeSonVR47 type,
                                   const nkentseu::math::NkVec3f &positionMonde,
                                   nkentseu::float32 gain = 0.70f);

            // Balise sonore douce continue portée par le guide virtuel pendant la marche
            void MettreAJourBaliseGuide(const nkentseu::math::NkVec3f &posGuideMonde, bool guideActif);

        private:
            bool mInitialise = false;
            bool mHrtfActif = false;
            bool mModeNullOutput = false;

            nkentseu::audio::AudioSample mSonDepart{};
            nkentseu::audio::AudioSample mSonEtape{};
            nkentseu::audio::AudioSample mSonAppelGuide{};
            nkentseu::audio::AudioSample mSonPoseMeuble{};
            nkentseu::audio::AudioSample mSonFinVisite{};
            nkentseu::audio::AudioSample mSonBaliseGuide{};

            nkentseu::audio::AudioHandle mVoixBaliseGuide{};
    };

} // namespace vr47
