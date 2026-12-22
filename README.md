# DualSense Synth

Instrument VST3 / AU / Standalone joué avec une manette **PS5 DualSense** en Bluetooth (JUCE 8 + SDL2).

## Jeu
- **D-pad + □ △ ○ ✕** : 8 accords diatoniques (I ii iii IV V vi vii I+). Appuyer sur plusieurs touches : la dernière pressée gagne.
- **Stick droit** (8 directions) : couleur de l'accord. *Colour bank* : 7th, 9th, sus4, sus2, add9, 6th, dim, aug. *Jazz bank* (Options) : maj, dom7, maj7, min, min9, maj9, dim7, m7b5, min7.
- **R2** : volume en continu (courbe de la gâchette). **L1 / R1** : octave -1 / +1 tant qu'on appuie.
- **Stick gauche** : mélodie (8 secteurs = 8 degrés de la gamme, glissando réglable).
- **Inclinaison** : mode *Filter + Vibrato* (roulis = filtre, avant = vibrato) ou *Pitch Slide* (roulis = glissando de hauteur ±1 à 12 demi-tons, avant/arrière = filtre).
- **Options** : bank Colour/Jazz · **Touchpad** : arpégiateur · **L3** : latch · **Create** : recentrer l'inclinaison.
- LED de la manette : couleur selon le timbre (filtre, forme d'onde, degré), pulsation sur le tempo / les changements d'accord.
- Sans manette : cliquez les boutons dessinés sur l'écran du plugin, ou jouez en MIDI.
- Barre du haut : choix de la manette, *Scan*, *Reconnect* (en cas de bug Bluetooth), *Recentre tilt*.

## Compiler
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```
Les builds macOS (universal, .pkg non signé) et Windows (.zip) sont produits par GitHub Actions et publiés dans la release **latest**.

## macOS
Le .pkg n'est pas signé. Installation sans alerte Gatekeeper :
`curl -L -o /tmp/ds.pkg <URL> && sudo installer -pkg /tmp/ds.pkg -target /`
(ou clic droit > Ouvrir). Autorisez *Réglages > Confidentialité > Surveillance de l'entrée* si la manette n'est pas vue.
