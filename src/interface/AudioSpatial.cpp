// =============================================================================
// src/interface/AudioSpatial.cpp — Synthèse harmonique sans fichier binaire
// lourd (.wav/.ogg interdits dans Git) et spatialisation 3D HRTF via NKAudio.
// =============================================================================
#include "interface/AudioSpatial.h"

#include "NKLogger/NkLog.h"

namespace vr47 {

    using namespace nkentseu;
    using namespace nkentseu::math;
    using namespace nkentseu::audio;

    bool AudioSpatial::Initialiser() {
        if (mInitialise) {
            return true;
        }

        AudioEngine &eng = AudioEngine::Instance();
        AudioEngineConfig cfg;
        cfg.backend = AudioBackendType::AUTO;
        cfg.sampleRate = AUDIO_DEFAULT_SAMPLE_RATE;
        cfg.channels = 2;
        cfg.bufferSize = 512;
        cfg.enableHrtf = true;
        cfg.enableDoppler = false;
        cfg.masterVolume = 0.80f;

        if (!eng.Initialize(cfg)) {
            // Repli propre sur NULL_OUTPUT si aucun périphérique audio matériel n'est disponible
            cfg.backend = AudioBackendType::NULL_OUTPUT;
            if (!eng.Initialize(cfg)) {
                logger.Warnf("[VR47/Audio] Impossible d'initialiser NKAudio (meme en NULL_OUTPUT)\n");
                return false;
            }
            mModeNullOutput = true;
        }

        mHrtfActif = eng.GenerateSyntheticHrtf(128, 36, 9);

        // Synthèse procédurale des 6 signatures sonores spatialisées dans l'espace 3D
        AdsrEnvelope envCourt;
        envCourt.attackTime = 0.01f;
        envCourt.decayTime = 0.08f;
        envCourt.sustainLevel = 0.45f;
        envCourt.releaseTime = 0.22f;

        const float32 accordDepart[3] = {440.0f, 554.37f, 659.25f}; // La majeur
        mSonDepart = AudioGenerator::GenerateChord(accordDepart, 3, 0.42f);
        AudioGenerator::ApplyEnvelope(mSonDepart, envCourt);

        const float32 accordEtape[3] = {523.25f, 659.25f, 783.99f}; // Do majeur clair
        mSonEtape = AudioGenerator::GenerateChord(accordEtape, 3, 0.50f);
        AudioGenerator::ApplyEnvelope(mSonEtape, envCourt);

        const float32 accordAppel[2] = {392.0f, 587.33f}; // Quinte douce d'appel du guide
        mSonAppelGuide = AudioGenerator::GenerateChord(accordAppel, 2, 0.36f);
        AudioGenerator::ApplyEnvelope(mSonAppelGuide, envCourt);

        mSonPoseMeuble = AudioGenerator::GenerateTone(280.0f, 0.12f, WaveformType::TRIANGLE,
                                                      AUDIO_DEFAULT_SAMPLE_RATE, 0.55f);
        AdsrEnvelope envClic;
        envClic.attackTime = 0.004f;
        envClic.decayTime = 0.04f;
        envClic.sustainLevel = 0.20f;
        envClic.releaseTime = 0.06f;
        AudioGenerator::ApplyEnvelope(mSonPoseMeuble, envClic);

        const float32 accordFin[4] = {523.25f, 659.25f, 783.99f, 1046.50f};
        mSonFinVisite = AudioGenerator::GenerateChord(accordFin, 4, 0.75f);
        AdsrEnvelope envLong;
        envLong.attackTime = 0.02f;
        envLong.decayTime = 0.15f;
        envLong.sustainLevel = 0.55f;
        envLong.releaseTime = 0.38f;
        AudioGenerator::ApplyEnvelope(mSonFinVisite, envLong);

        // Balise harmonique très douce portée par le guide en mouvement (repère auditif 3D)
        const float32 freqBalise[2] = {220.0f, 330.0f};
        const float32 ampBalise[2] = {0.16f, 0.09f};
        mSonBaliseGuide = AudioGenerator::GenerateChord(freqBalise, 2, 1.60f, ampBalise);
        AudioGenerator::ApplyLfo(mSonBaliseGuide, 1.25f, 0.45f, WaveformType::SINE);

        // Clic court de confirmation d'interface (non spatialisé : même niveau dans les deux oreilles)
        mSonClicUI = AudioGenerator::GenerateTone(660.0f, 0.065f, WaveformType::SINE,
                                                  AUDIO_DEFAULT_SAMPLE_RATE, 0.45f);
        AudioGenerator::ApplyEnvelope(mSonClicUI, envClic);

        mInitialise = true;
        logger.Infof("[VR47/Audio] NKAudio initialise (HRTF=%s, secoursNull=%s)\n",
                     mHrtfActif ? "OUI" : "NON", mModeNullOutput ? "OUI" : "NON");
        return true;
    }

