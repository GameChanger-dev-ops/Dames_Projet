#pragma once

#include "NKNetwork/Protocol/NkConnection.h"
#include "regles/Partie.hpp"

// Relie deux copies de la partie sur le reseau local. L'hote joue les Blancs et decide :
// lui seul verifie les coups des deux joueurs. L'invite joue les Noirs : il demande un
// coup, et ne le joue chez lui que lorsque l'hote l'a accepte.
namespace dames::reseau {

constexpr nkentseu::uint16 PORT = 47800;

enum class Nouvelle { Rien, CoupJoue, CoupRefuse, Desaccord };

class Liaison {
public:
    ~Liaison() { quitter(); }

    bool heberger(nkentseu::uint16 port = PORT);
    // adresse : celle de l'hote, par exemple "192.168.1.20".
    bool rejoindre(const char* adresse, nkentseu::uint16 port = PORT);
    void quitter();

    bool connecte() const;
    dames::regles::Couleur maCouleur() const { return m_maCouleur; }

    // Un coup du joueur de cette machine. L'hote le joue tout de suite ; l'invite envoie sa
    // demande, et actualiser() dira plus tard si elle est acceptee. false : coup impossible.
    bool jouer(dames::regles::Partie& partie, const dames::regles::Coup& coup);

    // A appeler a chaque image : lit au plus un message et le joue dans la partie.
    Nouvelle actualiser(dames::regles::Partie& partie);

private:
    enum class Genre : nkentseu::uint8 { Demande = 1, Coup = 2, Refus = 3 };

    struct Message {
        Genre genre = Genre::Refus;
        nkentseu::uint32 tour = 0;  // le numero du tour avant le coup
        dames::regles::Coup coup{};
    };

    bool envoyer(Genre genre, nkentseu::uint32 tour, const dames::regles::Coup& coup);
    static bool lire(const nkentseu::net::NkReceiveMsg& recu, Message& message);
    Nouvelle traiterChezHote(dames::regles::Partie& partie, const Message& message);
    Nouvelle traiterChezInvite(dames::regles::Partie& partie, const Message& message);

    nkentseu::net::NkConnectionManager m_connexions;  // son propre fil lit et envoie
    nkentseu::NkVector<nkentseu::net::NkReceiveMsg> m_recus;
    nkentseu::usize m_prochain = 0;
    dames::regles::Couleur m_maCouleur = dames::regles::Couleur::Vide;
    bool m_demandeEnCours = false;
    bool m_ouverte = false;
};

} // namespace dames::reseau
