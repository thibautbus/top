# SameBoy, vendored

`Core/` is the `Core/` directory of the SameBoy release pinned in
`config/sameboy.json` (version, tag, commit, SHA-256 of the archive, SHA-256
of the upstream `Core/` tree and of the vendored one) with one patch applied.
`LICENSE` is the Expat (MIT) licence of that release.

One change is made, `clean-sound.patch`: an output option,
`GB_set_clean_dac_output`, 41 lines added and 2 changed in `apu.c` and
`apu.h`. Off, the output is upstream's: each channel's DAC mixed as the Game
Boy Color's analog one, whose level for a silent channel is not zero, so that
turning a channel off and on between two notes is heard as a pop. On:

- the square and noise channels are mixed digitally: silence is zero, as on
  mGBA and the Game Boy Advance;
- the wave channel keeps the hardware's model while it plays (a sample of 0
  is the DAC's highest level, as upstream);
- a square or noise channel stopped, or whose DAC is off, gives zero at once;
- a wave channel stopped with its DAC on gives zero, but for a last sample of
  0, where it stays at the DAC's level as on the console; its DAC turned off,
  it fades out with the DAC's discharge as the console's does, and once the
  discharge is over and the DAC has stayed off for 1/256 of a second more
  (`dac_off_samples`), the channel's
  level is set to zero whatever its last sample, the sound turned off (NR52)
  included. A waveform rewritten while the channel plays, its DAC off for a
  moment only, thus sounds as the console's, while a DAC turned back on after
  a silence, without a note, makes no pop.

So a wave channel stopped by its length counter, its DAC still on, falls to
zero where the console falls to the DAC's level for its last sample: a larger
step than the console's for a last sample of 1 to 3, more often at 25 or 50 %
volume, and the same as the console's for a last sample of 0. The games the port knows stop it by turning its DAC
off (NR30): in Ages, Seasons, Gifts of Kinomi, Moonrise Regalia and Temple of
Seasons, one route each, no wave channel was stopped by its length counter
with its DAC on.

The clean output assumes the high-pass the engine sets,
`GB_HIGHPASS_ACCURATE`: `GB_HIGHPASS_REMOVE_DC_OFFSET` removes the console's
offsets, which the clean mix does not have, and would be wrong with it.

A change of the option rewrites each channel's output at its current level
in the new mix (`clean_dac_switched` lets `update_sample` past its early
return for a channel whose sample stays 0): without it, a channel silent at
the change, such as a square note decayed to volume 0 with its DAC on, would
keep the old mix's level until its next sample, and step from it then.

The option lives in the `unsaved` section of the core's state: the emulated
machine, its savestates and everything the harness fingerprints are the same
either way.

Nothing else in `Core/` is edited: `tools/audit_tracked_files.py`
recomputes the tree hash and fails when it differs from `config/sameboy.json`,
and takes the patch back out of a copy of the tree (`git apply -R`) to check
that it gives the upstream tree's hash. The version string reaches the build
(`GB_VERSION`) and every composite savestate (`oracles_core_version()`) from
that file only.

To update: replace `Core/` and `LICENSE` from the new archive and write the
new tree's hash into `upstream_core_tree_sha256`, apply `clean-sound.patch`
(`git apply --directory=third_party/sameboy
third_party/sameboy/clean-sound.patch`, which must still apply), regenerate
`engine/core/cgb_boot_rom.c` from the new build's
`build/bin/BootROMs/cgb_boot.bin` with `engine/core/gen_boot_rom.py`, then
update `core_tree_sha256` in `config/sameboy.json` (the audit prints the new
tree hash), and say so in the commit that brings it.
