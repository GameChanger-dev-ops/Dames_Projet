# Dames

Workspace Jenga genere par NKCode.

## Installer le kit

Le projet utilise le kit **NKCanvasReseau 1.1.0** (NKCanvas, NKGui, NKAudio, NKNetwork),
version Windows x86_64 compilee par clang 18 / libc++ (le compilateur de NKCode).
Le kit n'est pas dans le depot : chaque membre l'installe chez lui.

1. Telecharger `NKCanvasReseau-1.1.0-windows-x86_64-clang18-libcxx-statique.zip` depuis
   https://github.com/Rihen-Universe/Nkentseu-Kits/releases/tag/nkcanvasreseau-v1.1.0
   (SHA-256 `494cf8e7924c773e6af521b670ce2071d3ea9a90441fe8af956087ea4fe8cd8a`).
2. Le decompresser et poser le dossier `NKCanvasReseau` dans `Kits/` a la racine du depot
   (`Kits/NKCanvasReseau/NKCanvasReseau.jenga`), ou une fois pour toutes dans
   `%LOCALAPPDATA%\Jenga\kits\`. Le dossier `Kits/` est ignore par git.
3. Au build, Jenga doit afficher `[kit NKCanvasReseau 1.1.0] charge depuis ...`.

## Build

Le kit est lie a libc++ : il faut le compilateur de NKCode (llvm-mingw).

```
jenga build --toolchain llvm-mingw
```

## Tests

Tous les tests console (sans fenetre ni son), a lancer avant chaque fusion :

```
powershell -ExecutionPolicy Bypass -File tests\lancer_tests.ps1
```

Essai de fermeture brutale (tue le jeu 30 fois et verifie que la partie se reprend), apres un build :

```
powershell -ExecutionPolicy Bypass -File tests\essai_fermeture_brutale.ps1
```

La partie en cours est gardee dans `%APPDATA%\CrossroadCheckers\` (voir FORMAT.md). Pour repartir
d'une partie neuve, effacer ce dossier.
