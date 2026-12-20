# Décisions techniques et d'architecture — Crossroad Checkers (AN2-J16)

## Décision S1-01 : Mode à deux en réseau local avec spectateurs et reconnexion à chaud
- **Date :** Décembre 2026 (Jalon S1)
- **Problème :** Choisir comment deux joueurs s'affrontent sur *Crossroad Checkers* (*Les dames du carrefour, en réseau*) tout en respectant l'esprit du sujet AN2-J16 (joueurs sur leurs machines, spectateurs en lecture seule, pendules et reprise après coupure de connexion).
- **Deux options envisagées :**
  1. **Deux joueurs en réseau local (`NKNetwork`) avec hôte/client, spectateurs en lecture seule et conservation de l'état/pendule lors d'une déconnexion.**
  2. **Deux joueurs sur une même machine en local uniquement (sans réseau).**
- **Choix retenu :** **Option 1** — deux joueurs en réseau local via `NKNetwork`, avec accueil des spectateurs en cours de partie et reprise après coupure de connexion.
- **Raison :** Le sujet AN2-J16 repose explicitement sur le jeu en réseau local à deux avec des spectateurs autour du damier et la reprise d'un joueur dont la connexion tombe (pendule comprise). Garder l'état de la partie et la validation des coups (dont la rafle maximale) côté hôte/logique permet aussi d'éviter les désynchronisations et de faire arriver des spectateurs en lecture seule à tout moment.

## Décision S1-02 : Découpage des modules entre les membres et séparation stricte de `regles/`
- **Date :** Décembre 2026 (Jalon S1)
- **Problème :** Répartir les responsabilités dans un binôme et éviter que l'interface, le réseau ou le son ne polluent les règles du jeu.
- **Deux options envisagées :**
  1. **Mélanger logique, affichage et événements réseau dans les mêmes classes d'écran.**
  2. **Isoler `regles/` sans `NKWindow`, `NKCanvas`, `NKAudio` ni `NKNetwork`, et séparer `ecran/` en deux zones distinctes (menus/HUD pour NGOMU YONKEU HERVE PAVEL GABRIEL ; plateau, pièces et animations pour TEFAK MBUNDA CLIVE BERNIE, avec `reseau/` et `tests/`).**
- **Choix retenu :** **Option 2** — isolation stricte de `regles/` et séparation nette des fichiers d'interface et de modules.
- **Raison :** Cela permet de tester la logique en console de façon déterministe, de limiter les conflits Git en binôme, de respecter le pas de temps fixe et de faciliter les ajouts futurs sans casser l'existant.