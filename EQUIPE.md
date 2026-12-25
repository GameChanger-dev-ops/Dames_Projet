# Équipe et répartition des modules — Crossroad Checkers (AN2-J16)

## Informations générales
- **Sujet :** AN2-J16 — *Les dames du carrefour, en réseau* (**Crossroad Checkers**)
- **Classe / Cours :** AN2 — ANI-2053
- **Kit et outils :** NKCode 1.7.1, kit NKCanvasReseau 1.1.1, Jenga

## Membres et responsabilités arrêtées en S1

### 1. NGOMU YONKEU HERVE PAVEL GABRIEL
- **Modules responsables :**
  - `regles/` : logique pure du jeu (damier 10×10, pions et dames, calcul exhaustif des rafles obligatoires et de la plus grande prise, pendules individuelles, conditions de victoire/défaite, pas de temps fixe), strictement indépendante de la fenêtre, du rendu, du son et du réseau.
  - `ecran/` (menus et interface utilisateur) : écrans d'accueil, création/rejoindre une partie réseau ou spectateur, menus de réglages (audio, paramètres de partie), affichage des pendules, scores et messages via `NKGui` et `NKFont`.
  - `son/` : gestion audio via `NKAudio` (musique de fond, bruitages déclenchés par les événements de la logique : claquement des pions, captures, promotion en dame, fin de partie ; réglages volume/coupure enregistrés).

### 2. TEFAK MBUNDA CLIVE BERNIE
- **Modules responsables :**
  - `ecran/` (plateau et pièces) : rendu 2D du damier 10×10, affichage des pions et des dames couronnées, surbrillance des cases/coups possibles, et animation pièce par pièce des rafles via `NKCanvas` et `NKImage` (cadencée indépendamment du temps d'image).
  - `reseau/` : mode deux joueurs en réseau local via `NKNetwork` (hébergement et connexion par adresse IP), diffusion de l'état de la partie aux spectateurs en cours de partie, tolérance aux pertes de messages, mesure de latence et reprise après coupure de connexion avec maintien des pendules.
  - `tests/` et persistance (`sauvegarde/`) : tests console automatisés sans fenêtre ni son (scénario rejoué, non-divergence de deux instances de `regles/`, sauvegarde/rechargement), sauvegarde résistante aux fermetures brutales (`FORMAT.md`), gestion des fils de travail (`NKThreading`) et assemblage de la livraison Release.

## Documentation et suivi partagés
- `docs/FICHE.md`, `DECISIONS.md`, `MESURES.md`, `CREDITS.md`, `FORMAT.md`, `docs/TESTS.md`, `RAPPORT.md` : maintenus conjointement selon les modules concernés.
- `journal/<matricule>.md` : tenu individuellement chaque semaine par chaque membre.