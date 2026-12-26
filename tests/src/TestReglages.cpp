#include "TestReglages.hpp"

#include "NKFileSystem/NkDirectory.h"
#include "NKFileSystem/NkFile.h"
#include "son/ChoixVariante.hpp"
#include "son/GestionnaireAudio.hpp"

using namespace dames::son;
using nkentseu::NkDirectory;
using nkentseu::NkFile;
using nkentseu::NkPath;

int testReglages() {
    // Aller-retour par les octets.
    const ReglagesAudio avant{0.25f, 0.75f, true};
    unsigned char octets[TAILLE_REGLAGES];
    encoderReglages(avant, octets);
    ReglagesAudio apres;
    if (!decoderReglages(octets, TAILLE_REGLAGES, apres)) return 60;
    if (apres.volumeMusique != 0.25f || apres.volumeEffets != 0.75f || !apres.coupe) return 61;

    // Un octet change ou un fichier coupe est refuse.
    for (int i = 0; i < TAILLE_REGLAGES; ++i) {
        octets[i] ^= 0x10;
        if (decoderReglages(octets, TAILLE_REGLAGES, apres)) return 62;
        octets[i] ^= 0x10;
        if (decoderReglages(octets, i, apres)) return 63;
    }

    // Variantes : jamais deux fois de suite, et les quatre finissent par sortir.
    unsigned int graine = 2053u;
    int derniere = -1;
    int vues = 0;
    for (int i = 0; i < 200; ++i) {
        const int v = choisirVariante(graine, derniere, 4);
        if (v < 0 || v > 3 || v == derniere) return 67;
        vues |= 1 << v;
        derniere = v;
    }
    if (vues != 15) return 68;

    // Par le disque : un gestionnaire ecrit, un autre relit.
    const NkPath dossier = NkDirectory::GetTempDirectory() / "dames_test_reglages";
    NkFile::Delete(dossier / "reglages.sav");
    {
        GestionnaireAudio audio;
        audio.initialiser(dossier);
        audio.definirVolumeMusique(0.5f);
        audio.definirCoupe(true);
        audio.arreter();
    }
    GestionnaireAudio relu;
    if (!relu.chargerReglages(dossier)) return 64;
    if (relu.reglages().volumeMusique != 0.5f) return 65;
    if (!relu.reglages().coupe) return 66;
    NkFile::Delete(dossier / "reglages.sav");
    return 0;
}
