# SNDBIOS

XBIOS polyfill by [Neil Rackett](https://neilrackett.com/atarist)

## Introduction

SNDBIOS is a minimal TOS 4.x (Falcon) XBIOS sound API polyfill (opcodes 128-141) for Atari STE, Mega STE and TT 8-bit DMA sound, to support audio in projects like [ScummVM](https://github.com/scummvm/scummvm) and [SDL 1.2](https://github.com/libsdl-org/SDL-1.2).

## Build

```bash
stcmd make
```

Copy `SNDBIOS.PRG` from `dist` to `C:\AUTO\`.

## Supported

| Call                                                               | Behaviour                                                                              |
| ------------------------------------------------------------------ | -------------------------------------------------------------------------------------- |
| `Locksnd` / `Unlocksnd`                                            | Full                                                                                   |
| `Soundcmd`                                                         | `SETPRESCALE` sets the STE/TT rate. Other modes are stored and returned only.          |
| `Setbuffer`                                                        | Playback only. Rejects TT-RAM buffers.                                                 |
| `Setmode`                                                          | `MODE_STEREO8` and `MODE_MONO`. 16-bit modes return -1.                                |
| `Buffoper`                                                         | Play enable and repeat                                                                 |
| `Buffptr`                                                          | Play pointer                                                                           |
| `Devconnect`                                                       | Falcon prescalers are mapped to the nearest STE/TT rate.                               |
| `Sndstatus`                                                        | `SND_RESET` stops playback.                                                            |
| `Settracks`, `Setmontracks`, `Setinterrupt`, `Dsptristate`, `Gpio` | Accepted and do nothing. The end-of-frame interrupt is hardwired to Timer A and GPIP7. |

It doesn't install on a Falcon or a plain ST. It doesn't install twice, because it checks the XBRA ID `SndB`.
