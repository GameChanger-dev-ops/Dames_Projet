#pragma once

#include "NKThreading/NkConditionVariable.h"
#include "NKThreading/NkMutex.h"
#include "NKThreading/NkThread.h"
#include "sauvegarde/FichierPartie.hpp"

// Un fil de travail qui ecrit les sauvegardes, pour que le fil de l'image
// n'attende jamais le disque. L'image depose une copie de la partie et repart ;
// le fil se reveille et l'ecrit.
namespace dames::sauvegarde {

struct BilanSauvegarde {
    nkentseu::uint32 ecritures = 0;
    nkentseu::uint32 echecs = 0;
    double pireEcritureMs = 0.0;   // passe par le fil sur le disque
};

class FilSauvegarde {
public:
    FilSauvegarde() = default;
    ~FilSauvegarde() { arreter(); }

    // `derniereSequence` : celle de la partie reprise (0 si aucune).
    bool demarrer(const nkentseu::NkPath& dossier, nkentseu::uint32 derniereSequence);

    // Appele par le fil de l'image. Si une copie attend encore, elle est
    // remplacee : seule la position la plus recente compte.
    void deposer(const dames::regles::SnapshotPartie& partie);

    // Ecrit la derniere copie deposee, puis termine le fil.
    void arreter();

    BilanSauvegarde bilan();

private:
    void boucle();

    nkentseu::threading::NkThread m_fil;
    nkentseu::threading::NkConditionVariable m_reveil;
    nkentseu::NkPath m_dossier;
    nkentseu::uint32 m_sequence = 0;   // utilisee par le seul fil de travail
    bool m_demarre = false;            // utilise par le seul fil de l'image

    nkentseu::threading::NkMutex m_verrou;   // protege tout ce qui suit
    dames::regles::SnapshotPartie m_copie{};
    bool m_aEcrire = false;
    bool m_stop = false;
    BilanSauvegarde m_bilan{};
};

} // namespace dames::sauvegarde
