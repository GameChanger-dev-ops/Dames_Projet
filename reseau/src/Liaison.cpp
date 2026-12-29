#include "reseau/Liaison.hpp"

#include "NKNetwork/Protocol/NkBitStream.h"

namespace dames::reseau {

using dames::regles::Couleur;
using dames::regles::Coup;
using dames::regles::Partie;
using namespace nkentseu;
using namespace nkentseu::net;

namespace {

// genre (1 octet), tour (4), puis ligne et colonne du depart et de l'arrivee (4).
constexpr uint32 TAILLE_MESSAGE = 9;

uint32 tourDe(const Partie& partie) {
    return static_cast<uint32>(partie.snapshot().numeroTour);
}

} // namespace

bool Liaison::heberger(uint16 port) {
    quitter();
    if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) return false;
    m_ouverte = m_connexions.StartServer(port, 1) == NkNetResult::NK_NET_OK;
    if (m_ouverte) m_maCouleur = Couleur::Blanc;
    return m_ouverte;
}

bool Liaison::rejoindre(const char* adresse, uint16 port) {
    quitter();
    if (NkSocket::PlatformInit() != NkNetResult::NK_NET_OK) return false;
    const NkAddress hote(adresse, port);
    if (!hote.IsValid()) return false;
    m_ouverte = m_connexions.Connect(hote) == NkNetResult::NK_NET_OK;
    if (m_ouverte) m_maCouleur = Couleur::Noir;
    return m_ouverte;
}

void Liaison::quitter() {
    if (m_ouverte) m_connexions.Shutdown();
    m_recus.Clear();
    m_prochain = 0;
    m_maCouleur = Couleur::Vide;
    m_demandeEnCours = false;
    m_ouverte = false;
}

bool Liaison::connecte() const {
    return m_ouverte && m_connexions.ConnectedPeerCount() > 0;
}

bool Liaison::jouer(Partie& partie, const Coup& coup) {
    if (!connecte() || m_demandeEnCours) return false;
    if (partie.snapshot().trait != m_maCouleur || !partie.estCoupLegal(coup)) return false;

    const uint32 tour = tourDe(partie);
    if (m_maCouleur == Couleur::Noir) {
        m_demandeEnCours = envoyer(Genre::Demande, tour, coup);
        return m_demandeEnCours;
    }
    return envoyer(Genre::Coup, tour, coup) && partie.appliquerCoup(coup);
}

Nouvelle Liaison::actualiser(Partie& partie) {
    if (!m_ouverte) return Nouvelle::Rien;
    if (m_prochain >= m_recus.Size()) {
        m_recus.Clear();
        m_prochain = 0;
        m_connexions.DrainAll(m_recus);
    }
    while (m_prochain < m_recus.Size()) {
        Message message;
        if (!lire(m_recus[m_prochain++], message)) continue;  // un message abime est ignore
        return m_maCouleur == Couleur::Blanc ? traiterChezHote(partie, message)
                                             : traiterChezInvite(partie, message);
    }
    return Nouvelle::Rien;
}

Nouvelle Liaison::traiterChezHote(Partie& partie, const Message& message) {
    if (message.genre != Genre::Demande) return Nouvelle::Rien;
    const bool accepte = message.tour == tourDe(partie)
                      && partie.snapshot().trait == Couleur::Noir
                      && partie.estCoupLegal(message.coup);
    if (!accepte) {
        envoyer(Genre::Refus, message.tour, message.coup);
        return Nouvelle::Rien;
    }
    if (!envoyer(Genre::Coup, message.tour, message.coup)) return Nouvelle::Rien;
    partie.appliquerCoup(message.coup);
    return Nouvelle::CoupJoue;
}

Nouvelle Liaison::traiterChezInvite(Partie& partie, const Message& message) {
    if (message.genre == Genre::Demande) return Nouvelle::Rien;
    m_demandeEnCours = false;
    if (message.genre == Genre::Refus) return Nouvelle::CoupRefuse;
    // Les deux copies doivent en etre au meme tour et accepter le meme coup.
    if (message.tour != tourDe(partie) || !partie.appliquerCoup(message.coup)) return Nouvelle::Desaccord;
    return Nouvelle::CoupJoue;
}

bool Liaison::envoyer(Genre genre, uint32 tour, const Coup& coup) {
    uint8 octets[TAILLE_MESSAGE];
    NkBitWriter ecriture(octets, TAILLE_MESSAGE);
    ecriture.WriteU8(static_cast<uint8>(genre));
    ecriture.WriteU32(tour);
    ecriture.WriteU8(static_cast<uint8>(coup.origine.ligne));
    ecriture.WriteU8(static_cast<uint8>(coup.origine.colonne));
    ecriture.WriteU8(static_cast<uint8>(coup.destination.ligne));
    ecriture.WriteU8(static_cast<uint8>(coup.destination.colonne));
    // Canal fiable et ordonne : le kit renvoie un message perdu et garde l'ordre.
    return m_connexions.Broadcast(octets, TAILLE_MESSAGE, NkNetChannel::NK_NET_CHANNEL_RELIABLE_ORDERED)
        == NkNetResult::NK_NET_OK;
}

bool Liaison::lire(const NkReceiveMsg& recu, Message& message) {
    if (recu.size != TAILLE_MESSAGE) return false;
    NkBitReader lecture(recu.data, recu.size);
    const uint8 genre = lecture.ReadU8();
    if (genre < 1 || genre > 3) return false;
    message.genre = static_cast<Genre>(genre);
    message.tour = lecture.ReadU32();
    message.coup.origine.ligne = lecture.ReadU8();
    message.coup.origine.colonne = lecture.ReadU8();
    message.coup.destination.ligne = lecture.ReadU8();
    message.coup.destination.colonne = lecture.ReadU8();
    return !lecture.IsOverflowed();
}

} // namespace dames::reseau
