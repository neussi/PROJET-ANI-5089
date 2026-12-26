// =============================================================================
// src/main.cpp — Application principale VR-47 (ANI-IA-5089)
// « Le guide virtuel qui trouve son chemin »
//
// Fonctionnalités intégrées (Jalons S1 + S2 + socle S3/S4/S5) :
//   - Pièce 1:1 (hall de service public + mètre virtuel de 1,00 m gradué à 10 cm) ;
//   - >= 5 meubles chargés depuis assets/meubles.cfg, saisissables, déplaçables,
//     orientables et persistables (F5 sauvegarde / F9 rechargement) ;
//   - Tête + deux yeux dans le simulateur NKXR (IPD réglable F3/F4, projection
//     asymétrique par œil, prédiction de pose ON/OFF mesurable touche P) ;
//   - Deux modes de déplacement confortables (Mode A continu confort sans
//     accélération + vignettage + rotation par crans 30° ; Mode B téléportation
//     au rayon avec fondu court de 80 ms sans rotation forcée) ;
//   - Grille dynamique 2D (0,15 m) + A* 8-connexe + lissage par visibilité
//     recalculés immédiatement dès qu'un meuble bouge ;
//   - Guide virtuel vers 3 étapes (Guichet -> Tableau -> Point d'eau), s'arrête
//     et se tourne vers le visiteur au-delà de 2,60 m, affiche les 2 tracés au
//     sol (guide vs visiteur) et exporte les mesures CSV ;
//   - Audio 3D spatialisé HRTF (NKAudio) + 2 backends NKRHI sélectionnables
//     depuis assets/moteur.cfg sans modifier le code source.
// =============================================================================
#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkTime.h"
#include "NKFileSystem/NkFile.h"
#include "NKMemory/NkSharedPtr.h"
#include "NKLogger/NkLog.h"
#include "NKLogger/Sinks/NkFileSink.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkGraphicsApi.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Shadow/NkVirtualShadowMaps.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Overlay/NkOverlayRenderer.h"

#include "NKXR/NKXR.h"

#include "piece/ConfigParse.h"
#include "piece/HallPiece.h"
#include "interaction/InteractionVR.h"
#include "interface/GrilleNavigation.h"
#include "interface/AudioSpatial.h"
#include "interface/GuideVirtuel.h"

#include <cstdlib>
#include <cstdio>
#include <cstring>

#ifdef DrawText
#undef DrawText
#endif

using namespace nkentseu;
using namespace nkentseu::math;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigurerDonneesApplication(NkAppData &d) {
    d.appName = "ProjetVR47";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigurerDonneesApplication)

namespace {

    static uint64 LireEnvU64(const char *nom, uint64 defautVal) {
        const char *v = std::getenv(nom);
        if (!v || !*v) {
            return defautVal;
        }
        return static_cast<uint64>(std::strtoull(v, nullptr, 10));
    }

    static NkGraphicsApi ConvertirNomBackend(const NkString &nom) {
        NkString b = vr47::NettoyerChaine(nom.CStr(), nom.Length());
        for (usize i = 0; i < b.Length(); ++i) {
            if (b[i] >= 'A' && b[i] <= 'Z') {
                b[i] = char(b[i] + ('a' - 'A'));
            }
        }
        if (b == "opengl" || b == "gl") {
            return NkGraphicsApi::NK_GFX_API_OPENGL;
        }
        if (b == "software" || b == "sw" || b == "cpu") {
            return NkGraphicsApi::NK_GFX_API_SOFTWARE;
        }
        if (b == "vulkan" || b == "vk") {
            return NkGraphicsApi::NK_GFX_API_VULKAN;
        }
        if (b == "dx11" || b == "d3d11") {
            return NkGraphicsApi::NK_GFX_API_DX11;
        }
        if (b == "dx12" || b == "d3d12") {
            return NkGraphicsApi::NK_GFX_API_DX12;
        }
        return NkGraphicsApi::NK_GFX_API_NONE; // auto-détection
    }

    static void DessinerVignettageConfort(NkRender2D *r2d, float32 x0, float32 y0,
                                          float32 w, float32 h, float32 intensite) {
        if (!r2d || intensite <= 0.01f) {
            return;
        }
        const float32 k = NkClamp(intensite, 0.f, 1.f);
        const float32 bandX = w * (0.16f * k);
        const float32 bandY = h * (0.18f * k);
        const NkVec4f cExt = {0.02f, 0.02f, 0.03f, 0.78f * k};
        const NkVec4f cInt = {0.02f, 0.02f, 0.03f, 0.36f * k};

        // Bandeaux périphériques externes
        r2d->FillRect({x0, y0, w, bandY}, cExt);
        r2d->FillRect({x0, y0 + h - bandY, w, bandY}, cExt);
        r2d->FillRect({x0, y0 + bandY, bandX, h - 2.f * bandY}, cExt);
        r2d->FillRect({x0 + w - bandX, y0 + bandY, bandX, h - 2.f * bandY}, cExt);

        // Anneau progressif interne (fermeture douce de la vision périphérique)
        const float32 b2X = bandX * 0.55f;
        const float32 b2Y = bandY * 0.55f;
        r2d->FillRect({x0 + bandX, y0 + bandY, w - 2.f * bandX, b2Y}, cInt);
        r2d->FillRect({x0 + bandX, y0 + h - bandY - b2Y, w - 2.f * bandX, b2Y}, cInt);
        r2d->FillRect({x0 + bandX, y0 + bandY + b2Y, b2X, h - 2.f * (bandY + b2Y)}, cInt);
        r2d->FillRect({x0 + w - bandX - b2X, y0 + bandY + b2Y, b2X, h - 2.f * (bandY + b2Y)}, cInt);
    }

