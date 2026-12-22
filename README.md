# DualSense Synth

Instrument VST3 / AU / Standalone joué avec une manette **PS5 DualSense** en Bluetooth (JUCE 8 + SDL2).

## Jeu
- **R2 seul** : joue l'accord de base (I, réglable) et dose le volume.
- **R2 + croix directionnelle / □ △ ○ ✕** : change d'accord (degrés 1 à 8 de la gamme).
- **Stick droit** : couleur de l'accord. **Stick gauche** : mélodie.
- **Inclinaison** (par défaut) : gauche/droite = pitch fin (±2 demi-tons, réglable), avant/arrière = filtre. **L2** : oscillateur B.
- Onglet *Tilt & Assign* : 8 assignations source → cible avec *Learn*, angle / zone morte / lissage du tilt, LFO.
- Onglet *Buttons & Chords* : action de L1, R1, L3, R3, Create, Options, clic touchpad ; inversion, strum, arpège.
- *Recentre tilt* (ou Create) : la position actuelle de la manette devient le zéro.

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
