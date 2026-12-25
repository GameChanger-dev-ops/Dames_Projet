#include "sauvegarde/FilSauvegarde.hpp"

#include "NKFileSystem/NkDirectory.h"
#include "NKThreading/NkScopedLock.h"
#include "NKTime/NkChrono.h"

using dames::regles::SnapshotPartie;
using nkentseu::NkChrono;
using nkentseu::NkDirectory;
using nkentseu::threading::NkScopedLockMutex;
using nkentseu::threading::NkThread;

namespace dames::sauvegarde {

bool FilSauvegarde::demarrer(const nkentseu::NkPath& dossier, nkentseu::uint32 derniereSequence) {
    if (m_demarre) return true;
    if (!NkDirectory::Exists(dossier) && !NkDirectory::CreateRecursive(dossier)) return false;
    m_dossier = dossier;
    m_sequence = derniereSequence;
    m_aEcrire = false;
    m_stop = false;
    m_fil.Start(NkThread::ThreadFunc([this](void*) { boucle(); }));
    m_demarre = m_fil.Joinable();
    return m_demarre;
}

void FilSauvegarde::deposer(const SnapshotPartie& partie) {
    if (!m_demarre) return;
    {
        NkScopedLockMutex verrou(m_verrou);
        m_copie = partie;
        m_aEcrire = true;
    }
    m_reveil.NotifyOne();
}

void FilSauvegarde::arreter() {
    if (!m_demarre) return;
    {
        NkScopedLockMutex verrou(m_verrou);
        m_stop = true;
    }
    m_reveil.NotifyOne();
    m_fil.Join();
    m_demarre = false;
}

BilanSauvegarde FilSauvegarde::bilan() {
    NkScopedLockMutex verrou(m_verrou);
    return m_bilan;
}

void FilSauvegarde::boucle() {
    for (;;) {
        SnapshotPartie aEcrire;
        {
            NkScopedLockMutex verrou(m_verrou);
            // while et non if : un fil peut se reveiller sans avoir ete appele.
            while (!m_aEcrire && !m_stop) m_reveil.Wait(verrou);
            if (!m_aEcrire) return;   // arret demande, et plus rien a ecrire
            aEcrire = m_copie;
            m_aEcrire = false;
        }

        // Le verrou est rendu avant de toucher au disque : pendant toute
        // l'ecriture, l'image peut continuer a deposer sans attendre.
        const NkChrono chrono;
        const bool ok = ecrire(m_dossier, aEcrire, m_sequence + 1);
        const double ms = chrono.Elapsed().ToMilliseconds();
        // En cas d'echec le numero n'avance pas : on reessaiera dans le meme
        // fichier, sans jamais toucher a la derniere bonne sauvegarde.
        if (ok) ++m_sequence;

        NkScopedLockMutex verrou(m_verrou);
        if (ok) ++m_bilan.ecritures; else ++m_bilan.echecs;
        if (ms > m_bilan.pireEcritureMs) m_bilan.pireEcritureMs = ms;
    }
}

} // namespace dames::sauvegarde