    static void ExecuterBancRecalculDynamiqueAStar(vr47::HallPiece &hall,
                                                   vr47::GrilleNavigation &grille,
                                                   vr47::GuideVirtuel &guide) {
        // Recherche de chaise_2 (placée à x = -0.25, z = +0.90 avec 0,70 m d'écart vers chaise_1)
        int32 idxChaise2 = -1;
        for (usize i = 0; i < hall.Meubles().Size(); ++i) {
            if (hall.Meubles()[i].id == "chaise_2") {
                idxChaise2 = int32(i);
                break;
            }
        }

        NkVector<NkVec3f> cheminTest;
        NkVec3f cible1, cible2, cible3;
        NkString nom1, nom2, nom3;
        hall.ObtenirCibleEtape(1, cible1, nom1);
        hall.ObtenirCibleEtape(2, cible2, nom2);
        hall.ObtenirCibleEtape(3, cible3, nom3);
        const NkVec3f depGuide = {hall.Cotes().departGuideX, 0.f, hall.Cotes().departGuideZ};

        // 1) Banc comparatif S4 (50 reconstructions par variante : Avant/Apres Splatting et AABB vs OBB)
        const bool obbInit = grille.ModeOBBActif();
        const bool splatInit = grille.OptimSplattingActive();
        const float32 pasInit = grille.PasCelluleM();
        const float32 margeInit = grille.RayonSecuriteM();

        auto mesurerReconstruction50 = [&](float32 pasM, bool obb, bool splat,
                                           float64 &moyUsOut, float64 &maxUsOut, int32 &occOut) {
            grille.Configurer(pasM, margeInit, obb, splat);
            moyUsOut = 0.0;
            maxUsOut = 0.0;
            for (int32 it = 0; it < 50; ++it) {
                grille.ReconstruireDepuisPiece(hall);
                moyUsOut += grille.DernierTempsGrilleUs();
                if (grille.DernierTempsGrilleUs() > maxUsOut) {
                    maxUsOut = grille.DernierTempsGrilleUs();
                }
            }
            moyUsOut /= 50.0;
            occOut = grille.NbCellulesOccupees();
        };

        float64 moyNaifAabb = 0.0, maxNaifAabb = 0.0; int32 occNaifAabb = 0;
        float64 moyNaifObb  = 0.0, maxNaifObb  = 0.0; int32 occNaifObb  = 0;
        float64 moySplatObb = 0.0, maxSplatObb = 0.0; int32 occSplatObb = 0;
        float64 moyFin10cm  = 0.0, maxFin10cm  = 0.0; int32 occFin10cm  = 0;

        mesurerReconstruction50(0.15f, false, false, moyNaifAabb, maxNaifAabb, occNaifAabb);
        mesurerReconstruction50(0.15f, true,  false, moyNaifObb,  maxNaifObb,  occNaifObb);
        mesurerReconstruction50(0.15f, true,  true,  moySplatObb, maxSplatObb, occSplatObb);
        mesurerReconstruction50(0.10f, true,  true,  moyFin10cm,  maxFin10cm,  occFin10cm);

        // Rétablissement de la configuration active (0,15 m, OBB + Splatting) pour mesurer A*
        grille.Configurer(pasInit, margeInit, obbInit, splatInit);

        float64 sommeGrilleUs = 0.0, maxGrilleUs = 0.0;
        float64 sommeAStarOuvertUs = 0.0, maxAStarOuvertUs = 0.0;
        uint32 brutsOuvert = 0, lissesOuvert = 0;

        for (int32 it = 0; it < 50; ++it) {
            grille.ReconstruireDepuisPiece(hall);
            sommeGrilleUs += grille.DernierTempsGrilleUs();
            if (grille.DernierTempsGrilleUs() > maxGrilleUs) {
                maxGrilleUs = grille.DernierTempsGrilleUs();
            }
            grille.CalculerCheminAStar(depGuide, cible1, cheminTest);
            sommeAStarOuvertUs += grille.DernierTempsAStarUs();
            if (grille.DernierTempsAStarUs() > maxAStarOuvertUs) {
                maxAStarOuvertUs = grille.DernierTempsAStarUs();
            }
            brutsOuvert = grille.DernierNbNoeudsBruts();
            lissesOuvert = grille.DernierNbNoeudsLisses();
        }

        logger.Infof("[VR47/BENCH_S4_GRILLE] 0.15m Naif+AABB : %.1f us (max %.1f us, occ=%d) | "
                     "0.15m Naif+OBB : %.1f us (max %.1f us, occ=%d) | "
                     "0.15m Splat+OBB : %.1f us (max %.1f us, occ=%d, gain x%.2f) | "
                     "0.10m (104x76=7904) Splat+OBB : %.1f us (max %.1f us, occ=%d)\n",
                     moyNaifAabb, maxNaifAabb, occNaifAabb,
                     moyNaifObb, maxNaifObb, occNaifObb,
                     moySplatObb, maxSplatObb, occSplatObb,
                     (moySplatObb > 0.1) ? (moyNaifObb / moySplatObb) : 1.0,
                     moyFin10cm, maxFin10cm, occFin10cm);

        // Mesure des étapes 2 et 3
        grille.CalculerCheminAStar(cible1, cible2, cheminTest);
        const float64 astarEtape2Us = grille.DernierTempsAStarUs();
        const uint32 bruts2 = grille.DernierNbNoeudsBruts(), lisses2 = grille.DernierNbNoeudsLisses();

        grille.CalculerCheminAStar(cible2, cible3, cheminTest);
        const float64 astarEtape3Us = grille.DernierTempsAStarUs();
        const uint32 bruts3 = grille.DernierNbNoeudsBruts(), lisses3 = grille.DernierNbNoeudsLisses();

        // 2) Déplacement dynamique de chaise_2 vers x = -0.58 m (écart réduit à 0,37 m < diamètre sécurité 0,44 m)
        bool deplacementOk = false;
        if (idxChaise2 >= 0) {
            deplacementOk = hall.DeplacerMeuble(idxChaise2, -0.58f, 0.90f, 0.f);
        }
        float64 sommeRerouteGrilleUs = 0.0, sommeRerouteAStarUs = 0.0, maxRerouteTotUs = 0.0;
        uint32 brutsContourne = 0, lissesContourne = 0;
        bool cheminContourneOk = false;
        for (int32 it = 0; it < 50; ++it) {
            grille.ReconstruireDepuisPiece(hall);
            cheminContourneOk = grille.CalculerCheminAStar(depGuide, cible1, cheminTest);
            const float64 gUs = grille.DernierTempsGrilleUs();
            const float64 aUs = grille.DernierTempsAStarUs();
            sommeRerouteGrilleUs += gUs;
            sommeRerouteAStarUs += aUs;
            if (gUs + aUs > maxRerouteTotUs) {
                maxRerouteTotUs = gUs + aUs;
            }
            brutsContourne = grille.DernierNbNoeudsBruts();
            lissesContourne = grille.DernierNbNoeudsLisses();
        }

        // Test d'integrite aller-retour sauvegarde + rechargement fichier meubles (sans polluer la sauvegarde utilisateur)
        const char *cheminBancSauv = "assets/meubles_bench_tmp.cfg";
        const bool integritePersistanceOk = hall.VerifierIntegritePersistance(cheminBancSauv);
        std::remove(cheminBancSauv);
        hall.ReinitialiserArrangementInitial();
        guide.NotifierModificationPiece(hall, grille);

        logger.Infof("[VR47/BENCH_ASTAR] Grille %dx%d (%d cell, pas=%.2fm, marge=%.2fm, occupees=%d)\n",
                     grille.NbColonnes(), grille.NbLignes(), grille.NbCellulesTotales(),
                     grille.PasCelluleM(), grille.RayonSecuriteM(), grille.NbCellulesOccupees());
        logger.Infof("[VR47/BENCH_ASTAR] Passage entre 2 chaises (ecart 0.70m) : grille_moy=%.1f us (max=%.1f us) | "
                     "A*+lissage_moy=%.1f us (max=%.1f us) | noeuds %u -> %u\n",
                     sommeGrilleUs / 50.0, maxGrilleUs,
                     sommeAStarOuvertUs / 50.0, maxAStarOuvertUs,
                     brutsOuvert, lissesOuvert);
        logger.Infof("[VR47/BENCH_ASTAR] Etape 1->2 : %.1f us (%u->%u noeuds) | Etape 2->3 : %.1f us (%u->%u noeuds)\n",
                     astarEtape2Us, bruts2, lisses2, astarEtape3Us, bruts3, lisses3);
        logger.Infof("[VR47/BENCH_ASTAR] Contournement apres fermeture chaises (deplace=%s, route=%s) : "
                     "grille_moy=%.1f us + A*_moy=%.1f us = total_moy=%.1f us (max=%.1f us) | noeuds %u -> %u | persistance_integrite=%s\n",
                     deplacementOk ? "OUI" : "NON",
                     cheminContourneOk ? "OUI" : "NON",
                     sommeRerouteGrilleUs / 50.0,
                     sommeRerouteAStarUs / 50.0,
                     (sommeRerouteGrilleUs + sommeRerouteAStarUs) / 50.0,
                     maxRerouteTotUs,
                     brutsContourne, lissesContourne,
                     integritePersistanceOk ? "OK" : "KO");
    }

} // namespace

