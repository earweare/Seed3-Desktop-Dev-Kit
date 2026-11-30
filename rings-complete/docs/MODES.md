# Les modes originaux et leurs extensions
Sources : https://github.com/pichenettes/eurorack/tree/master/rings
| S | Modèle | Position |
|---|---|---|
|1|Modal resonator|Pondération des modes / point de lecture|
|2|Sympathetic strings|Point de lecture, excitation du pincement|
|3|Inharmonic string|Point de lecture, excitation du pincement|
|4|2-op FM (caché)|Feedback FM|
|5|Western chords (caché)|Point de lecture|
|6|Karplusverb (caché)|Point de lecture et répartition vers réverbération|
|7|Disastrous Peace (caché)|Paramètre de l'effet interne|
S14 : 1, 2, 3, 4 voix ; trois voix = Threesome caché. Ce n'est pas un synthé MIDI polyphonique à allocation note-on/note-off classique : les excitations sont réparties sur les résonances. Peace dispose de douze oscillateurs répartis en groupes d'accords, pas douze notes MIDI indépendantes.
S15 : Odd/Even ou mono. En 1 voix les sorties sont des composantes / points de lecture distincts ; en plusieurs voix les voix sont réparties sur les sorties. Le mono actuel est une moyenne L/R (annulations possibles). SHIFT VR7 règle la largeur globale. Ne pas confondre polyphonie et stéréo.
Peace : SHIFT S1 formant, S2 chorus, S3 reverb I, S4 formant II, S5 ensemble, S6 reverb II. Les six effets sont également disponibles en post-traitement des résonateurs (extension). Enveloppe Peace modifiée : VR4 decay, SHIFT VR4 attack, SHIFT VR5 drone. Le seuil drone original est supprimé.
