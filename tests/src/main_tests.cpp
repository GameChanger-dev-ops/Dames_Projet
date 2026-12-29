#include "regles/Partie.hpp"
#include "TestSynchro.hpp"
#include "TestSauvegarde.hpp"
#include "TestReglages.hpp"
#include "TestReseau.hpp"

#include "NKContainers/String/NkString.h"

namespace dames::tests {
int executerTestsReglesS3();
}

using dames::regles::Case;
using dames::regles::Coup;
using dames::regles::Partie;
using dames::regles::SnapshotPartie;

int main(int argc, char** argv) {
    // Les deux moities de l'essai de fermeture brutale, lancees par
    // tests/essai_fermeture_brutale.ps1. Sans argument : les tests.
    if (argc == 3) {
        const nkentseu::NkString mode(argv[1]);
        if (mode == "--ecrire") return ecrireSansFin(argv[2]);
        if (mode == "--relire") return relireEtAfficher(argv[2]);
    }

    const int codeS3 = dames::tests::executerTestsReglesS3();
    if (codeS3 != 0) {
        return codeS3;
    }

    Partie p1;
    Partie p2;

    const Coup coups[10] = {
        Coup{Case{6, 1}, Case{5, 0}, {}, 0, false},
        Coup{Case{3, 0}, Case{4, 1}, {}, 0, false},
        Coup{Case{6, 3}, Case{5, 4}, {}, 0, false},
        Coup{Case{2, 1}, Case{3, 0}, {}, 0, false},
        Coup{Case{6, 5}, Case{5, 6}, {}, 0, false},
        Coup{Case{1, 0}, Case{2, 1}, {}, 0, false},
        Coup{Case{6, 7}, Case{5, 8}, {}, 0, false},
        Coup{Case{0, 1}, Case{1, 0}, {}, 0, false},
        Coup{Case{5, 8}, Case{4, 9}, {}, 0, false},
        Coup{Case{3, 4}, Case{4, 3}, {}, 0, false},
    };

    for (int i = 0; i < 10; ++i) {
        p1.avancerTemps(Partie::PAS_FIXE_SECONDES);
        p2.avancerTemps(Partie::PAS_FIXE_SECONDES);

        if (!p1.appliquerCoup(coups[i]) || !p2.appliquerCoup(coups[i])) {
            return 1;
        }
        p1.effacerEvenements();
        p2.effacerEvenements();
    }

    if (p1.snapshot().numeroTour != 10 || p2.snapshot().numeroTour != 10) {
        return 2;
    }
    if (p1.snapshot().trait != p2.snapshot().trait) {
        return 3;
    }

    SnapshotPartie snap = p1.snapshot();
    Partie rechargee;
    rechargee.chargerSnapshot(snap);
    if (rechargee.snapshot().numeroTour != p1.snapshot().numeroTour ||
        rechargee.snapshot().pendule.tempsRestantBlanc != p1.snapshot().pendule.tempsRestantBlanc) {
        return 4;
    }

    // Deux copies de la logique, memes entrees, meme etat final (tests/src/TestSynchro.cpp).
    const int codeSynchro = testDeuxCopiesIdentiques();
    if (codeSynchro != 0) {
        return codeSynchro;
    }

    // Format, fichiers et fil de sauvegarde (tests/src/TestSauvegarde.cpp).
    const int codeSauvegarde = testSauvegarde();
    if (codeSauvegarde != 0) {
        return codeSauvegarde;
    }

    // Reglages du son : format et fichier (tests/src/TestReglages.cpp).
    const int codeReglages = testReglages();
    if (codeReglages != 0) {
        return codeReglages;
    }

    // Deux parties reliees par le reseau (tests/src/TestReseau.cpp).
    const int codeReseau = testReseau();
    if (codeReseau != 0) {
        return codeReseau;
    }

    return 0;
}