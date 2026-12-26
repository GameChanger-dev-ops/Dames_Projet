#include "son/GestionnaireAudio.hpp"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"

// Intégration moteur NKAudio (à relier aux handles chargés depuis ressources/audio/)
#if defined(DAMES_HAS_NKAUDIO)
#include "NKAudio/NkAudio.hpp"
#endif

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
#if defined(DAMES_HAS_NKAUDIO)
    // Déclenchement NKAudio selon l'effet (Deplacement, Capture, Promotion, FinPartie, CoupRefuse)
#endif
}

void GestionnaireAudio::demarrerMusique() {
    m_musiqueActive = true;
    if (!m_initialise || m_reglages.coupe) return;
#if defined(DAMES_HAS_NKAUDIO)
    // Lecture en boucle de la musique de fond via NKAudio
#endif
}

void GestionnaireAudio::arreterMusique() {
    m_musiqueActive = false;
#if defined(DAMES_HAS_NKAUDIO)
    // Arrêt de la musique de fond via NKAudio
#endif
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
#if defined(DAMES_HAS_NKAUDIO)
    const float mus = m_reglages.coupe ? 0.0f : m_reglages.volumeMusique;
    const float sfx = m_reglages.coupe ? 0.0f : m_reglages.volumeEffets;
    (void)mus;
    (void)sfx;
#endif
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
