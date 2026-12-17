# STS-J106 — parameters

Every parameter the host sees, in host order (the order is the parameter id: `dsp/J106Params.h`). Ranges are in the
parameter's own units; the interface may show some of them in friendlier ones (a cutoff in Hz, a time in ms).
All 51 are automatable and saved with your project.

- [Global](#global)
- [LFO](#lfo)
- [DCO](#dco)
- [Filter](#filter)
- [Env 1](#env-1)
- [Env 2](#env-2)
- [Bend](#bend)
- [Chorus](#chorus)
- [Delay](#delay)
- [Reverb](#reverb)

## Global

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 5 | Pulse Width | 0 … 100 % | 0 % |
| 6 | PWM Source | Man · LFO · Env | Man |
| 7 | Pulse Level | 0 … 100 % | 0 % |
| 8 | Saw Level | 0 … 100 % | 100 % |
| 9 | Sub Level | 0 … 100 % | 0 % |
| 10 | Noise Level | 0 … 100 % | 0 % |
| 11 | High-Pass | 0 … 100 % | 0 % |
| 12 | Cutoff | 0 … 100 % | 70 % |
| 13 | Resonance | 0 … 100 % | 0 % |
| 16 | Key Follow | −100 … 100 % | 50 % |
| 17 | Velocity → Filter | 0 … 100 % | 0 % |
| 26 | VCA Mode | Env 1 · Env 2 · Gate | Env 1 |
| 27 | Tone | −100 … 100 % | 0 % |
| 28 | Velocity → Amp | 0 … 100 % | 20 % |
| 29 | Condition | 0 … 100 % | 25 % |
| 30 | Portamento | 0 … 100 % | 0 % |
| 31 | Voice Mode | Poly 1 · Poly 2 · Solo · Unison | Poly 1 |
| 32 | Unison Detune | 0 … 100 % | 35 % |
| 33 | Hold | Off · On | Off |
| 34 | Spread | 0 … 100 % | 15 % |
| 35 | Volume | 0 … 100 % | 30 % |
| 36 | Master Tune | −100 … 100 % | 0 % |
| 46 | Ping-Pong | Off · On | On |

## LFO

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 0 | LFO Rate | 0 … 100 % | 45 % |
| 1 | LFO Delay | 0 … 100 % | 0 % |
| 2 | LFO Key Trigger | Off · On | Off |

## DCO

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 3 | DCO Range | 16′ · 8′ · 4′ | 8′ |
| 4 | DCO LFO | 0 … 100 % | 0 % |

## Filter

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 14 | Filter Env | −100 … 100 % | 30 % |
| 15 | Filter LFO | 0 … 100 % | 0 % |

## Env 1

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 18 | Env 1 Attack | 0 … 100 % | 0 % |
| 19 | Env 1 Decay | 0 … 100 % | 40 % |
| 20 | Env 1 Sustain | 0 … 100 % | 40 % |
| 21 | Env 1 Release | 0 … 100 % | 30 % |

## Env 2

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 22 | Env 2 Attack | 0 … 100 % | 0 % |
| 23 | Env 2 Decay | 0 … 100 % | 40 % |
| 24 | Env 2 Sustain | 0 … 100 % | 100 % |
| 25 | Env 2 Release | 0 … 100 % | 30 % |

## Bend

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 37 | Bend Range | 0 … 12 | 2 |
| 38 | Bend → Filter | 0 … 100 % | 0 % |

## Chorus

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 39 | Chorus | Off · I · II · I+II | I |
| 40 | Chorus Level | 0 … 100 % | 100 % |

## Delay

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 41 | Delay On | Off · On | Off |
| 42 | Delay Time | 1/16 · 1/8T · 1/8 · 1/4T · 1/8D · 1/4 · 1/4D · 1/2 | 1/8D |
| 43 | Delay Feedback | 0 … 100 % | 35 % |
| 44 | Delay Mix | 0 … 100 % | 25 % |
| 45 | Delay Tone | 0 … 100 % | 55 % |

## Reverb

| # | Parameter | Range | Default |
|--:|:--|:--|:--|
| 47 | Reverb On | Off · On | Off |
| 48 | Reverb Size | 0 … 100 % | 45 % |
| 49 | Reverb Damp | 0 … 100 % | 50 % |
| 50 | Reverb Mix | 0 … 100 % | 22 % |


[← back to the README](../README.md)
