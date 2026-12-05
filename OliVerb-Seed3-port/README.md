# OliVerb / Seed3 — portage 0.1.0 (sources de développement)

Deux firmwares pour Daisy Seed3 / Desktop Dev Kit, un seul moteur DSP, **OliVerb 0.3.1**. Le cœur C++ est une traduction des équations du `ReferenceOliverb` du commit BOIDSPAT `8f03f907c17dce9854c816d3f221c441c2042ff4` (`dist/core.js`, branche `dev/0.20.545-oliverb-live`). Ce moteur vient de Clouds Parasites (licence MIT jointe). Il ne s'agit pas d'une substitution par DaisySP, ni d'une nouvelle réverbération. Le C originel du WASM 0.3.1 n'est pas dans ce dépôt. La référence JS et les buffers float32 sont reproduits avec des états double précision; identité bit à bit avec le WASM et performances ARM non certifiées.

## État

- Cœur DSP compilé sur hôte C++14, testé avec AddressSanitizer et UndefinedBehaviorSanitizer.
- 20 valeurs d'une réponse impulsionnelle et 18 valeurs d'un scénario dynamique pitch/freeze/absorption: erreur absolue maximale mesurée 0 sur l'hôte. Ces tests échantillonnent la réponse; ils ne constituent pas une preuve d'identité sur tous les échantillons ou avec le WASM.
- 480 000 échantillons de stress (decay maximal, pitch ±24, freeze, modulation extrême): sorties finies, crête 0,92.
- Mémoire des lignes 430 080 octets = 420 Kio à 48 kHz, allouée statiquement en SDRAM. Aucune allocation dans le callback.
- Interfaces matérielles préparées sur les mêmes appels `desktop_devkit.h` que Rings Complete. Les points d'insertion de la rustine Rings ont été vérifiés dans la révision GitHub exacte. **Compilation ARM réussie le 5 décembre 2026 pour les deux firmwares.** Les tests hôte et sanitizers ont été rejoués avec succès. Les binaires et leurs empreintes sont accessibles dans [le dossier de reprise](REPRISE.md#reprise-suivante--livraison-arm-du-5-décembre-2026). Pas encore de test physique sur Seed3 ni de certification d'identité sonore avec le WASM.

## Deux versions

### OliVerb-Standalone-0.1.0

Entrée stéréo, injection mono dans le tank (comme le moteur BOIDSPAT), retour stéréo, dry stéréo. Les boutons S1/S2/S3 choisissent les trois banques ci-dessous, S8 bascule Freeze, S9 rappelle les valeurs d'origine, S14 choisit la destination CV2, S15 commute bypass; SW17 sert également de bypass. Gate IN 1 bascule freeze, Gate IN 2 maintient freeze tant qu'il est haut. Les LED de banque et freeze indiquent leur état; la LED Seed signale une charge CPU maximale >80 %. Le bypass lisse l'entrée et le mix; il ne constitue pas un bypass analogique. CV2 est ajouté à la destination (plage et polarité à étalonner); CV1 et MIDI ne sont pas affectés dans ce prototype. Pas de presets persistants ni de sauvegarde SD.

### Rings-OliVerb-0.1.0

Basé sur `earweare/Seed3-Desktop-Dev-Kit` branche `rings-complete-build`, commit `de62a788d403d24ba567d7cf8ef9582f5b4c2860`. La rustine s'applique exclusivement sur une copie de travail de cette révision, sans modifier `main`. SHIFT (S16) + S13 ouvre la page verrouillée; S16 quitte la page. S1/S2/S3 = banques, S8 = Freeze, S14 = activation/désactivation OliVerb, S15 = unfreeze. OliVerb est désactivée au démarrage; activer par S14. Lorsque active, elle remplace le chemin des FX externes et du multitap et bypass les FX Peace, sans changer l'algorithme des résonateurs (les effets intrinsèques des modèles Rings ne sont pas modifiés). La transition reprend le fade existant du firmware Rings. Le DSP OliVerb n'est pas exécuté quand désactivé; l'état du tank est conservé et reprend à la réactivation (pas de garantie de queue naturelle au changement de mode). Les CV/Gate/MIDI de Rings restent affectés à Rings. Les presets existants ne mémorisent pas encore OliVerb. VR8 banque A/C reprend le volume général Rings. Les modes historiques restent sélectionnables lorsque OliVerb est désactivée.

## Mapping commun proposé

| Pot | S1 — Espace | S2 — Mouvement | S3 — Feedback |
|---|---|---|---|
| VR1 | Size | Pre-delay 0–500 ms | Drive −12/+12 dB |
| VR2 | Decay | Drift | Decay |
| VR3 | Damping / Color | Mod Depth | Absorb |
| VR4 | Absorb | Mod Rate | Pre-delay |
| VR5 | Diffusion | Mod Wild | Pitch ±24 demi-tons |
| VR6 | Mix | Mix | Mix |
| VR7 | Lush | Pitch Mix | Pitch Mix |
| VR8 | Volume | Pitch ±24 demi-tons | Volume |

Relative pickup: la position physique au changement de banque devient l'ancre de la valeur actuelle; les deux extrémités restent accessibles. Mix et volume lissés. La rotation/spatialisation multiphonique propre à BOIDSPAT n'est pas transférée à la sortie stéréo du Dev Kit.

## Compilation

Prérequis: Git, Python 3, GNU make, g++ hôte, ARM GNU Toolchain (arm-none-eabi-gcc/g++), accès réseau GitHub. Les dépendances libDaisy et eurorack sont clonées conformément au script Rings d'origine; leurs commits ne sont pas encore figés, à verrouiller après un premier build matériel concluant. La cible de démarrage `BOOT_SRAM` est la même que Rings Complete. Vérifier la compatibilité avec le bootloader du Dev Kit avant flash.

```sh
bash tests/run.sh          # hôte uniquement
bash standalone/build.sh   # standalone
bash rings/build.sh        # Rings + OliVerb, copie temporaire du dépôt
bash build.sh              # les deux + checksums
```

Les `.bin` produits doivent se trouver dans `livraison/`. La compilation et le flash ne sont pas effectués par le téléchargement de ce ZIP.
