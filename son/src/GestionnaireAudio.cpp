#include "son/GestionnaireAudio.hpp"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKContainers/String/NkFormat.h"

#include "son/ChoixVariante.hpp"

#include <math.h>
#include <time.h>

namespace dames::son {

namespace {

float clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

} // namespace

GestionnaireAudio::GestionnaireAudio() = default;

bool GestionnaireAudio::initialiser(const nkentseu::NkPath& dossier) {
    m_dossier = dossier;
    chargerReglages(m_dossier);  // fichier absent ou abime : reglages par defaut
    m_initialise = true;
    appliquerVolumes();
    demarrerMusique();
    return true;
}

void GestionnaireAudio::arreter() {
    if (!m_initialise) return;
    arreterMusique();
    sauvegarderSiModifie();
    m_initialise = false;
    if (!m_moteurPret) return;
    // Le moteur s'arrete avant qu'on libere les sons qu'il peut encore lire.
    nkentseu::audio::AudioEngine::Instance().Shutdown();
    for (auto& effet : m_effets) {
        for (auto& son : effet) {
            if (son.IsValid()) nkentseu::audio::AudioLoader::Free(son);
        }
    }
    for (auto& musique : m_musiques) {
        if (musique.IsValid()) nkentseu::audio::AudioLoader::Free(musique);
    }
    if (m_menu.IsValid()) nkentseu::audio::AudioLoader::Free(m_menu);
    m_moteurPret = false;
}

bool GestionnaireAudio::chargerSons(const char* dossier) {
    using nkentseu::audio::AudioLoader;
    if (m_moteurPret) return true;
    if (!nkentseu::audio::AudioEngine::Instance().Initialize()) return false;
    m_moteurPret = true;
    m_graine = static_cast<unsigned int>(time(nullptr)) | 1u;  // jamais 0

    // Meme ordre que EffetAudio, sans Aucun.
    const char* noms[NB_EFFETS] = {"deplacement", "capture", "promotion", "fin_partie", "refus"};
    const nkentseu::NkPath base(dossier);
    for (int e = 0; e < NB_EFFETS; ++e) {
        m_nbVariantes[e] = 0;
        for (int v = 0; v < NB_VARIANTES; ++v) {
            char nom[64];
            nkentseu::NkSPrintf(nom, "%s_%d.wav", noms[e], v + 1);
            const nkentseu::NkPath chemin = base / nom;
            if (!nkentseu::NkFile::Exists(chemin)) continue;
            auto son = AudioLoader::Load(chemin.CStr());
            if (son.IsValid()) m_effets[e][m_nbVariantes[e]++] = son;
        }
    }
    const char* pistes[NB_MUSIQUES] = {"partie1.ogg", "partie2.ogg"};
    for (int i = 0; i < NB_MUSIQUES; ++i) {
        const nkentseu::NkPath chemin = base / pistes[i];
        if (nkentseu::NkFile::Exists(chemin)) m_musiques[i] = AudioLoader::Load(chemin.CStr());
    }
    const nkentseu::NkPath cheminMenu = base / "menu.ogg";
    if (nkentseu::NkFile::Exists(cheminMenu)) m_menu = AudioLoader::Load(cheminMenu.CStr());
    if (m_musiqueActive) lancerPiste();
    return true;
}

void GestionnaireAudio::lancerPiste() {
    m_voixMusique = {};
    const auto &son = m_auMenu ? m_menu : m_musiques[m_piste];
    if (!m_moteurPret || !son.IsValid()) return;
    nkentseu::audio::VoiceParams params;
    params.volume = m_reglages.coupe ? 0.0f : m_reglages.volumeMusique;
    params.bus = "Music";
    m_voixMusique = nkentseu::audio::AudioEngine::Instance().Play(son, params);
}

void GestionnaireAudio::musiqueMenu(bool auMenu) {
    if (m_auMenu == auMenu && m_voixMusique.IsValid()) return;
    m_auMenu = auMenu;
    if (!m_musiqueActive) return;
    if (m_moteurPret && m_voixMusique.IsValid()) nkentseu::audio::AudioEngine::Instance().Stop(m_voixMusique);
    if (m_moteurPret && m_voixSortante.IsValid()) nkentseu::audio::AudioEngine::Instance().Stop(m_voixSortante);
    m_voixSortante = {};
    lancerPiste();
}

void GestionnaireAudio::mettreAJour() {
    constexpr float FONDU_S = 4.0f;  // recouvre les fins de piste qui s'eteignent
    if (!m_musiqueActive || !m_voixMusique.IsValid()) return;
    auto &moteur = nkentseu::audio::AudioEngine::Instance();
    const float volume = m_reglages.coupe ? 0.0f : m_reglages.volumeMusique;
    const float pos = moteur.GetPlaybackPosition(m_voixMusique);
    if (m_voixSortante.IsValid()) {
        // Fondu a puissance constante entre l'ancienne voix et la nouvelle.
        const float t = pos >= FONDU_S ? 1.0f : pos / FONDU_S;
        moteur.SetVolume(m_voixMusique, volume * sinf(t * 1.5708f));
        if (t < 1.0f) {
            moteur.SetVolume(m_voixSortante, volume * cosf(t * 1.5708f));
            return;
        }
        moteur.Stop(m_voixSortante);
        m_voixSortante = {};
    }
    const auto &son = m_auMenu ? m_menu : m_musiques[m_piste];
    if (moteur.IsPlaying(m_voixMusique) && son.GetDuration() - pos > FONDU_S) return;
    m_voixSortante = m_voixMusique;
    if (!m_auMenu) m_piste = (m_piste + 1) % NB_MUSIQUES;
    lancerPiste();
    if (m_voixMusique.IsValid()) moteur.SetVolume(m_voixMusique, 0.0f);
}

void GestionnaireAudio::sauvegarderSiModifie() {
    if (m_initialise && m_modifie && sauvegarderReglages(m_dossier)) m_modifie = false;
}

EffetAudio GestionnaireAudio::mapperEvenement(TypeEvenement type) {
    switch (type) {
        case TypeEvenement::CoupJoue:        return EffetAudio::Deplacement;
        case TypeEvenement::CaptureUnitaire: return EffetAudio::Capture;
        case TypeEvenement::PromotionDame:   return EffetAudio::Promotion;
        case TypeEvenement::FinPartie:       return EffetAudio::FinPartie;
        case TypeEvenement::ChangementTour:  return EffetAudio::Aucun;
        default:                             return EffetAudio::Aucun;
    }
}

void GestionnaireAudio::traiterEvenement(const EvenementRegles& ev) {
    const EffetAudio effet = mapperEvenement(ev.type);
    if (effet != EffetAudio::Aucun) {
        jouerEffet(effet);
    }
}

void GestionnaireAudio::jouerEffet(EffetAudio effet) {
    m_dernierEffet = effet;
    if (!m_initialise || m_reglages.coupe || effet == EffetAudio::Aucun) {
        return;
    }
    if (!m_moteurPret) return;
    const int e = static_cast<int>(effet) - 1;
    if (m_nbVariantes[e] == 0) return;
    const int v = choisirVariante(m_graine, m_derniereVariante[e], m_nbVariantes[e]);
    m_derniereVariante[e] = v;
    nkentseu::audio::VoiceParams params;
    params.volume = m_reglages.volumeEffets;
    nkentseu::audio::AudioEngine::Instance().Play(m_effets[e][v], params);
}

void GestionnaireAudio::demarrerMusique() {
    m_musiqueActive = true;
    lancerPiste();
}

void GestionnaireAudio::arreterMusique() {
    m_musiqueActive = false;
    if (m_moteurPret && m_voixMusique.IsValid()) {
        nkentseu::audio::AudioEngine::Instance().Stop(m_voixMusique);
    }
    m_voixMusique = {};
}

void GestionnaireAudio::definirVolumeMusique(float vol) {
    m_reglages.volumeMusique = clamp01(vol);
    appliquerVolumes();
    m_modifie = true;
}

void GestionnaireAudio::definirVolumeEffets(float vol) {
    m_reglages.volumeEffets = clamp01(vol);
    appliquerVolumes();
    m_modifie = true;
}

void GestionnaireAudio::definirCoupe(bool coupe) {
    m_reglages.coupe = coupe;
    appliquerVolumes();
    m_modifie = true;
}

void GestionnaireAudio::appliquerVolumes() {
    // Son coupe : la musique continue a volume nul et reprend au meme endroit.
    if (!m_moteurPret || !m_voixMusique.IsValid()) return;
    const float volume = m_reglages.coupe ? 0.0f : m_reglages.volumeMusique;
    nkentseu::audio::AudioEngine::Instance().SetVolume(m_voixMusique, volume);
}

bool GestionnaireAudio::chargerReglages(const nkentseu::NkPath& dossier) {
    const nkentseu::NkPath chemin = dossier / "reglages.sav";
    if (!nkentseu::NkFile::Exists(chemin)) return false;
    nkentseu::NkFile fichier(chemin, nkentseu::NkFileMode::NK_READ_BINARY);
    if (!fichier.IsOpen()) return false;
    // Un octet de plus, pour refuser un fichier trop long.
    unsigned char octets[TAILLE_REGLAGES + 1];
    const auto lus = fichier.Read(octets, sizeof(octets));
    return decoderReglages(octets, static_cast<int>(lus), m_reglages);
}

bool GestionnaireAudio::sauvegarderReglages(const nkentseu::NkPath& dossier) const {
    using nkentseu::NkDirectory;
    if (!NkDirectory::Exists(dossier) && !NkDirectory::CreateRecursive(dossier)) return false;
    unsigned char octets[TAILLE_REGLAGES];
    encoderReglages(m_reglages, octets);
    nkentseu::NkFile fichier(dossier / "reglages.sav", nkentseu::NkFileMode::NK_WRITE_BINARY);
    if (!fichier.IsOpen()) return false;
    return fichier.Write(octets, TAILLE_REGLAGES) == TAILLE_REGLAGES;
}

} // namespace dames::son
