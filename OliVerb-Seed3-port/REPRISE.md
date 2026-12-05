# Reprise — OliVerb Seed3 0.1.0

Date de reprise : 5 décembre 2026. Statut : prototype DSP validé sur hôte, compilation ARM et écoute matérielle à valider.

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
