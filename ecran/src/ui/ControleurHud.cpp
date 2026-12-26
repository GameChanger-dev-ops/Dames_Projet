#include "ecran/ui/ControleurHud.hpp"

namespace dames::ecran::ui {

void ControleurHud::ouvrirEcran(EcranActif cible) {
    m_modele.ecran = cible;
}

void ControleurHud::synchroniserPartie(const dames::regles::HudSnapshot& snap, bool spectateur) {
    m_modele.partie = snap;
    m_modele.modeSpectateur = spectateur;
}

void ControleurHud::definirMessage(const char* message) {
    m_modele.messageStatut = (message != nullptr) ? message : "";
}

void ControleurHud::definirAudio(float volume, bool coupe) {
    m_modele.volumeGeneral = volume;
    m_modele.sonCoupe = coupe;
}

} // namespace dames::ecran::ui