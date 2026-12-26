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

## Décision S4-01 : Deux fichiers de sauvegarde écrits à tour de rôle
- **Date :** 25 décembre 2026 (Jalon S4)
- **Problème :** Si le jeu est tué pendant qu'il écrit la sauvegarde, le fichier est coupé et la partie est perdue. Il faut toujours garder une sauvegarde lisible.
- **Deux options envisagées :**
  1. **Écrire un fichier temporaire, puis le renommer à la place de l'ancien** (`NkFile::Move`).
  2. **Garder deux fichiers et écrire à tour de rôle dans l'un et dans l'autre**, avec un numéro et une somme de contrôle ; à la lecture, on prend le plus récent qui est valide.
- **Choix retenu :** **Option 2** — `partie_0.sav` et `partie_1.sav`.
- **Raison :** Sous Windows, `NkFile::Move` du kit 1.1.0 échoue si le fichier de destination existe déjà (essayé : il rend `false` et l'ancien fichier reste). Il faudrait donc effacer l'ancienne sauvegarde avant de renommer, et une fermeture à cet instant ne laisserait plus de sauvegarde sous son nom. Avec deux fichiers, on n'efface jamais la dernière bonne sauvegarde. Le prix est un second fichier de 139 octets. Lors de l'essai (30 fermetures brutales), un des deux fichiers était abîmé 11 fois, et l'autre a servi à chaque fois.
## S4-02 : où enregistrer les réglages du son
- Problème : le volume et la coupure du son doivent être conservés d'un lancement à l'autre.
- Option A : les mettre dans le fichier de la partie. Un seul fichier à gérer, mais une nouvelle partie ou un fichier abîmé ferait aussi perdre les réglages, et le format de partie changerait.
- Option B : les mettre dans un fichier à part, reglages.sav, avec sa version et un octet de contrôle.
- Choix : option B.
- Raison : les réglages sont une préférence du joueur et non un élément de la partie. Ils restent les mêmes quand une nouvelle partie commence, et la sauvegarde de partie n'a pas à changer.