    void AudioSpatial::Fermer() {
        if (!mInitialise) {
            return;
        }
        AudioEngine &eng = AudioEngine::Instance();
        if (mVoixBaliseGuide.IsValid()) {
            eng.Stop(mVoixBaliseGuide, 0.f);
            mVoixBaliseGuide = AUDIO_HANDLE_INVALID;
        }
        if (eng.IsInitialized()) {
            eng.Shutdown();
        }
        AudioLoader::Free(mSonDepart);
        AudioLoader::Free(mSonEtape);
        AudioLoader::Free(mSonAppelGuide);
        AudioLoader::Free(mSonPoseMeuble);
        AudioLoader::Free(mSonFinVisite);
        AudioLoader::Free(mSonBaliseGuide);
        AudioLoader::Free(mSonClicUI);
        mInitialise = false;
    }

    void AudioSpatial::MettreAJourEcouteur(const NkVec3f &posTeteMonde,
                                           const NkVec3f &dirAvantMonde,
                                           const NkVec3f &dirHautMonde) {
        if (!mInitialise) {
            return;
        }
        AudioEngine &eng = AudioEngine::Instance();
        eng.SetListenerPosition(posTeteMonde.x, posTeteMonde.y, posTeteMonde.z);
        eng.SetListenerOrientation(dirAvantMonde.x, dirAvantMonde.y, dirAvantMonde.z,
                                   dirHautMonde.x, dirHautMonde.y, dirHautMonde.z);
    }

    void AudioSpatial::JouerSonSpatial3D(TypeSonVR47 type, const NkVec3f &positionMonde, float32 gain) {
        if (!mInitialise) {
            return;
        }
        const AudioSample *echantillon = &mSonEtape;
        switch (type) {
            case TypeSonVR47::DEPART_VISITE:       echantillon = &mSonDepart; break;
            case TypeSonVR47::ETAPE_ATTEINTE:      echantillon = &mSonEtape; break;
            case TypeSonVR47::APPEL_ATTENTE_GUIDE: echantillon = &mSonAppelGuide; break;
            case TypeSonVR47::POSE_MEUBLE:         echantillon = &mSonPoseMeuble; break;
            case TypeSonVR47::VISITE_TERMINEE:     echantillon = &mSonFinVisite; break;
        }
        if (!echantillon->IsValid()) {
            return;
        }

        VoiceParams vp;
        vp.volume = NkClamp(gain, 0.05f, 1.0f);
        vp.looping = false;
        vp.source3d.positional = true;
        vp.source3d.useHrtf = mHrtfActif;
        vp.source3d.airAbsorption = true;
        vp.source3d.minDistance = 0.85f;
        vp.source3d.maxDistance = 14.0f;
        vp.source3d.position[0] = positionMonde.x;
        vp.source3d.position[1] = positionMonde.y;
        vp.source3d.position[2] = positionMonde.z;

        AudioEngine::Instance().Play(*echantillon, vp);
    }

