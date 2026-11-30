# Reprise RINGS COMPLETE 0.3.0
Référence compilée : 206d2a32a347c7ed03e4432bfe0f93d5c9d8730e.
Build ARM réussi : https://github.com/earweare/Seed3-Desktop-Dev-Kit/actions/runs/46405591996
Sources dans rings-complete/ sur la branche rings-complete-build. Ne pas repartir du README historique ni du firmware 0.2.
Matériel : Seed3 Desktop Dev Kit, 48 kHz, blocs 24, BOOT_SRAM. Le DSP original MIT de Emilie Gillet est récupéré par build.sh, patch_peace.py applique les extensions. Les moteurs sont construits dans un stockage SDRAM brut après hw.Init(), impératif pour le démarrage.
Compilation : bash rings-complete/build.sh avec GCC ARM et accès Git. GitHub Actions conserve les artefacts 30 jours. Ne jamais annoncer un BIN avant succès du build et vérification SHA256.
État matériel : le blocage de démarrage et le reset Position ont été signalés ; correctifs compilés mais confirmation physique encore nécessaire. SD désactivée volontairement, presets RAM. Pas de retour MIDI motorisé. Gate 1 et 2 redondants. Freeze quasi infini seulement, non mesuré. Les effets externes utilisent une somme mono du moteur avant traitement.
Priorités : valider démarrage, VR5 et phase des sorties ; mesurer CPU ; calibration CV deux points ; différencier Gate2 ; vérifier réverbération et Freeze ; rétablir SD avec tests de démarrage. Ne pas sacrifier les sept moteurs.
Lire MAPPING.md et MODES.md avant toute modification. Panneau de référence : façade P2 du PDF DLGranulator fourni par l'utilisateur. Les pages sont des documents fonctionnels, pas des plans de fabrication.
