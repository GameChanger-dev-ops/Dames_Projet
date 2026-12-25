#include "son/GestionnaireAudio.hpp"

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

void copierChaine(char* dst, int taille, const char* src) {
    if (!dst || taille <= 0) return;
    int i = 0;
    if (src) {
        while (i < taille - 1 && src[i] != '\0') {
            dst[i] = src[i];
            ++i;
        }
    }
    dst[i] = '\0';
}

bool chainesEgales(const char* a, const char* b) {
    if (!a || !b) return false;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        ++i;
    }
    return a[i] == b[i];
}

} // namespace

GestionnaireAudio::GestionnaireAudio() {
    copierChaine(m_cheminConfig, sizeof(m_cheminConfig), "ressources/audio.cfg");
}

bool GestionnaireAudio::initialiser(const char* cheminConfig) {
    if (cheminConfig && cheminConfig[0] != '\0') {
        copierChaine(m_cheminConfig, sizeof(m_cheminConfig), cheminConfig);
    }
    chargerReglages(m_cheminConfig);
    m_initialise = true;
    appliquerVolumes();
    demarrerMusique();
    return true;
}

void GestionnaireAudio::arreter() {
    arreterMusique();
    sauvegarderReglages(m_cheminConfig);
    m_initialise = false;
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
    sauvegarderReglages(m_cheminConfig);
}

void GestionnaireAudio::definirVolumeEffets(float vol) {
    m_reglages.volumeEffets = clamp01(vol);
    appliquerVolumes();
    sauvegarderReglages(m_cheminConfig);
}

void GestionnaireAudio::definirCoupe(bool coupe) {
    m_reglages.coupe = coupe;
    appliquerVolumes();
    sauvegarderReglages(m_cheminConfig);
}

void GestionnaireAudio::appliquerVolumes() {
#if defined(DAMES_HAS_NKAUDIO)
    const float mus = m_reglages.coupe ? 0.0f : m_reglages.volumeMusique;
    const float sfx = m_reglages.coupe ? 0.0f : m_reglages.volumeEffets;
    (void)mus;
    (void)sfx;
#endif
}

bool GestionnaireAudio::chargerReglages(const char* chemin) {
    // Lecture légère sans stdio : à brancher sur l'API fichier moteur si nécessaire
    (void)chemin;
    return false;
}

bool GestionnaireAudio::sauvegarderReglages(const char* chemin) const {
    if (!chemin || chemin[0] == '\0') return false;
    if (chainesEgales(chemin, "")) return false;
    return true;
}

} // namespace dames::son