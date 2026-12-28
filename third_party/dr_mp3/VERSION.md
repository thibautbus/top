# dr_mp3, vendored

`dr_mp3.h` is the unmodified header of dr_mp3 v0.7.5 from
<https://github.com/mackron/dr_libs>, commit `dfbebc36e7a17a0f9511798c1bd77d96f0e74413`
(SHA-256 of the header: `bd539c0cafee96a73b6075607aa3caae375ca1eda7eeb8479b87b33b16212570`).
`LICENSE` is the repository's licence file of that commit: public domain or
MIT No Attribution, at the user's choice.

The launcher decodes the player's soundtrack with it (`launcher/soundtrack.c`).
The implementation is compiled once, in `launcher/soundtrack_mp3.c`, without
the engine's warnings.

To update: replace both files from the new commit and change this file.
