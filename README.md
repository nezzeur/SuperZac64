# Super Zac 64

Un mod de Super Mario 64 pour PC et navigateur, où **tout le monde est Zac**.

![Zac, Zaquette et Bowzac](docs/zac/personnages.jpg)

| Personnage | Remplace | Ce qui change |
| --- | --- | --- |
| **Zac** | Mario | Casquette « Z », moustache, salopette, voix, tête de l'écran titre et icônes |
| **Zaquette** | Peach | Robe rose, couronne, rouge à lèvres, voix, lettre, tableau et vitraux du château |
| **Bowzac** | Bowser | Carapace à piques, cornes, crinière rouge, bracelets cloutés, tableau du château |

Les noms sont changés dans les textes anglais, français et allemands.

## Les pouvoirs de Zac

Zac est fait de slime, donc il ne bouge pas comme Mario.

| Pouvoir | Comment faire | Effet |
| --- | --- | --- |
| **Fronde élastique** | Accroupi, garde `E` appuyé, vise, puis relâche | Il se catapulte au loin et rebondit à l'arrivée |
| **Ventouse** | Saute contre un mur | Il s'y colle, puis glisse. `Espace` pour repartir, `Ctrl` pour lâcher |
| **Bras élastiques** | `E` | Son bras s'étire et touche les ennemis de plus loin |
| **Trampoline** | Tombe de haut en gardant `Espace` | Il rebondit, sans jamais se blesser |
| **Charge au sol** | `Espace` puis `Ctrl` en l'air | Il s'écrase, rebondit et envoie une onde de choc |

Il démarre plus lourdement, mais court plus vite et flotte un peu en sautant. Au clavier il change de direction d'un coup, à la manette il tourne en douceur. Son corps s'étire, s'écrase et tremble comme de la gelée.

## Commandes

| Action | Clavier | Manette (N64) |
| --- | --- | --- |
| Bouger | `Z` `Q` `S` `D` | Stick |
| Sauter | `Espace` | A |
| Frapper, attraper | `E` | B |
| S'accroupir | `Ctrl` gauche | Z |
| Charge au sol | `Espace` puis `Ctrl` gauche en l'air | A puis Z |
| Tourner la caméra | Flèches | Boutons C |
| Remettre la caméra derrière Zac | `Maj` gauche | L |
| Éloigner ou rapprocher la caméra | `Maj` droite | R |
| Pause | `Échap` ou `Entrée` | Start |

La caméra ne tourne que quand tu la tournes, donc `Q` et `D` vont droit sur les côtés. Pour retrouver la caméra d'origine, qui tourne toute seule, coupe la caméra libre dans Options > Camera. La vitesse et le sens des flèches se règlent au même endroit.

Les touches se changent dans le menu Options du jeu. Sur un clavier QWERTY, les déplacements sont sur `W` `A` `S` `D`.

**Pour battre Bowzac :** passe derrière lui, attrape sa queue avec `E`, fais tourner le stick ou les touches, puis relâche avec `E` pour le lancer sur une bombe.

## Installer sur Linux

Il faut **ta propre ROM** de Super Mario 64. Elle n'est pas fournie ici et ne doit jamais être envoyée sur ce dépôt.

1. Installe les outils.

   Arch, Manjaro, EndeavourOS :

   ```bash
   sudo pacman -Syu --needed base-devel git python glew sdl2-compat
   ```

   Debian, Ubuntu, Mint :

   ```bash
   sudo apt install build-essential git python3 libglew-dev libsdl2-dev
   ```

2. Récupère le projet :

   ```bash
   git clone -b main https://github.com/nezzeur/SuperZac64.git
   ```

   ```bash
   cd SuperZac64
   ```

3. Copie ta ROM américaine (format `.z64`) dans ce dossier, sous le nom `baserom.us.z64`.

4. Compile :

   ```bash
   make VERSION=us BETTERCAMERA=1 -j4
   ```

   Garde `BETTERCAMERA=1` : sans lui, il n'y a pas de caméra libre et Zac court en rond avec `Q` et `D`.

5. Joue :

   ```bash
   ./build/us_pc/sm64.us.f3dex2e
   ```

Pour les ROM européenne ou japonaise, utilise `baserom.eu.z64` ou `baserom.jp.z64`, avec `VERSION=eu` ou `VERSION=jp`. Ces deux versions n'ont pas été testées avec le mod.

### Mettre à jour

Dans le dossier du projet, récupère la dernière version, puis compile et joue comme aux étapes 4 et 5. Ta ROM et tes sauvegardes restent en place.

```bash
git pull origin main
```

### Options de lancement

| Option | Effet |
| --- | --- |
| `--skip-intro` | Passe l'intro du château |
| `--fullscreen` | Plein écran |
| `--cheats` | Active le menu de triche |
| `--savepath DOSSIER` | Change le dossier des sauvegardes |

Par défaut, les sauvegardes et les réglages sont dans `~/.local/share/sm64ex`.

## Version navigateur

Avec [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) installé et activé :

```bash
make VERSION=us TARGET_WEB=1 -j4
```

Cette version n'a pas la caméra libre. Le résultat est dans `build/us_web`. Il contient des données de ta ROM : garde-le pour toi, ne le mets pas en ligne.

## Où sont les fichiers de Zac

| Fichiers | Contenu |
| --- | --- |
| `src/game/zac_model.c`, `actors/mario/zac_data.inc.c` | Zac |
| `src/game/zac_physics.c`, `src/game/zac_shockwave.c` | Ses pouvoirs et sa physique |
| `src/game/zac_peach_model.c`, `actors/peach/` | Zaquette |
| `src/game/zac_bowser_model.c`, `actors/bowser/` | Bowzac |
| `sound/custom_samples/` | Les voix |
| `levels/castle_inside/zac_*`, `levels/castle_grounds/zac_*` | Tableaux, vitraux et signature |

## Avant de publier

Aucune donnée venant de la ROM ne doit être envoyée ici. Pour nettoyer le dossier :

```bash
make distclean
```

## Crédits

Basé sur [sm64ex](https://github.com/sm64pc/sm64ex), lui-même issu de [sm64-port](https://github.com/sm64-port/sm64-port). Merci à toutes les personnes qui y ont contribué. Pour Windows, macOS ou Raspberry Pi, voir le [wiki de sm64ex](https://github.com/sm64pc/sm64ex/wiki).

La documentation d'origine de sm64ex existe en [español](README_es_ES.md), [português](README_pt_BR.md), [简体中文](README_zh_CN.md) et [Bahasa Melayu](README_ms_MY.md).

Super Mario 64 et ses personnages appartiennent à Nintendo. Ce mod est un projet de fan, sans lien avec Nintendo.
