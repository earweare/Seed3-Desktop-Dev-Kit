# Reprise — OliVerb Seed3 0.1.0

Date de reprise : 5 décembre 2026. Statut : tests hôte et compilation ARM réussis ; écoute et charge CPU matérielles à valider. Voir la livraison en fin de document.

## Intention à préserver

Deux firmwares pour le même Desktop Dev Kit, un seul moteur : OliVerb 0.3.1, celui adapté pour BOIDSPAT. Ne pas substituer une réverbération DaisySP, une autre topologie ou une nouvelle variante sonore. Ne pas modifier le firmware Rings de référence sur sa branche d'origine.

- OliVerb Standalone : effet autonome stéréo (injection mono dans le tank, dry et retour stéréo), trois banques de huit commandes.
- Rings + OliVerb : mêmes moteurs Rings, mêmes CV/MIDI/excitateurs, nouvelle page dédiée SHIFT + S13. S14 active OliVerb ; S16 quitte la page. Les autres modes restent accessibles lorsque OliVerb est désactivée.

## Références immuables

- BOIDSPAT : https://github.com/earweare/BOIDSPAT/tree/8f03f907c17dce9854c816d3f221c441c2042ff4 ; `dist/core.js`, `oliWorkletSource`, classe `ReferenceOliverb` ; branche source `dev/0.20.545-oliverb-live`.
- Rings Complete : https://github.com/earweare/Seed3-Desktop-Dev-Kit/tree/de62a788d403d24ba567d7cf8ef9582f5b4c2860 ; branche source `rings-complete-build`. La rustine s'applique à ce commit exact.
- Source historique : Clouds Parasites Oliverb (Emilie Gillet, Matthias Puech), MIT ; voir `common/LICENSE.txt`.

## Arborescence et commandes

`common/oliverb.h` : cœur DSP partagé, 48 kHz, lignes en float32, calculs de référence double, mémoire statique SDRAM 430 080 octets. `common/panel.h` : paramètres et reprise relative des potentiomètres. `standalone/` : firmware et compilation autonome. `rings/patch.py` : adaptation déterministe du firmware Rings de référence sur copie temporaire. `tests/` : tests numériques hôte. `README.md` : mapping complet, raccourcis et limitations.

Depuis le dossier `OliVerb-Seed3-port` :

```sh
bash tests/run.sh
bash standalone/build.sh
bash rings/build.sh
# Ou les deux, avec checksums :
bash build.sh
```

Prérequis : Git, Python 3, GNU make, g++ hôte, arm-none-eabi-gcc/g++, libnewlib et accès GitHub. Cible BOOT_SRAM (vérifier le bootloader du Dev Kit). Les dépendances libDaisy/eurorack ne sont pas encore verrouillées. Les deux binaires attendus sont `livraison/OliVerb-Standalone-0.1.0.bin` et `livraison/Rings-OliVerb-0.1.0.bin`.

## Dernier état vérifié

Le 5 décembre, `bash tests/run.sh` a été exécuté à nouveau : PASS sur 20 points impulsionnels et 18 points dynamiques (erreur max 0 par rapport à JS), stress 480 000 échantillons, crête 0,92, SDRAM 420 Kio. Pas d'identité bit à bit démontrée avec le WASM ; son C source manque encore. Pas de binaire ARM ni mesure CPU matérielle validés à cette date.

## Prochaine session : ordre de travail

