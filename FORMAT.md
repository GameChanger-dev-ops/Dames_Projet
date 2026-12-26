# Format du fichier de sauvegarde — version 1

La partie est enregistrée dans `%APPDATA%\CrossroadCheckers\`, dans deux fichiers
écrits **à tour de rôle** : `partie_0.sav` et `partie_1.sav`. Le code qui lit et
écrit ces octets est dans `sauvegarde/src/FormatPartie.cpp`.

## Contenu : 139 octets

Les nombres sont écrits octet par octet, le plus petit poids d'abord.

| Position | Taille | Contenu |
|---:|---:|---|
| 0 | 4 | signature `DAME` |
| 4 | 4 | version du format : `1` |
| 8 | 4 | numéro de la sauvegarde (la plus grande est la plus récente) |
| 12 | 1 | trait : 1 Blanc, 2 Noir |
| 13 | 1 | état : 0 en cours, 1 victoire Blanc, 2 victoire Noir, 3 nulle |
| 14 | 1 | pendule active : 0 ou 1 |
| 15 | 4 | numéro du tour |
| 19 | 8 | temps restant de Blanc, en secondes (`double`, ses 8 octets exacts) |
| 27 | 8 | temps restant de Noir, en secondes (`double`) |
| 35 | 100 | les cases, ligne par ligne : 0 vide, 1 pion blanc, 2 dame blanche, 3 pion noir, 4 dame noire |
| 135 | 4 | somme de contrôle FNV-1a des 135 octets précédents |

## Lecture

1. La signature, puis la version. Une version plus grande que celle du jeu est
   refusée, et le jeu n'enregistre rien pour ne pas écraser cette partie.
2. La taille et la somme de contrôle : un fichier coupé ou modifié est refusé.
3. Des deux fichiers valides, celui qui a le plus grand numéro est repris.

## Fermeture brutale

La sauvegarde numéro *n* va dans le fichier *n* % 2, donc jamais dans celui de la
sauvegarde précédente. Si le jeu est tué pendant une écriture, seul ce fichier est
abîmé : sa somme de contrôle ne tombe plus juste et l'autre fichier sert. Le jeu
sauvegarde à chaque coup et chaque seconde : on perd environ une seconde de pendule.
`tests/essai_fermeture_brutale.ps1` le vérifie en tuant le processus.

Limite : l'essai couvre un jeu tué, pas une coupure de courant.

## Ce qu'une partie perd en étant reprise

- la fraction de pas de temps en attente (moins de 1/60 s) ;
- la liste des événements, qui ne sert qu'aux sons et aux animations.

Les meilleurs scores ne sont pas encore enregistrés.

## Changer le format

Augmenter `VERSION_FORMAT`, garder la lecture de la version 1 dans `decoder`, et
ajouter un test qui ouvre un fichier de version 1.

## Reglages du son : `reglages.sav`, version 1, 9 octets

Dans le meme dossier que la partie : signature `DSON` (4 octets), version (1), volume de la
musique de 0 a 100 (1), volume des effets de 0 a 100 (1), son coupe et langue (1 : bit 0 coupe, bits 1 et 2 langue, 0 = Windows, 1 = francais, 2 = anglais, bit 3 plein ecran), octet de
controle egal a la somme des huit precedents (1). Un fichier absent, coupe ou modifie donne
les reglages par defaut. Il est ecrit au plus une fois par seconde apres un changement, et a la
fermeture normale.