    void AudioSpatial::JouerClicInterfaceNonSpatialise(float32 gain) {
        if (!mInitialise || !mSonClicUI.IsValid()) {
            return;
        }
        VoiceParams vp;
        vp.volume = NkClamp(gain, 0.05f, 1.0f);
        vp.looping = false;
        vp.source3d.positional = false; // Chapitre 19 : un son d'interface n'a pas de source dans la pièce
        vp.source3d.useHrtf = false;
        AudioEngine::Instance().Play(mSonClicUI, vp);
    }

    float32 AudioSpatial::CalculerOcclusion3Rayons(const HallPiece &hall,
                                                   const NkVec3f &posAuditeur,
                                                   const NkVec3f &posSource) const {
        const float32 dx = posSource.x - posAuditeur.x;
        const float32 dz = posSource.z - posAuditeur.z;
        const float32 lenXZ = NkSqrt(dx * dx + dz * dz);
        // Vecteur latéral perpendiculaire dans le plan horizontal (±0,25 m autour de la source)
        NkVec3f lat = {0.25f, 0.f, 0.f};
        if (lenXZ > 1e-4f) {
            lat = {(-dz / lenXZ) * 0.25f, 0.f, (dx / lenXZ) * 0.25f};
        }

        int32 bloques = 0;
        if (hall.SegmentCoupeObstacleAcoustique(posAuditeur, posSource)) {
            ++bloques;
        }
        if (hall.SegmentCoupeObstacleAcoustique(posAuditeur, posSource + lat)) {
            ++bloques;
        }
        if (hall.SegmentCoupeObstacleAcoustique(posAuditeur, posSource - lat)) {
            ++bloques;
        }
        return static_cast<float32>(bloques) / 3.0f;
    }

    void AudioSpatial::MettreAJourBaliseGuide(const NkVec3f &posGuideMonde,
                                              bool guideActif,
                                              const HallPiece *hall,
                                              const NkVec3f *posAuditeurMonde) {
        if (!mInitialise || !mSonBaliseGuide.IsValid()) {
            return;
        }
        AudioEngine &eng = AudioEngine::Instance();
        const NkVec3f posEm = {posGuideMonde.x, posGuideMonde.y + 1.35f, posGuideMonde.z};
        if (guideActif) {
            if (!mVoixBaliseGuide.IsValid() || !eng.IsPlaying(mVoixBaliseGuide)) {
                VoiceParams vp;
                vp.volume = 0.24f;
                vp.looping = true;
                vp.fadeInTime = 0.15f;
                vp.source3d.positional = true;
                vp.source3d.useHrtf = mHrtfActif;
                vp.source3d.airAbsorption = true;
                vp.source3d.minDistance = 0.70f; // Plancher protégeant l'oreille à courte distance
                vp.source3d.maxDistance = 11.0f;
                vp.source3d.position[0] = posEm.x;
                vp.source3d.position[1] = posEm.y;
                vp.source3d.position[2] = posEm.z;
                mVoixBaliseGuide = eng.Play(mSonBaliseGuide, vp);
            } else {
                eng.SetSourcePosition(mVoixBaliseGuide, posEm.x, posEm.y, posEm.z);
            }
            if (mVoixBaliseGuide.IsValid() && hall != nullptr && posAuditeurMonde != nullptr) {
                mDerniereOcclusionBalise = CalculerOcclusion3Rayons(*hall, *posAuditeurMonde, posEm);
                eng.SetSourceOcclusion(mVoixBaliseGuide, mDerniereOcclusionBalise);
            }
        } else if (mVoixBaliseGuide.IsValid()) {
            eng.Stop(mVoixBaliseGuide, 0.15f);
            mVoixBaliseGuide = AUDIO_HANDLE_INVALID;
            mDerniereOcclusionBalise = 0.f;
        }
    }

} // namespace vr47