1. Compiler Standalone sur ARM ; archiver les logs et SHAs de libDaisy et eurorack, puis verrouiller les dépendances. Ne pas flasher tant que la cible et le bootloader ne sont pas vérifiés.
2. Compiler Rings + OliVerb ; vérifier les points d'insertion de la rustine et les conflits de boutons. Compiler et tester aussi les régressions Rings existantes.
3. Écouter Standalone en comparant avec OliVerb Lab/BOIDSPAT : impulsion, voix, accord, absorption à feedback constant, taille, pitch ±24, freeze, modulation, reprise des pots, silence, bypass. Comparer les queues et niveaux.
4. Mesurer CPU max (LED de surcharge >80 %), d'abord Standalone, puis Rings en polyphonie 1–4, et avec excitateurs. Optimiser uniquement après profilage ; comparer numériquement et à l'écoute après chaque modification.
5. Vérifier CV/gates, calibration, mapping, absence de clics ; valider ensuite les deux `.bin` et mettre à jour les panels. Ne pas déclarer une version matériellement validée sans test physique.

## Limites à garder visibles

Rings : les presets ne mémorisent pas encore OliVerb, le tank suspendu à la désactivation reprend à la réactivation (pas de garantie de queue naturelle). Standalone : pas de MIDI/CV1 ni presets persistants, CV2 à calibrer. Le routage multiphonique propre à BOIDSPAT ne fait pas partie de cette adaptation stéréo. Toute modification du mapping ou du DSP doit être documentée séparément.

## Reprise suivante — livraison ARM du 5 décembre 2026

**Deux binaires ARM compilés et vérifiés par SHA-256, non validés sur matériel.**
Le commit de compilation est `0a8011d1153581945544537f28ff3a3406d62033` ; il ajoute seulement le workflow `.github/workflows/oliverb-seed3-arm.yml`. Aucune modification du DSP, des mappings ou de Rings Complete. Le blob DSP partagé reste `f2bab47ad68f1300a2dc67b3e67100ba56c8e880`.

- [Run CI de référence](https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/47570194616).
- [Standalone ARM, journaux et SHA256](https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/47570194616/artifacts/15953736265) : 123248 octets, SHA256 `1e73f2f6115220725d7f7bcf8957416fcb0e3ddb4274d11309ad3dc6cb7e70c5`.
- [Rings + OliVerb ARM, journaux et SHA256](https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/47570194616/artifacts/15954276195) : 215076 octets, SHA256 `4d42bc3f06a04685713202c0889933266dd2d0f0cf519709c7d2114a20c7f8fa`.
- [Tests hôte et sanitizers](https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/47570194616/artifacts/15954415308) : PASS, 38 valeurs JS avec erreur 0, stress 480000 échantillons, crête 0,92 ; ASan/UBSan PASS. Tests historiques multitap de Rings exécutés avec succès : 1440000 échantillons stationnaires, aucune transition indésirable ; stress 1200000 échantillons, crête 0,827094.
- Compilateur ARM GNU 13.2.1, Cortex-M7 hard-float fpv5-d16, BOOT_SRAM. Standalone : SRAM 25,07 %, SDRAM 420 Kio. Rings : SRAM 43,76 %, SDRAM 4513912 octets.
- Dépendances observées : libDaisy Standalone `03fa8c517bb8e81d2f4a26245b28b822d0197afd` ; stmlib Rings `e3bd7c9cc00e4364166f9905c0509b6ffd0535ec`. Le script Rings efface sa copie temporaire sans recopier son BUILD.txt interne : SHAs libDaisy et eurorack Rings à capturer avant de figer les dépendances. Les scripts ne sont pas encore verrouillés.
- Avertissements de compilation non bloquants (indentation, attribut d'interruption/FPU libDaisy, stubs newlib, typedefs stmlib). À auditer, ne pas les confondre avec une validation matérielle.

Prochaine étape : confirmer le bootloader BOOT_SRAM et tester d'abord Standalone sur le Dev Kit à faible niveau ; mesurer charge CPU, puis comparer l'écoute avec BOIDSPAT 0.3.1. Tester ensuite Rings + OliVerb (SHIFT+S13, S14), en particulier polyphonie 4, freeze, pitch, transitions et contrôle CV. Garder les binaires archivés localement car les artefacts CI expirent. Ne pas substituer le DSP ni déclarer l'identité sonore WASM ou l'absence de régression matérielle sans mesure/écoute.
