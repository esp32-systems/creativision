# ROMs

The CreatiVision needs its own BIOS. It isn't in the repository, or built in.

## Where it goes

**`/systems/roms/creativision/bios.rom` on the SD card**. Make the two directories, and put it there.

- If it is missing, the display says so, and it starts by itself when it is there.
- Or send it from the PC to a board that is running, even one that is waiting for it : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/creativision/` in that. If it isn't there, `build/roms/creativision/`, beside the program, is looked in. That is where `getroms.py` puts it.

## What it is

Either of these, of 2048 bytes. The first is the one that was tried with everything.

| | CRC32 | SHA-1 | MAME's name |
| --- | --- | --- | --- |
| The CreatiVision's, and the Wizzard's | `c3c590c6` | `5ac620c529e4965efb5560fe824854a44c983757` | `crvision.u20` |
| The FunVision's | `05602697` | `c280b20c8074ba9abb4be4338b538361dfae517f` | `funboot.rom` |

`-bios <file>`, on the PC, uses any other.

## Getting it

```
python3 source/scripts/getroms.py <directory or .zip>
```

It finds it in what you have, by its SHA-1, whatever it is called, and puts it in `build/roms/creativision` with the right name.

## May it be published?

**No.** It is VTech's, and nothing was found that allows it, so it isn't in the repository, and nor are any cartridges.
