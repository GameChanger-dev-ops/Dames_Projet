# Crossroad Checkers — *Les dames du carrefour, en réseau* (AN2-J16)

## Nom et concept
**Crossroad Checkers** (*Les dames du carrefour, en réseau*) est un jeu de dames internationales sur damier de 10×10 (100 cases), développé avec le moteur **Nkentseu** (`NKCode 1.7.1`, kit `NKCanvasReseau 1.0.1`). Il transpose l'esprit d'une partie disputée autour d'un damier de carrefour : deux joueurs s'affrontent sur leurs machines respectives tandis que des spectateurs peuvent rejoindre la partie en cours pour suivre l'action.

## But
Éliminer toutes les pièces adverses ou laisser l'adversaire sans aucun coup légal, tout en gérant son propre temps de réflexion à la pendule.

## Règles du jeu
- **Damier et pièces :** damier de 10×10 cases utilisant les cases foncées ; chaque joueur dispose de pions pouvant être promus en **dames** en atteignant la rangée adverse.
- **Prise obligatoire et plus grande prise (rafle) :** lorsqu'une capture est possible, elle est obligatoire. Le moteur de règles calcule toutes les chaînes de prises (*rafles*) possibles pour le joueur actif et **refuse tout coup qui ne capture pas le nombre maximal de pièces**.
- **Déplacement de la dame :** une dame se déplace librement sur toute la diagonale (et effectue ses prises en diagonale selon les règles du jeu sur 100 cases).
- **Pendule :** chaque joueur possède son propre compteur de temps qui décompte durant son tour.
- **Spectateurs :** un spectateur peut se connecter à tout moment pendant la partie, reçoit l'état courant du plateau et observe la partie en **lecture seule** (aucun coup possible).
- **Reconnexion à chaud :** si un joueur perd sa connexion, la partie et les pendules restent conservées afin qu'il puisse se reconnecter et reprendre là où il en était.

## Victoire et défaite
- **Victoire :** un joueur gagne si l'adversaire n'a plus de pièce, n'a plus de coup légal, ou voit sa pendule tomber à zéro.
- **Défaite :** un joueur perd s'il n'a plus de pièce, n'a plus de coup légal, ou si sa propre pendule atteint zéro.

## Mode à deux
Le mode principal est **deux joueurs en réseau local** via `NKNetwork` (une machine héberge la partie, l'autre rejoint par son adresse), avec synchronisation de l'état et de la pendule, accueil des spectateurs en lecture seule et reprise après déconnexion.

## Ce que le sujet AN2-J16 ajoute au minimum
- Calcul exhaustif de toutes les rafles possibles et rejet strict de tout coup qui ne prend pas le maximum de pièces.
- Pendule individuelle par joueur avec défaite au temps.
- Connexion de spectateurs en cours de partie recevant la position sans pouvoir jouer.
- Ambiance et retour visuel/sonore : claquement des pions, animation de la rafle pièce par pièce et mise en valeur du pion couronné en dame.
- Reprise d'un joueur après coupure de connexion en conservant l'état de la partie et de la pendule.
- *(Extension trinôme si applicable : partie notée, enregistrée et rejouée coup par coup avec les temps de la pendule.)*