#include "sauvegarde/FichierPartie.hpp"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"

using dames::regles::SnapshotPartie;
using nkentseu::NkDirectory;
using nkentseu::NkFile;
using nkentseu::NkFileMode;
using nkentseu::NkPath;
using nkentseu::uint32;
using nkentseu::uint8;
using nkentseu::usize;

namespace dames::sauvegarde {

NkPath dossierParDefaut() {
    return NkDirectory::GetAppDataDirectory() / "CrossroadCheckers";
}

NkPath cheminFichier(const NkPath& dossier, uint32 sequence) {
    return dossier / (sequence % 2 == 0 ? "partie_0.sav" : "partie_1.sav");
}

bool ecrire(const NkPath& dossier, const SnapshotPartie& partie, uint32 sequence) {
    uint8 octets[TAILLE_FICHIER];
    encoder(partie, sequence, octets);
    const NkPath chemin = cheminFichier(dossier, sequence);
    {
        NkFile fichier(chemin, NkFileMode::NK_WRITE_BINARY);
        if (!fichier.IsOpen()) return false;
        if (fichier.Write(octets, TAILLE_FICHIER) != TAILLE_FICHIER) return false;
    }
    // Relu apres fermeture : un disque plein peut n'echouer qu'a ce moment-la.
    SnapshotPartie relue;
    uint32 sequenceRelue = 0;
    return lireUn(chemin, relue, sequenceRelue) == Lecture::Ok && sequenceRelue == sequence;
}

Lecture lireUn(const NkPath& chemin, SnapshotPartie& partie, uint32& sequence) {
    if (!NkFile::Exists(chemin)) return Lecture::Absente;
    NkFile fichier(chemin, NkFileMode::NK_READ_BINARY);
    if (!fichier.IsOpen()) return Lecture::Abimee;
    // Un octet de plus que prevu, pour reconnaitre un fichier trop long.
    uint8 octets[TAILLE_FICHIER + 1];
    const usize lus = fichier.Read(octets, sizeof(octets));
    return decoder(octets, lus, partie, sequence);
}

Lecture lire(const NkPath& dossier, SnapshotPartie& partie, uint32& sequence) {
    SnapshotPartie p[2];
    uint32 s[2] = {0, 0};
    Lecture r[2];
    for (uint32 i = 0; i < 2; ++i) r[i] = lireUn(cheminFichier(dossier, i), p[i], s[i]);

    const bool ok0 = r[0] == Lecture::Ok;
    const bool ok1 = r[1] == Lecture::Ok;
    if (ok0 || ok1) {
        const int choix = (ok0 && ok1) ? (s[1] > s[0] ? 1 : 0) : (ok1 ? 1 : 0);
        partie = p[choix];
        sequence = s[choix];
        return Lecture::Ok;
    }
    if (r[0] == Lecture::VersionInconnue || r[1] == Lecture::VersionInconnue) return Lecture::VersionInconnue;
    if (r[0] == Lecture::Abimee || r[1] == Lecture::Abimee) return Lecture::Abimee;
    return Lecture::Absente;
}

} // namespace dames::sauvegarde