int nkmain(const NkEntryState & /*state*/) {
    // 0) Journalisation fichier propre dans logs/app.log (audit zéro erreur NKXR)
    NkFile::WriteAllText("logs/app.log", "");
    memory::NkSharedPtr<NkISink> sinkFichier(new NkFileSink("logs/app.log"));
    NkLog::Instance().AddSink(sinkFichier);
    logger.Info("[VR47] Demarrage Projet VR-47 — Le guide virtuel qui trouve son chemin");

    // 1) Chargement des configurations données (sans recompilation)
    vr47::ConfigMoteur cfgMoteur;
    vr47::ChargerConfigMoteur("assets/moteur.cfg", cfgMoteur);

    // Surcharges d'environnement optionnelles pour bancs de mesures automatisés
    if (const char *envBackend = std::getenv("VR47_BACKEND")) {
        if (*envBackend) cfgMoteur.backend = envBackend;
    }
    if (const char *envPred = std::getenv("VR47_PREDICTION")) {
        if (*envPred) cfgMoteur.predictionPose = (std::atoi(envPred) != 0);
    }
    if (const char *envStereo = std::getenv("VR47_STEREO")) {
        if (*envStereo) cfgMoteur.stereo = (std::atoi(envStereo) != 0);
    }
    if (const char *envInst = std::getenv("VR47_INSTANCING")) {
        if (*envInst) cfgMoteur.instancingMeubles = (std::atoi(envInst) != 0);
    }
    if (const char *envScale = std::getenv("VR47_RENDER_SCALE")) {
        if (*envScale) cfgMoteur.echelleRendu = NkClamp(static_cast<float32>(std::atof(envScale)), 0.50f, 1.25f);
    }
    if (const char *envObb = std::getenv("VR47_OBB")) {
        if (*envObb) cfgMoteur.collisionGrilleOBB = (std::atoi(envObb) != 0);
    }
    if (const char *envSplat = std::getenv("VR47_SPLATTING")) {
        if (*envSplat) cfgMoteur.optimSplattingGrille = (std::atoi(envSplat) != 0);
    }
    if (const char *envPas = std::getenv("VR47_PAS_GRILLE")) {
        if (*envPas) cfgMoteur.pasGrilleM = NkClamp(static_cast<float32>(std::atof(envPas)), 0.08f, 0.50f);
    }

    const uint64 shotFrame = LireEnvU64("VR47_SHOT", 0);
    const char *shotPrefix = std::getenv("VR47_SHOT_PREFIX");
    if (!shotPrefix || !*shotPrefix) {
        shotPrefix = "/tmp/vr47_capture";
    }
    const uint64 exitFrame = LireEnvU64("VR47_EXIT", 0);
    const uint64 benchScenario = LireEnvU64("VR47_BENCH_SCENARIO", 0);
    const bool modeNonOptimiseS4 = (LireEnvU64("VR47_UNOPTIMIZED", 0) != 0);

    vr47::HallPiece hall;
    if (!hall.ChargerDepuisFichiers("assets/piece.cfg", "assets/meubles.cfg")) {
        logger.Error("[VR47] Echec critique du chargement de assets/piece.cfg ou assets/meubles.cfg");
        return 1;
    }
    // Jalon S5 : rechargement automatique au lancement si un arrangement sauvegardé existe (hors banc déterministe)
    bool sauvegardeAutoChargee = false;
    if (cfgMoteur.chargerSauvegardeAuto && benchScenario == 0 && NkFile::Exists("assets/meubles_sauvegarde.cfg")) {
        sauvegardeAutoChargee = hall.RechargerArrangement("assets/meubles_sauvegarde.cfg");
    }
    logger.Infof("[VR47] Hall charge : %.2f x %.2f x %.2f m | %u meubles charges (%s)\n",
                 hall.Cotes().longueurX, hall.Cotes().largeurZ, hall.Cotes().hauteurY,
                 uint32(hall.Meubles().Size()),
                 sauvegardeAutoChargee ? "arrangement sauvegarde restaure" : "catalogue initial");

    // 2) Ouverture de la fenêtre principale
    NkWindowConfig winCfg;
    winCfg.title = "VR-47 — Le guide virtuel qui trouve son chemin (NKXR)";
    winCfg.width = cfgMoteur.largeurFenetre;
    winCfg.height = cfgMoteur.hauteurFenetre;
    winCfg.centered = true;
    winCfg.resizable = true;

    NkWindow window(winCfg);
    if (!window.IsValid()) {
        logger.Error("[VR47] Impossible d'ouvrir la fenetre NKWindow");
        return 2;
    }

    // 3) Création de la session NKXR (simulateur par défaut, compatible OpenXR)
    float32 echelleRenduCourante = NkClamp(cfgMoteur.echelleRendu, 0.50f, 1.25f);
    nkxr::NkXrSessionDesc xrDesc;
    xrDesc.window = &window;
    xrDesc.renderScale = echelleRenduCourante;
    xrDesc.halfRate = false;
    xrDesc.submitDepthLayer = false;
    nkxr::NkXrApplyEnvOverrides(xrDesc);

    nkxr::NkXrSession *xrSession = nkxr::NkXrSession::Create(xrDesc);
    if (!xrSession) {
        logger.Error("[VR47] Echec de creation de NkXrSession");
        window.Close();
        return 3;
    }

    // 4) Création du périphérique graphique NKRHI selon assets/moteur.cfg
    NkDeviceInitInfo devInfo{};
    devInfo.surface = window.GetSurfaceDesc();
    devInfo.width = uint32(window.GetSize().width);
    devInfo.height = uint32(window.GetSize().height);

    const NkGraphicsApi apiDemandee = ConvertirNomBackend(cfgMoteur.backend);
    NkIDevice *device = nullptr;
    if (apiDemandee != NkGraphicsApi::NK_GFX_API_NONE) {
        devInfo.api = apiDemandee;
        device = NkDeviceFactory::CreateForApi(apiDemandee, devInfo);
        if (!device || !device->IsValid()) {
            logger.Warnf("[VR47] Backend demande '%s' indisponible -> repli auto-detection\n",
                         cfgMoteur.backend.CStr());
            if (device) {
                NkDeviceFactory::Destroy(device);
            }
            devInfo.api = NkGraphicsApi::NK_GFX_API_NONE;
            device = NkDeviceFactory::CreateAutoDetect(devInfo);
        }
    } else {
        device = NkDeviceFactory::CreateAutoDetect(devInfo);
    }

    if (!device || !device->IsValid()) {
        logger.Error("[VR47] Aucun backend NKRHI valide n'a pu etre initialise");
        nkxr::NkXrSession::Destroy(xrSession);
        window.Close();
        return 4;
    }

    const NkGraphicsApi apiActive = device->GetApi();
    logger.Infof("[VR47] Backend NKRHI actif : %s (demande dans moteur.cfg : '%s')\n",
                 NkGraphicsApiName(apiActive), cfgMoteur.backend.CStr());

    uint32 W = devInfo.width;
    uint32 H = devInfo.height;

    // 5) Compositeur 2D principal + 2 cibles hors-écran + 2 renderers d'œil + 2 swapchains XR
    NkRendererConfig cfgMain = NkRendererConfig::For2D(apiActive, W, H);
    cfgMain.Enable(NK_SS_OFFSCREEN);
    cfgMain.vsync = (benchScenario == 0);
    NkRenderer *rMain = NkRenderer::Create(device, cfgMain);
    if (!rMain) {
        logger.Error("[VR47] Echec de creation du renderer compositeur rMain");
        nkxr::NkXrSession::Destroy(xrSession);
        NkDeviceFactory::Destroy(device);
        window.Close();
        return 5;
    }

    auto calculerTailleOeil = [](uint32 largFen, uint32 hautFen, float32 echelle,
                                 uint32 &outEyeW, uint32 &outEyeH) {
        const uint32 wScaled = static_cast<uint32>(static_cast<float32>(largFen / 2u) * echelle + 0.5f);
        const uint32 hScaled = static_cast<uint32>(static_cast<float32>(hautFen) * echelle + 0.5f);
        outEyeW = (wScaled >= 64u) ? wScaled : 64u;
        outEyeH = (hScaled >= 64u) ? hScaled : 64u;
    };

    uint32 eyeW = 64u;
    uint32 eyeH = 64u;
    calculerTailleOeil(W, H, echelleRenduCourante, eyeW, eyeH);
    logger.Infof("[VR47] Cibles hors-ecran VR : %u x %u par oeil (echelle_rendu = %.2f, fenetre %u x %u)\n",
                 eyeW, eyeH, echelleRenduCourante, W, H);

    NkOffscreenTarget *eyeTargets[nkxr::NK_XR_EYE_COUNT] = {};
    NkRenderer *rEye[nkxr::NK_XR_EYE_COUNT] = {};
    nkxr::NkXrSwapchain *eyeSwapchains[nkxr::NK_XR_EYE_COUNT] = {};

    const bool estSoftware = (apiActive == NkGraphicsApi::NK_GFX_API_SOFTWARE);

    for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
        NkOffscreenDesc od;
        od.width = eyeW;
        od.height = eyeH;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        const char *nomOeil = (e == 0) ? "VR47_OeilGauche" : "VR47_OeilDroit";
        od.name = nomOeil;

        eyeTargets[e] = rMain->CreateOffscreen(od);
        if (!eyeTargets[e]) {
            logger.Errorf("[VR47] Echec creation cible hors-ecran oeil %u\n", e);
            return 6;
        }

        NkRendererConfig cfgEye = NkRendererConfig::ForGame(apiActive, eyeW, eyeH);
        cfgEye.Disable(NK_SS_RENDER2D);
        cfgEye.Disable(NK_SS_TEXT);
        cfgEye.Disable(NK_SS_UI);
        cfgEye.Disable(NK_SS_OVERLAY);
        cfgEye.Disable(NK_SS_VFX);
        cfgEye.Disable(NK_SS_ANIMATION);
        cfgEye.Disable(NK_SS_SIMULATION);
        cfgEye.Enable(NK_SS_OFFSCREEN);
        if (estSoftware) {
            // Sur rasteriseur CPU logiciel, couper ombres et post-traitement lourd pour rester fluide
            cfgEye.Disable(NK_SS_SHADOW);
            cfgEye.Disable(NK_SS_POST_PROCESS);
        } else if (!modeNonOptimiseS4) {
            cfgEye.postProcess.ssao = false;  // évite le striage/scintillement VR (chapitre 16)
            cfgEye.postProcess.bloom = false; // économise 11 passes par œil
            cfgEye.postProcess.taa = false;   // netteté maximale du mètre gradué et des panneaux
            cfgEye.postProcess.fxaa = true;
            cfgEye.shadow.resolution = 1024;
            cfgEye.shadow.cascadeCount = 2;
        }

        rEye[e] = NkRenderer::Create(device, cfgEye);
        if (!rEye[e]) {
            logger.Errorf("[VR47] Echec creation renderer 3D oeil %u\n", e);
            return 7;
        }

        // Toujours coupler SetRenderSizeOverride ET SetFinalColorTarget (piège chapitre 11)
        rEye[e]->SetRenderSizeOverride(eyeW, eyeH);
        rEye[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()));
        rEye[e]->SetBackgroundColor({0.09f, 0.11f, 0.16f, 1.f});
        if (auto *shadow = rEye[e]->GetShadow()) {
            shadow->GetConfig().autoFitDirectional = true;
        }

        nkxr::NkXrSwapchainDesc scDesc;
        scDesc.width = eyeW;
        scDesc.height = eyeH;
        scDesc.imageCount = 1;
        scDesc.eye = nkxr::NkXrEye(e);
        scDesc.name = nomOeil;
        eyeSwapchains[e] = xrSession->CreateSwapchain(scDesc);
        eyeSwapchains[e]->SetImageNative(
            0, uint64(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()).id));
    }

    // 6) Initialisation des sous-systèmes VR-47 (Interaction, Grille A*, Guide, Audio 3D)
    vr47::InteractionVR interaction;
    interaction.Initialiser(xrSession, cfgMoteur, hall.Cotes());

    vr47::GrilleNavigation grille;
    grille.Configurer(cfgMoteur.pasGrilleM,
                      cfgMoteur.rayonSecuriteM,
                      cfgMoteur.collisionGrilleOBB,
                      cfgMoteur.optimSplattingGrille);

    vr47::AudioSpatial audio;
    audio.Initialiser();

    logger.Info("[VR47/Init] Initialisation GuideVirtuel + GrilleNavigation...");
    vr47::GuideVirtuel guide;
    if (const char *envParticipant = std::getenv("VR47_PARTICIPANT")) {
        if (*envParticipant) {
            guide.DefinirParticipantEtude(envParticipant);
        }
    }
    guide.Initialiser(hall, grille);
    logger.Infof("[VR47/Init] Grille=%dx%d (%.1f us), A* initial=%.1f us (%u->%u noeuds)\n",
                 grille.NbColonnes(), grille.NbLignes(),
                 grille.DernierTempsGrilleUs(), grille.DernierTempsAStarUs(),
                 grille.DernierNbNoeudsBruts(), grille.DernierNbNoeudsLisses());

    if (benchScenario == 3) {
        ExecuterBancRecalculDynamiqueAStar(hall, grille, guide);
    }

    // Lancer automatiquement la visite dès l'ouverture si demandé ou pour les captures/bancs
    if (benchScenario != 0 || shotFrame != 0) {
        guide.DemarrerVisiteGuidee(hall, grille, &audio, interaction.PositionMondeVisiteur());
    }
    logger.Info("[VR47/Init] Entree dans la boucle principale NKXR...");

    // 7) Gestion des événements fenêtre et raccourcis clavier
    bool running = true;
    bool pendingResize = false;
    uint32 pendingW = W, pendingH = H;
    bool stereoActif = cfgMoteur.stereo;
    bool instancingActif = cfgMoteur.instancingMeubles;
    bool afficherGrilleDebug = false;
    bool afficherAideHud = true;
    bool sourisCapturee = (benchScenario == 0 && shotFrame == 0);

    bool frontTeleport = false;
    bool perturbationChaisesActive = false;
    float32 cumulRotationMeubleDeg = 0.f;
    NkString messageAction = "Pret : visez LANCER sur le pupitre 3D (ou G) | ClicG = saisir meuble / teleporter";
    float32 timerMessageSec = 6.0f;

    NkEventSystem &events = NkEvents();
    events.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent *) {
        running = false;
    });

    events.AddEventCallback<NkWindowResizeEvent>([&](NkWindowResizeEvent *e) {
        const uint32 nw = uint32(e->GetWidth());
        const uint32 nh = uint32(e->GetHeight());
        if (nw >= 128u && nh >= 64u && (nw != W || nh != H)) {
            pendingResize = true;
            pendingW = nw;
            pendingH = nh;
        }
    });

    events.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent *e) {
        switch (e->GetKey()) {
            case NkKey::NK_ESCAPE:
                xrSession->RequestExit();
                break;
            case NkKey::NK_F1:
                afficherAideHud = !afficherAideHud;
                break;
            case NkKey::NK_F2:
                stereoActif = !stereoActif;
                interaction.ReinitialiserMesuresCadence();
                messageAction = stereoActif ? "Affichage : STEREO (2 yeux)" : "Affichage : MONO (1 oeil)";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_F3:
            case NkKey::NK_MINUS:
                interaction.AjusterIPD(-0.5f);
                messageAction = "IPD diminue (-0.5 mm)";
                timerMessageSec = 2.5f;
                break;
            case NkKey::NK_F4:
            case NkKey::NK_EQUALS:
                interaction.AjusterIPD(+0.5f);
                messageAction = "IPD augmente (+0.5 mm)";
                timerMessageSec = 2.5f;
                break;
            case NkKey::NK_P:
                interaction.BasculerPredictionPose();
                interaction.ReinitialiserMesuresCadence();
                messageAction = interaction.PredictionPoseActive()
                                    ? "Prediction de pose XR : ACTIVE (mesure relancee)"
                                    : "Prediction de pose XR : INACTIVE (mesure relancee)";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_TAB:
            case NkKey::NK_M:
                interaction.BasculerModeDeplacement();
                messageAction = NkString("Mode locomotion : ") + interaction.NomModeDeplacement();
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_T:
                frontTeleport = true;
                break;
            case NkKey::NK_Q:
                if (interaction.IndexMeubleSaisi() >= 0) {
                    cumulRotationMeubleDeg -= 15.f;
                } else {
                    interaction.RotationParCran(+30.f);
                }
                break;
            case NkKey::NK_E:
                if (interaction.IndexMeubleSaisi() >= 0) {
                    cumulRotationMeubleDeg += 15.f;
                } else {
                    interaction.RotationParCran(-30.f);
                }
                break;
            case NkKey::NK_PAGE_UP:
                interaction.RotationParCran(+30.f);
                break;
            case NkKey::NK_PAGE_DOWN:
                interaction.RotationParCran(-30.f);
                break;
            case NkKey::NK_G:
                guide.DemarrerVisiteGuidee(hall, grille, &audio, interaction.PositionMondeVisiteur());
                messageAction = "Visite guidee lancee : suivez le guide vers les 3 stations !";
                timerMessageSec = 4.0f;
                break;
            case NkKey::NK_H:
                guide.BasculerAffichageTraces();
                messageAction = guide.AffichageTracesActif()
                                    ? "Traces au sol (cyan=guide, orange=visiteur) : VISIBLES"
                                    : "Traces au sol : MASQUEES";
                timerMessageSec = 3.0f;
                break;
            case NkKey::NK_N:
                afficherGrilleDebug = !afficherGrilleDebug;
                messageAction = afficherGrilleDebug
                                    ? "Diagnostic cellules occupees de la grille 2D : VISIBLE"
                                    : "Diagnostic cellules occupees de la grille 2D : MASQUE";
                timerMessageSec = 3.0f;
                break;
            case NkKey::NK_I:
                instancingActif = !instancingActif;
                interaction.ReinitialiserMesuresCadence();
                messageAction = instancingActif
                                    ? "Soumission meubles : INSTANCIEE (SubmitInstanced)"
                                    : "Soumission meubles : INDIVIDUELLE (Submit)";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_O:
                grille.DefinirModeOBB(!grille.ModeOBBActif());
                guide.NotifierModificationPiece(hall, grille);
                messageAction = grille.ModeOBBActif()
                                    ? "Grille 2D : collision OBB exacte des meubles tournes ACTIVE"
                                    : "Grille 2D : collision AABB alignee sur les axes ACTIVE";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_K:
                grille.DefinirOptimSplatting(!grille.OptimSplattingActive());
                guide.NotifierModificationPiece(hall, grille);
                messageAction = grille.OptimSplattingActive()
                                    ? "Optimisation S4 grille : SPLATTING LOCALISE ACTIF"
                                    : "Optimisation S4 grille : BALAYAGE NAIF COMPLET (reference)";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_U:
                guide.CyclerParticipantEtude();
                messageAction = NkString("Participant etude ANI-IA-5089 : ") + guide.IdParticipantCourant() +
                                " -> " + guide.CheminCsvCourant();
                timerMessageSec = 4.0f;
                break;
            case NkKey::NK_F6:
                perturbationChaisesActive = !perturbationChaisesActive;
                if (hall.AppliquerPerturbationProtocole(perturbationChaisesActive)) {
                    guide.NotifierModificationPiece(hall, grille);
                    messageAction = perturbationChaisesActive
                                        ? "Protocole Essai 2 : passage chaises referme -> contournement A*"
                                        : "Protocole Essai 1 : passage chaises 0.70 m reouvert";
                }
                timerMessageSec = 3.8f;
                break;
            case NkKey::NK_F7: {
                echelleRenduCourante = NkClamp(echelleRenduCourante - 0.15f, 0.55f, 1.25f);
                pendingResize = true;
                pendingW = W;
                pendingH = H;
                interaction.ReinitialiserMesuresCadence();
                char msgEch[128];
                std::snprintf(msgEch, sizeof(msgEch),
                              "Echelle de resolution VR diminuee : %.2f (mesure relancee)",
                              echelleRenduCourante);
                messageAction = msgEch;
                timerMessageSec = 3.5f;
                break;
            }
            case NkKey::NK_F8: {
                echelleRenduCourante = NkClamp(echelleRenduCourante + 0.15f, 0.55f, 1.25f);
                pendingResize = true;
                pendingW = W;
                pendingH = H;
                interaction.ReinitialiserMesuresCadence();
                char msgEch[128];
                std::snprintf(msgEch, sizeof(msgEch),
                              "Echelle de resolution VR augmentee : %.2f (mesure relancee)",
                              echelleRenduCourante);
                messageAction = msgEch;
                timerMessageSec = 3.5f;
                break;
            }
            case NkKey::NK_F5:
                if (hall.SauvegarderArrangement("assets/meubles_sauvegarde.cfg")) {
                    messageAction = "Arrangement des meubles sauvegarde -> assets/meubles_sauvegarde.cfg";
                } else {
                    messageAction = "Echec sauvegarde arrangement meubles";
                }
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_F9:
                if (hall.RechargerArrangement("assets/meubles_sauvegarde.cfg")) {
                    guide.NotifierModificationPiece(hall, grille);
                    messageAction = "Arrangement recharge + itineraire A* recalcule !";
                } else {
                    messageAction = "Aucune sauvegarde trouvee (F5 pour sauvegarder d'abord)";
                }
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_BACK:
                hall.ReinitialiserArrangementInitial();
                interaction.ReinitialiserPoseVisiteur(hall.Cotes());
                guide.Initialiser(hall, grille);
                messageAction = "Piece, visiteur et guide reinitialises";
                timerMessageSec = 3.5f;
                break;
            case NkKey::NK_F10:
                sourisCapturee = !sourisCapturee;
                window.ShowMouse(!sourisCapturee);
                window.ClipMouseToClient(sourisCapturee);
                break;
            default:
                break;
        }
    });

    if (sourisCapturee) {
        window.ShowMouse(false);
        window.ClipMouseToClient(true);
    }

    // 8) Boucle principale OpenXR / NKXR
    nkxr::NkXrSpace stageSpace(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
    bool sessionActive = false;
    uint64 frameIdx = 0;
    NkChrono chronoFrame;
    float32 tempsAnimation = 0.f;
    uint32 dernierDrawCallsOeil = 0;
    uint32 dernierCulledOeil = 0;

    while (running && window.IsOpen()) {
        events.PollEvents();
        if (!running) {
            break;
        }

        // Pompe d'état du cycle de vie XR (READY -> Begin, STOPPING -> End, EXITING -> fin)
        nkxr::NkXrEvent xev;
        while (xrSession->PollEvent(xev)) {
            if (xev.type != nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
                continue;
            }
            switch (xev.state) {
                case nkxr::NkXrSessionState::NK_XR_STATE_READY:
                    sessionActive = xrSession->Begin();
                    break;
                case nkxr::NkXrSessionState::NK_XR_STATE_STOPPING:
                    xrSession->End();
                    sessionActive = false;
                    break;
                case nkxr::NkXrSessionState::NK_XR_STATE_EXITING:
                    running = false;
                    break;
                default:
                    break;
            }
        }
        if (!sessionActive) {
            continue;
        }

        // Redimensionnement complet (fenêtre ou échelle de résolution VR F7/F8) :
        // détruire swapchain, recréer cible, coupler SetRenderSizeOverride + SetFinalColorTarget + SetImageNative !
        if (pendingResize) {
            device->WaitIdle();
            const bool fenetreChangee = (pendingW != W || pendingH != H);
            W = pendingW;
            H = pendingH;
            calculerTailleOeil(W, H, echelleRenduCourante, eyeW, eyeH);
            if (fenetreChangee) {
                rMain->OnResize(W, H);
            }

            for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
                xrSession->DestroySwapchain(eyeSwapchains[e]);
                rMain->DestroyOffscreen(eyeTargets[e]);

                NkOffscreenDesc od;
                od.width = eyeW;
                od.height = eyeH;
                od.hasDepth = true;
                od.hdr = false;
                od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
                od.readable = true;
                od.readback = true;
                const char *nomOeil = (e == 0) ? "VR47_OeilGauche" : "VR47_OeilDroit";
                od.name = nomOeil;
                eyeTargets[e] = rMain->CreateOffscreen(od);

                rEye[e]->OnResize(eyeW, eyeH);
                rEye[e]->SetRenderSizeOverride(eyeW, eyeH);
                rEye[e]->SetFinalColorTarget(
                    rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()));

                nkxr::NkXrSwapchainDesc scDesc;
                scDesc.width = eyeW;
                scDesc.height = eyeH;
                scDesc.imageCount = 1;
                scDesc.eye = nkxr::NkXrEye(e);
                scDesc.name = nomOeil;
                eyeSwapchains[e] = xrSession->CreateSwapchain(scDesc);
                eyeSwapchains[e]->SetImageNative(
                    0, uint64(rMain->GetTextures()->GetRHIHandle(eyeTargets[e]->GetColorResult()).id));
            }
            pendingResize = false;
        }

        // Mesure du temps d'image précédent (hors chauffe des 30 premières trames)
        const float64 dtBrutSec = chronoFrame.Reset().seconds;
        const float32 dtSec = float32(NkClamp(dtBrutSec, 0.0001, 0.100));
        if (frameIdx > 30u) {
            interaction.EnregistrerTempsImage(float32(dtBrutSec * 1000.0));
        }

        nkxr::NkXrFrameState frameState;
        if (!xrSession->WaitFrame(frameState)) {
            continue;
        }
        if (!xrSession->BeginFrame()) {
            continue;
        }
        ++frameIdx;
        tempsAnimation += dtSec;
        if (timerMessageSec > 0.f) {
            timerMessageSec -= dtSec;
        }

        // ── SIMULATION (UNE SEULE FOIS PAR TRAME, HORS BOUCLE DES YEUX !) ────
        nkxr::NkXrView views[nkxr::NK_XR_EYE_COUNT];
        bool haveViews = false;

        const bool bloquerSelectPourPanneau = (guide.BoutonPanneauSurvole() >= 0);
        const bool meubleABouge = interaction.MettreAJourTrame(
            xrSession, frameState, stageSpace, dtSec,
            frontTeleport, cumulRotationMeubleDeg,
            bloquerSelectPourPanneau,
            hall, views, haveViews);
        frontTeleport = false;
        cumulRotationMeubleDeg = 0.f;

        // Pointage AIM_POSE sur les boutons du panneau spatial 3D (haptique courte + clic non spatialisé)
        bool survolBoutonChange = false;
        const int32 btnPanneau = guide.MettreAJourSurvolPanneau3D(
            interaction.OrigineRayonMonde(),
            interaction.DirectionRayonMonde(),
            survolBoutonChange);
        if (survolBoutonChange) {
            interaction.DeclencherVibrationCourte(xrSession, 0.30f, 0.04f);
        }
        if (btnPanneau >= 0 && interaction.FrontMontantSelect() && interaction.IndexMeubleSaisi() < 0) {
            audio.JouerClicInterfaceNonSpatialise(0.45f);
            interaction.DeclencherVibrationCourte(xrSession, 0.50f, 0.05f);
            if (btnPanneau == 0) {
                guide.DemarrerVisiteGuidee(hall, grille, &audio, interaction.PositionMondeVisiteur());
                messageAction = "Panneau 3D : visite guidee lancee !";
                timerMessageSec = 3.5f;
            } else if (btnPanneau == 1) {
                interaction.BasculerModeDeplacement();
                messageAction = NkString("Panneau 3D : ") + interaction.NomModeDeplacement();
                timerMessageSec = 3.5f;
            }
        }

        if (meubleABouge) {
            guide.NotifierModificationPiece(hall, grille);
            const int32 idxM = interaction.IndexMeubleSaisi();
            if (idxM >= 0 && usize(idxM) < hall.Meubles().Size()) {
                const auto &m = hall.Meubles()[usize(idxM)];
                audio.JouerSonSpatial3D(vr47::TypeSonVR47::POSE_MEUBLE, {m.posX, 0.6f, m.posZ}, 0.35f);
            }
        }

        guide.MettreAJour(dtSec, interaction.PositionMondeVisiteur(), hall, grille,
                          &audio, interaction.NomModeDeplacement());

        if (haveViews) {
            audio.MettreAJourEcouteur(interaction.PositionTeteMonde(),
                                      interaction.DirectionRegardMonde(),
                                      interaction.DirectionHautTeteMonde());
        }

        // ── RENDU PAR ŒIL + COMPOSITION CÔTE À CÔTE ──────────────────────────
        if (frameState.shouldRender && haveViews && rMain->BeginFrame()) {
            NkICommandBuffer *cmd = rMain->GetCmd();

            NkLightDesc soleil;
            soleil.type = NkLightType::NK_DIRECTIONAL;
            soleil.direction = NkVec3f(-0.32f, -0.88f, -0.35f).Normalized();
            soleil.color = {1.00f, 0.97f, 0.91f};
            soleil.intensity = estSoftware ? 0.85f : 2.40f;
            soleil.castShadow = !estSoftware;
            soleil.shadowStatic = false;

            NkLightDesc plafonnierNord;
            plafonnierNord.type = NkLightType::NK_POINT;
            plafonnierNord.position = {0.f, 2.95f, -1.65f};
            plafonnierNord.color = {0.95f, 0.96f, 1.00f};
            plafonnierNord.intensity = estSoftware ? 2.2f : 11.0f;
            plafonnierNord.range = 9.0f;
            plafonnierNord.castShadow = false;

            NkLightDesc plafonnierSud;
            plafonnierSud.type = NkLightType::NK_POINT;
            plafonnierSud.position = {0.f, 2.95f, 1.65f};
            plafonnierSud.color = {1.00f, 0.96f, 0.90f};
            plafonnierSud.intensity = estSoftware ? 2.0f : 10.0f;
            plafonnierSud.range = 9.0f;
            plafonnierSud.castShadow = false;

            for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
                uint32 imgIdx = 0;
                if (!eyeSwapchains[e]->AcquireImage(imgIdx)) {
                    continue;
                }

                // En mode MONO (comparaison S4), seul l'œil 0 exécute la passe 3D
                if (stereoActif || e == 0u) {
                    NkRenderer *r = rEye[e];
                    NkRender3D *r3d = r->GetRender3D();
                    NkMeshSystem *meshes = r->GetMeshSystem();

                    r->FlushGraphRebuilds();
                    r3d->ResetFrame();
                    if (auto *mc = r->GetMaterialCollection()) {
                        mc->Upload();
                    }

                    NkSceneContext sctx;
                    sctx.camera = interaction.ConstruireCameraOeil(views[e]);
                    sctx.time = float32(frameIdx) / 72.f;
                    sctx.deltaTime = dtSec;
                    sctx.lights.PushBack(soleil);
                    sctx.lights.PushBack(plafonnierNord);
                    sctx.lights.PushBack(plafonnierSud);

                    r3d->SetIBLStrength(estSoftware ? 0.22f : 0.45f);
                    r3d->BeginScene(sctx);

                    hall.SoumettreGeometrie(r3d, meshes,
                                            interaction.IndexMeubleSurvole(),
                                            interaction.IndexMeubleSaisi(),
                                            guide.EtapeCourante(),
                                            tempsAnimation,
                                            instancingActif);

                    grille.SoumettreCheminEtGrille3D(r3d, meshes,
                                                     guide.CheminActif(),
                                                     guide.IndexNoeudChemin(),
                                                     afficherGrilleDebug);

                    guide.SoumettreGuideEtTraces3D(
                        r3d, meshes, tempsAnimation,
                        interaction.ObtenirModeDeplacement() == vr47::ModeDeplacement::TELEPORTATION);
                    interaction.SoumettreRepereInteraction3D(r3d, meshes);

                    if (e == 0u) {
                        const auto &cs = r3d->GetCullStats();
                        dernierDrawCallsOeil = (cs.opaqueSubmitted - cs.opaqueCulled) +
                                               (cs.instancedBatches - cs.instancedCulled);
                        dernierCulledOeil = cs.opaqueCulled + cs.instancedCulled;
                    }
                    if (auto *graph = r->GetRenderGraph()) {
                        graph->Execute(cmd);
                    }
                }

                eyeSwapchains[e]->ReleaseImage();
            }

            // Passe compositeur 2D : affichage stéréo côte à côte + vignettage/fondu + panneau HUD
            NkOverlayRenderer *overlay = rMain->GetOverlay();
            NkRender2D *r2d = rMain->GetRender2D();
            if (overlay && r2d) {
                overlay->BeginOverlay(cmd, W, H);

                const float32 vig = interaction.IntensiteVignettage();
                if (stereoActif) {
                    const float32 demiW = float32(W) * 0.5f;
                    r2d->DrawImage(eyeTargets[0]->GetColorResult(), {0.f, 0.f, demiW, float32(H)});
                    r2d->DrawImage(eyeTargets[1]->GetColorResult(), {demiW, 0.f, demiW, float32(H)});
                    DessinerVignettageConfort(r2d, 0.f, 0.f, demiW, float32(H), vig);
                    DessinerVignettageConfort(r2d, demiW, 0.f, demiW, float32(H), vig);
                    r2d->FillRect({demiW - 1.f, 0.f, 2.f, float32(H)}, {0.f, 0.f, 0.f, 1.f});
                } else {
                    r2d->DrawImage(eyeTargets[0]->GetColorResult(), {0.f, 0.f, float32(W), float32(H)});
                    DessinerVignettageConfort(r2d, 0.f, 0.f, float32(W), float32(H), vig);
                }

                // Fondu au noir très court (80 ms) lors d'une téléportation Mode B
                const float32 fondu = interaction.AlphaFonduTeleport();
                if (fondu > 0.01f) {
                    r2d->FillRect({0.f, 0.f, float32(W), float32(H)},
                                  {0.f, 0.f, 0.f, NkClamp(fondu, 0.f, 1.f)});
                }

                if (afficherAideHud) {
                    r2d->FillRect({8.f, 8.f, 620.f, 134.f}, {0.04f, 0.06f, 0.10f, 0.76f});

                    const vr47::BilanCadence bilan = interaction.CalculerBilanCadence();
                    char l1[256], l2[256], l3[256], l4[256], l5[256], l6[256];

                    std::snprintf(l1, sizeof(l1),
                                  "VR-47 | %s | %s (ech %.2f: %ux%u) | Moy %.2f / Med %.2f ms (%.0f FPS) | Draws: %u",
                                  NkGraphicsApiName(apiActive),
                                  stereoActif ? "STEREO" : "MONO",
                                  echelleRenduCourante, eyeW, eyeH,
                                  bilan.moyenMs, bilan.medianeMs, bilan.fpsEquivalent,
                                  dernierDrawCallsOeil);

                    std::snprintf(l2, sizeof(l2),
                                  "IPD: %.1f mm [F3/F4] | Prediction pose: %s [P] | Locomotion: %s [Tab]",
                                  interaction.ObtenirIPDMm(),
                                  interaction.PredictionPoseActive() ? "ON" : "OFF",
                                  interaction.NomModeDeplacement());

                    const int32 etapeAffichee = (guide.EtapeCourante() <= 3) ? guide.EtapeCourante() : 3;
                    std::snprintf(l3, sizeof(l3),
                                  "Guide: %s | Etape %d/3 (%s) | Dist visiteur: %.2f m | Temps: %.1f s",
                                  guide.NomEtat(),
                                  etapeAffichee,
                                  guide.NomDestinationCourante().CStr(),
                                  guide.DistanceVisiteurM(),
                                  guide.TempsTotalParcoursSec());

                    std::snprintf(l4, sizeof(l4),
                                  "Grille %dx%d (%s/%s): %.0f us | A* (%u->%u pts): %.0f us | Recalculs: %u | Sujet: %s",
                                  grille.NbColonnes(), grille.NbLignes(),
                                  grille.ModeOBBActif() ? "OBB" : "AABB",
                                  grille.OptimSplattingActive() ? "Splat" : "Naif",
                                  grille.DernierTempsGrilleUs(),
                                  grille.DernierNbNoeudsBruts(), grille.DernierNbNoeudsLisses(),
                                  grille.DernierTempsAStarUs(),
                                  guide.NbRecalculsDynamiques(),
                                  guide.IdParticipantCourant());

                    std::snprintf(l5, sizeof(l5),
                                  "[G] Visite | [ClicG] Meuble/Teleport/UI | [F7/F8] Ech %.2f | [I] Inst:%s | [O/K] OBB/Splat | [U] %s",
                                  echelleRenduCourante,
                                  instancingActif ? "ON" : "OFF",
                                  guide.IdParticipantCourant());

                    std::snprintf(l6, sizeof(l6),
                                  "> %s",
                                  (timerMessageSec > 0.f) ? messageAction.CStr()
                                                          : "Hall 1:1 + metre virtuel 1.00 m (10 graduations de 10 cm)");

                    overlay->DrawText({16.f, 16.f}, l1);
                    overlay->DrawText({16.f, 36.f}, l2);
                    overlay->DrawText({16.f, 56.f}, l3);
                    overlay->DrawText({16.f, 76.f}, l4);
                    overlay->DrawText({16.f, 96.f}, l5);
                    overlay->DrawText({16.f, 116.f}, l6);
                }

                overlay->EndOverlay();
            }

            rMain->Present();
            rMain->EndFrame();
        }

        // EndFrame XR TOUJOURS appelé avec les poses exactes utilisées au rendu (zéro erreur NKXR !)
        nkxr::NkXrLayerProjection projLayer;
        projLayer.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
        for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
            projLayer.views[e].pose.position = views[e].position;
            projLayer.views[e].pose.orientation = views[e].orientation;
            projLayer.views[e].fov = views[e].fov;
            projLayer.views[e].swapchain = eyeSwapchains[e];
            projLayer.views[e].imageIndex = eyeSwapchains[e]->GetLastReleasedIndex();
        }

        nkxr::NkXrFrameEndInfo endInfo;
        endInfo.displayTime = frameState.predictedDisplayTime;
        endInfo.projection = haveViews ? &projLayer : nullptr;
        xrSession->EndFrame(endInfo);

        if (!frameState.shouldRender) {
            NkChrono::SleepMilliseconds(4);
        }

        // Captures d'agent hors dépôt Git (/tmp/) pour vérification visuelle multi-backend
        if (shotFrame != 0 && frameIdx == shotFrame) {
            device->WaitIdle();
            char cheminG[256], cheminD[256];
            std::snprintf(cheminG, sizeof(cheminG), "%s_L.png", shotPrefix);
            std::snprintf(cheminD, sizeof(cheminD), "%s_R.png", shotPrefix);
            const bool okG = eyeTargets[0]->Capture(cheminG);
            const bool okD = eyeTargets[1]->Capture(cheminD);
            logger.Infof("[VR47/SHOT] Capture trame %llu -> %s (%s), %s (%s)\n",
                         (unsigned long long)frameIdx,
                         cheminG, okG ? "OK" : "KO",
                         cheminD, okD ? "OK" : "KO");
        }

        if (exitFrame != 0 && frameIdx == exitFrame) {
            xrSession->RequestExit();
        }
    }

    // 9) Synthèse métrologique de fin de session dans logs/app.log (moyenne, médiane, max, P99 et dépassements)
    const vr47::BilanCadence bilanFinal = interaction.CalculerBilanCadence();
    logger.Infof("[VR47/BILAN] Backend=%s | Stereo=%s | Echelle=%.2f (%ux%u/oeil) | Prediction=%s | Instancing=%s | "
                 "DrawsOeil=%u (Elimines=%u) | Echantillons=%u | Moyen=%.3f ms | Mediane=%.3f ms | "
                 "Min=%.3f ms | Max=%.3f ms | P99=%.3f ms | FPS=%.1f | "
                 "Depassements(11.1ms/13.9ms/16.7ms)=%u/%u/%u\n",
                 NkGraphicsApiName(apiActive),
                 stereoActif ? "OUI" : "NON",
                 echelleRenduCourante, eyeW, eyeH,
                 interaction.PredictionPoseActive() ? "ON" : "OFF",
                 instancingActif ? "ON" : "OFF",
                 dernierDrawCallsOeil,
                 dernierCulledOeil,
                 bilanFinal.nbEchantillons,
                 bilanFinal.moyenMs, bilanFinal.medianeMs,
                 bilanFinal.minMs, bilanFinal.maxMs, bilanFinal.p99Ms,
                 bilanFinal.fpsEquivalent,
                 bilanFinal.nbDepassements90Hz,
                 bilanFinal.nbDepassements72Hz,
                 bilanFinal.nbDepassements60Hz);

    // 10) Fermeture propre dans l'ordre inverse des créations
    device->WaitIdle();
    audio.Fermer();
    for (uint32 e = 0; e < nkxr::NK_XR_EYE_COUNT; ++e) {
        if (eyeSwapchains[e]) {
            xrSession->DestroySwapchain(eyeSwapchains[e]);
        }
        NkRenderer::Destroy(rEye[e]);
        rMain->DestroyOffscreen(eyeTargets[e]);
    }
    nkxr::NkXrSession::Destroy(xrSession);
    NkRenderer::Destroy(rMain);
    NkDeviceFactory::Destroy(device);
    window.Close();
    logger.Info("[VR47] Fermeture propre terminee.");
    return 0;
}
