# Mesures - Crossroad Checkers (AN2-J16)

## S2 / S3 - Temps d'image (reference par membre)
- **Pavel (regles / ecran HUD / son)** : config Release (clang-mingw), moyen 18.66 ms / pire cas 33.84 ms - Machine : AMD Ryzen 5 7535HS with Radeon Graphics / AMD Radeon(TM) Graphics / 15.2 GB RAM - Methode : boucle active OnTick (deltaTime * 1000, N=1896 trames) - Date : 2026-12-20
- **Clive (ecran plateau / reseau / tests)** : config Release (llvm-mingw), moyen 16.78 ms / pire cas 18.17 ms - Machine : Intel Core Ultra 9 275HX / Intel Graphics + NVIDIA GeForce RTX 5080 Laptop / 31.4 GB RAM - Methode : boucle active OnTick (deltaTime * 1000, N=1980 trames), sauvegarde active, HUD seul a l'ecran - Date : 2026-12-25

## S4 - Sauvegarde et fil de travail (Clive, meme machine, 2026-12-25)
- **Cout pour l'image** : pire depot 0.006 ms (config Release, 32 sauvegardes en 34 s environ, NkChrono autour de `deposer`).
- **Ecriture sur le disque, par le fil de travail** : pire cas 0.72 ms, relecture de controle comprise (meme execution).
- **Fermeture brutale** : `tests/essai_fermeture_brutale.ps1`, config Debug, 30 fermetures : 30 parties reprises, dont 11 avec un des deux fichiers abime. Le jeu d'essai sauvegarde en continu, bien plus souvent que le vrai jeu (une fois par seconde).
