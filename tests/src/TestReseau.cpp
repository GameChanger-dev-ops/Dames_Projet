#include "TestReseau.hpp"
#include "TestSynchro.hpp"

#include "NKContainers/String/NkPrint.h"
#include "NKTime/NkClock.h"
#include "NKTime/NkChrono.h"
#include "reseau/Liaison.hpp"

using namespace dames::regles;
using namespace dames::reseau;
using namespace nkentseu;
using namespace nkentseu::net;

namespace {

Coup coupReseau(int l1, int c1, int l2, int c2) {
    Coup coup{};
    coup.origine = Case{l1, c1};
    coup.destination = Case{l2, c2};
    return coup;
}

// Un faux cable entre l'invite et l'hote : il transmet les paquets et en jette un sur trois.
class CablePerdant {
public:
    bool ouvrir(uint16 port, uint16 portHote) {
        m_hote = NkAddress(127, 0, 0, 1, portHote);
        return m_versInvite.Create(NkAddress(127, 0, 0, 1, port)) == NkNetResult::NK_NET_OK
            && m_versHote.Create(NkAddress(127, 0, 0, 1, 0)) == NkNetResult::NK_NET_OK
            && m_versInvite.SetNonBlocking(true) == NkNetResult::NK_NET_OK
            && m_versHote.SetNonBlocking(true) == NkNetResult::NK_NET_OK;
    }
    void transmettre() {
        uint8 octets[2048];
        uint32 taille = 0;
        NkAddress de;
        while (m_versInvite.RecvFrom(octets, sizeof(octets), taille, de) == NkNetResult::NK_NET_OK && taille > 0) {
            m_invite = de;
            if (!perdre()) (void)m_versHote.SendTo(octets, taille, m_hote);
        }
        while (m_versHote.RecvFrom(octets, sizeof(octets), taille, de) == NkNetResult::NK_NET_OK && taille > 0) {
            if (!perdre()) (void)m_versInvite.SendTo(octets, taille, m_invite);
        }
    }
    bool actif = false;  // les pertes commencent une fois la connexion faite
    int perdus = 0;

private:
    bool perdre() {
        if (!actif || ++m_compte % 3 != 0) return false;
        ++perdus;
        return true;
    }
    NkSocket m_versInvite, m_versHote;
    NkAddress m_invite, m_hote;
    int m_compte = 0;
};

int jouerScenario(uint16 port, CablePerdant* cable, uint16 portInvite) {
    static Liaison hote, invite;
    Partie chezHote, chezInvite;
    if (!hote.heberger(port)) return 1;
    if (!invite.rejoindre("127.0.0.1", portInvite)) return 2;

    // Attend qu'une condition soit vraie, en faisant vivre les deux cotes.
    int refus = 0, desaccords = 0;
    const auto attendre = [&](auto&& condition) {
        const NkChrono chrono;
        while (!condition()) {
            if (chrono.Elapsed().ToMilliseconds() > 8000.0) return false;
            if (cable != nullptr) cable->transmettre();
            hote.actualiser(chezHote);
            const Nouvelle n = invite.actualiser(chezInvite);
            if (n == Nouvelle::CoupRefuse) ++refus;
            if (n == Nouvelle::Desaccord) ++desaccords;
            NkClock::SleepMilliseconds(1);
        }
        return true;
    };
    if (!attendre([&] { return hote.connecte() && invite.connecte(); })) return 3;
    if (cable != nullptr) cable->actif = true;

    // L'invite ne peut ni jouer au tour des Blancs, ni un coup interdit.
    if (invite.jouer(chezInvite, coupReseau(3, 4, 4, 3))) return 4;

    const Coup scenario[] = {
        coupReseau(6, 1, 5, 2), coupReseau(3, 4, 4, 3),   // deux avances
        coupReseau(5, 2, 3, 4), coupReseau(2, 5, 4, 3),   // une prise de chaque cote
        coupReseau(6, 3, 5, 4), coupReseau(3, 2, 4, 1),
    };
    int tour = 0;
    for (const Coup& coup : scenario) {
        const bool envoye = tour % 2 == 0 ? hote.jouer(chezHote, coup) : invite.jouer(chezInvite, coup);
        if (!envoye) return 5;
        ++tour;
        if (!attendre([&] { return chezHote.snapshot().numeroTour == tour && chezInvite.snapshot().numeroTour == tour; })) return 6;
        if (!etatsIdentiques(chezHote.snapshot(), chezInvite.snapshot())) return 7;
    }
    if (refus != 0 || desaccords != 0) return 8;

    // Un invite dont la partie est fausse demande un coup que l'hote refuse : rien ne change.
    const SnapshotPartie avant = chezHote.snapshot();
    SnapshotPartie fausse = chezInvite.snapshot();
    fausse.trait = Couleur::Noir;
    chezInvite.chargerSnapshot(fausse);
    if (!invite.jouer(chezInvite, coupReseau(3, 0, 5, 2)) && !invite.jouer(chezInvite, coupReseau(2, 1, 3, 2))) return 9;
    if (!attendre([&] { return refus == 1; })) return 10;
    if (!etatsIdentiques(chezHote.snapshot(), avant)) return 11;

    invite.quitter();
    hote.quitter();
    return 0;
}

} // namespace

int testReseau() {
    const int direct = jouerScenario(47811, nullptr, 47811);
    if (direct != 0) {
        NkPrintln("Reseau direct : etape {0}", direct);
        return 80;
    }
    CablePerdant cable;
    if (!cable.ouvrir(47813, 47812)) return 81;
    const int avecPertes = jouerScenario(47812, &cable, 47813);
    if (avecPertes != 0) {
        NkPrintln("Reseau avec pertes : etape {0} ({1} paquets perdus)", avecPertes, cable.perdus);
        return 82;
    }
    return cable.perdus > 0 ? 0 : 83;  // sans perte, le test ne prouverait rien
}
