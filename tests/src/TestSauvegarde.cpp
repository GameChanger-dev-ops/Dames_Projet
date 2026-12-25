#include "TestSauvegarde.hpp"
#include "TestSynchro.hpp"

#include "NKContainers/String/NkPrint.h"
#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "NKTime/NkChrono.h"
#include "sauvegarde/FilSauvegarde.hpp"

using namespace dames::regles;
using namespace dames::sauvegarde;
using nkentseu::NkDirectory;
using nkentseu::NkFile;
using nkentseu::NkFileMode;
using nkentseu::NkPath;
using nkentseu::uint32;
using nkentseu::uint8;
using nkentseu::usize;

namespace {

Coup coupSimple(int l1, int c1, int l2, int c2) {
    Coup coup{};
    coup.origine = Case{l1, c1};
    coup.destination = Case{l2, c2};
    return coup;
}

// Une partie entamee par de vrais coups : c'est a Noir de jouer.
SnapshotPartie partieEntamee() {
    Partie partie;
    for (int i = 0; i < 100; ++i) partie.avancerTemps(Partie::PAS_FIXE_SECONDES);
    partie.appliquerCoup(coupSimple(6, 1, 5, 2));
    for (int i = 0; i < 37; ++i) partie.avancerTemps(Partie::PAS_FIXE_SECONDES);
    return partie.snapshot();
}

int testFormat() {
    // Deux dames posees a la main, pour ecrire les cinq contenus de case.
    SnapshotPartie avant = partieEntamee();
    avant.plateau[4][1] = Piece{Couleur::Blanc, TypePiece::Dame};
    avant.plateau[5][8] = Piece{Couleur::Noir, TypePiece::Dame};
    uint8 octets[TAILLE_FICHIER];
    encoder(avant, 7, octets);

    // Relue a l'identique, pendules exactes comprises.
    SnapshotPartie apres;
    uint32 sequence = 0;
    if (decoder(octets, TAILLE_FICHIER, apres, sequence) != Lecture::Ok) return 30;
    if (!etatsIdentiques(avant, apres) || sequence != 7) return 31;

    // La partie reprise continue exactement comme l'originale.
    const SnapshotPartie entamee = partieEntamee();
    encoder(entamee, 8, octets);
    if (decoder(octets, TAILLE_FICHIER, apres, sequence) != Lecture::Ok) return 37;
    Partie a, b;
    a.chargerSnapshot(entamee);
    b.chargerSnapshot(apres);
    for (int i = 0; i < 200; ++i) {
        a.avancerTemps(Partie::PAS_FIXE_SECONDES);
        b.avancerTemps(Partie::PAS_FIXE_SECONDES);
    }
    const Coup suite = coupSimple(3, 0, 4, 1);
    if (!a.appliquerCoup(suite) || !b.appliquerCoup(suite)) return 32;
    if (!etatsIdentiques(a.snapshot(), b.snapshot())) return 33;

    // N'importe quel octet change, ou n'importe quelle coupure, est refuse.
    for (usize i = 0; i < TAILLE_FICHIER; ++i) {
        octets[i] ^= 0x10;
        if (decoder(octets, TAILLE_FICHIER, apres, sequence) == Lecture::Ok) return 34;
        octets[i] ^= 0x10;
        if (decoder(octets, i, apres, sequence) == Lecture::Ok) return 35;
    }

    // Un fichier d'une version future est reconnu, pas lu de travers.
    octets[4] = static_cast<uint8>(VERSION_FORMAT + 1);
    if (decoder(octets, TAILLE_FICHIER, apres, sequence) != Lecture::VersionInconnue) return 36;
    return 0;
}

int testFichiersEtFil(const NkPath& dossier) {
    SnapshotPartie lue;
    uint32 sequence = 0;
    if (lire(dossier, lue, sequence) != Lecture::Absente) return 40;

    // Le fil : on depose, on arrete, et la derniere position est sur le disque.
    Partie partie;
    {
        FilSauvegarde fil;
        if (!fil.demarrer(dossier, 0)) return 41;
        for (int i = 0; i < 50; ++i) {
            partie.avancerTemps(Partie::PAS_FIXE_SECONDES);
            fil.deposer(partie.snapshot());
        }
        fil.arreter();
        if (fil.bilan().echecs != 0 || fil.bilan().ecritures == 0) return 42;
        if (lire(dossier, lue, sequence) != Lecture::Ok) return 43;
        if (sequence != fil.bilan().ecritures) return 44;
        if (!etatsIdentiques(lue, partie.snapshot())) return 45;
    }

    // Deux sauvegardes de suite, puis la plus recente coupee en plein milieu,
    // comme par une fermeture brutale : on retrouve la precedente.
    const SnapshotPartie ancienne = partie.snapshot();
    partie.appliquerCoup(coupSimple(6, 1, 5, 2));
    if (!ecrire(dossier, ancienne, 100) || !ecrire(dossier, partie.snapshot(), 101)) return 46;
    {
        const uint8 debut[20] = {'D', 'A', 'M', 'E', 1};
        NkFile coupe(cheminFichier(dossier, 101), NkFileMode::NK_WRITE_BINARY);
        coupe.Write(debut, sizeof(debut));
    }
    if (lire(dossier, lue, sequence) != Lecture::Ok) return 47;
    if (sequence != 100 || !etatsIdentiques(lue, ancienne)) return 48;
    return 0;
}

void effacer(const NkPath& dossier) {
    NkFile::Delete(cheminFichier(dossier, 0));
    NkFile::Delete(cheminFichier(dossier, 1));
}

const char* nomLecture(Lecture l) {
    switch (l) {
        case Lecture::Ok:      return "ok";
        case Lecture::Absente: return "absente";
        case Lecture::Abimee:  return "abimee";
        default:               return "version inconnue";
    }
}

} // namespace

int testSauvegarde() {
    const int codeFormat = testFormat();
    if (codeFormat != 0) return codeFormat;

    const NkPath dossier = NkDirectory::GetTempDirectory() / "dames_test_sauvegarde";
    effacer(dossier);
    const int code = testFichiersEtFil(dossier);
    effacer(dossier);
    return code;
}

int ecrireSansFin(const char* chemin) {
    const NkPath dossier(chemin);
    Partie partie;
    SnapshotPartie lue;
    uint32 sequence = 0;
    if (lire(dossier, lue, sequence) == Lecture::Ok) partie.chargerSnapshot(lue);

    FilSauvegarde fil;
    if (!fil.demarrer(dossier, sequence)) return 1;
    // Beaucoup plus souvent que le jeu (1 fois par seconde), pour que le
    // processus ait de bonnes chances d'etre tue en pleine ecriture.
    for (;;) {
        if (partie.snapshot().etat != EtatPartie::EnCours) partie.reinitialiser();
        partie.avancerTemps(Partie::PAS_FIXE_SECONDES);
        fil.deposer(partie.snapshot());
        nkentseu::NkChrono::YieldThread();
    }
}

int relireEtAfficher(const char* chemin) {
    const NkPath dossier(chemin);
    SnapshotPartie partie;
    uint32 sequence = 0;
    const Lecture f0 = lireUn(cheminFichier(dossier, 0), partie, sequence);
    const Lecture f1 = lireUn(cheminFichier(dossier, 1), partie, sequence);
    const Lecture retenue = lire(dossier, partie, sequence);
    nkentseu::NkPrintln("{0};{1};{2};{3}", nomLecture(f0), nomLecture(f1), nomLecture(retenue), sequence);
    return retenue == Lecture::Ok ? 0 : 1;
}
