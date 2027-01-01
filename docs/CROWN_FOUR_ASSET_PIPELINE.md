# DIND · CROWN//FOUR asset pipeline contract

This task brief describes a strict 8-bit sprite pack for the DAK mini-game.
It requests original 32×48 Kairo and Madara sprites, 16×16 board/piece tiles,
a victory banner and an Illidia icon in an eight-color working palette.

The output is PNG plus a JSON asset manifest, with alpha and at most 16 colors.
The 320×200 logical canvas must use integer nearest-neighbour scaling with
antialiasing disabled. The brief expressly forbids photographic source material,
person-likeness imitation, personal metadata and EXIF. Kairo's geometry is a
new synthetic design.

This PR provides the machine-readable brief and schema. It does not claim that
DIND has executed an image model or exported a finished sprite sheet; the
generated asset build must attach hashes, generator provenance and a validated
manifest before the art can be promoted into DAK.
