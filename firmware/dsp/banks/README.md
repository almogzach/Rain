# Rain's DX7 banks

Sounds 10 to 13: 32-voice DX7 bulk dumps (`.syx`, 4104 bytes each).
`rain/tools/gen_rain_banks.py` turns them into `rain/dsp/rain_banks.cc`; run it
after changing a bank, and re-measure `rain/dsp/rain_voice_trim.inc`.

Voices marked *original* (tabla, pipes, bamboo, bottle) were made for Rain. The
others are Yamaha factory voices (ROM and VRC cartridges, DX5, DX7II, DX7S) from
the Yamaha DX7 patch library collection
(github.com/visualizersdotnl/Yamaha-DX7-patch-library), renamed, with values past
the DX7's ranges clamped. *Octave up*: the voice sounded an octave under its
note, so its operator ratios are doubled.

## Sound 10: pads and ambience

`rain_10_pads_ambience.syx`

| Voice | Name | Source |
|------:|------|--------|
| 1 | OB GENI | VRC-111 B #7 (OB Geni 2) |
| 2 | ST ELMOS | VRC-108 A #18 (St.Elmo's) |
| 3 | HUFFSYNTH | VRC-107 B #7 (Huffsynth) |
| 4 | SYN VOX | VRC-106 B #5 (SYN. VOX 1) |
| 5 | REVERB STR | VRC-108 A #29 (ReverbStrg) |
| 6 | LONG HAIR | VRC-112 A #29 (LONG HAIR) |
| 7 | STR PAD | VRC-111 B #14 (StrPd7%%%) |
| 8 | STR SWEEP | VRC-111 B #15 (StrSweep ) |
| 9 | SANCTUS | VRC-112 A #21 (SANCTUS) |
| 10 | GRACEVOICE | VRC-112 A #20 (GRACEVOICE) |
| 11 | SPACE TRIP | VRC-112 A #31 (SPACE-TRIP) |
| 12 | MILKY WAYS | VRC-108 A #6 (MilkyWays) |
| 13 | BOWED BELL | VRC-107 B #17 (Bowed bell) |
| 14 | FM GROWTH | VRC-108 A #32 (FM-Growth) |
| 15 | DIGI PAD | VRC-110 B #4 (Digi Pad ), octave up |
| 16 | FILTER SWP | ROM4B #20 (FILTER SWP), octave up |
| 17 | DIGI PAD 2 | VRC-111 B #17 (Digi Pad ) |
| 18 | SHIMMER | ROM2B #23 (SHIMMER) |
| 19 | WAVE 1 | VRC-105 A #7 (WAVE     1) |
| 20 | WAVE 2 | VRC-105 A #8 (WAVE     2) |
| 21 | WAVE 3 | VRC-105 A #9 (WAVE     3) |
| 22 | HEAVY RAIN | VRC-105 A #1 (HEAVY RAIN) |
| 23 | STORM | VRC-105 A #3 (STORM    1) |
| 24 | THUNDER | VRC-107 B #29 (Thunderon) |
| 25 | RUMBLE | VRC-105 A #11 (RUMB.EARTH) |
| 26 | WATER GDN | ROM2B #25 (WATER GDN) |
| 27 | RAINDROPS | VRC-108 B #25 (RainDrops) |
| 28 | WATERDROP | VRC-105 A #5 (WATERDROP) |
| 29 | INSECTS | VRC-105 B #4 (INSECTS  2) |
| 30 | BIRD | VRC-105 B #6 (BIRD     1) |
| 31 | JUNGLEBIRD | VRC-1003 B (33-64) #17 (Junglebird) |
| 32 | WIND BELL | VRC-104 B #17 (WIND BELL1) |

## Sound 11: soft

`rain_11_soft.syx`

| Voice | Name | Source |
|------:|------|--------|
| 1 | SOFT ORGAN | DX7SInternalB #21 (SoftOrgan) |
| 2 | E.ORGAN 1 | ROM1A #17 (E.ORGAN 1), octave up |
| 3 | E.ORGAN 3 | VRC-103 B #19 (E. ORGAN 3) |
| 4 | E.ORGAN 4 | VRC-1002 A (1-32) #22 (E.Organ 4) |
| 5 | SYN ORGAN | VRC-106 B #13 (SYN.ORG. 3) |
| 6 | PUFF ORGAN | VRC-107 A #9 (<Puf> Orgn) |
| 7 | PUFF PIPES | DX7SInternalB #24 (PuffPipes) |
| 8 | PIPE ORGAN | VRC-1002 A (1-32) #26 (P.Organ 3) |
| 9 | HARMONIUM | DX7SInternalB #26 (Harmonium1) |
| 10 | CALLIOPE | ROM1B #20 (CALIOPE) |
| 11 | HARMONICA | VRC-102 B #21 (HARMONICA2) |
| 12 | CLARINET | VRC-102 A #11 (CLARINET 1), octave up |
| 13 | ALTO FLUTE | VRC-102 A #6 (ALTO FLUTE) |
| 14 | WIND FLUTE | VRC-109 B #3 (WIND-FLUTE) |
| 15 | PENNY FLUT | VRC-110 B #24 (PennyFlut) |
| 16 | TOY FLUTE | VRC-1002 B (1-32) #21 (Toyflute) |
| 17 | PAN FLUTE | VRC-102 B #18 (PANFLUTE2) |
| 18 | OCARINA | VRC-1002 B (1-32) #15 (Ocarina 1) |
| 19 | SOFT HORN | VRC-109 B #11 (SOFT HORN) |
| 20 | SOFT CHOIR | VRC-109 B #23 (SOFT CHOIR) |
| 21 | WHISP CHOR | VRC-109 B #24 (WHISP-CHOR) |
| 22 | VOICE | ROM1A #30 (VOICE   1) |
| 23 | F CHORUS | VRC-103 B #5 (F.CHORUS 1) |
| 24 | GLASS HARP | VRC-104 B #21 (GLASSHARP2) |
| 25 | GLASSPHONE | VRC-109 A #12 (GLASSPHONE) |
| 26 | OLDIES EP | VRC-1001 A (1-32) #8 (Oldies Ep) |
| 27 | COTTONBALL | VRC-1001 A (1-32) #11 (CottonBall) |
| 28 | E.PIANO 2 | VRC-101 A #8 (E.PIANO  2) |
| 29 | VIBES | VRC-101 B #26 (VIB.    2) |
| 30 | GOOD VIBES | VRC-108 A #15 (Good-Vibes) |
| 31 | SOFT MALLT | VRC-1001 A (1-32) #28 (Soft Mallt) |
| 32 | CELESTE | VRC-101 A #18 (CELESTE  1) |

## Sound 12: drums

`rain_12_drums.syx`

| Voice | Name | Source |
|------:|------|--------|
| 1 | TABLA NA | *original* |
| 2 | TABLA TIN | *original* |
| 3 | TABLA TUN | *original* |
| 4 | TABLA GE | *original* |
| 5 | TAIKO 1 | VRC-1003 B (1-32) #1 (TaikoDrum1) |
| 6 | TAIKO 2 | VRC-1003 B (1-32) #2 (TaikoDrum2) |
| 7 | TAIKO TOM | VRC-1003 B (1-32) #6 (TaikoTom 2), octave up |
| 8 | GRANCASSA | VRC-1003 B (1-32) #3 (Grancassa1) |
| 9 | JPN DRUM 1 | VRC-104 A #19 (JPN.DRUM 1), octave up |
| 10 | JPN DRUM 4 | VRC-104 A #22 (JPN.DRUM 4) |
| 11 | CONGA 1 | VRC-104 A #17 (CONGAS   1), octave up |
| 12 | CONGA 2 | VRC-1003 A (1-32) #9 (Conga 2), octave up |
| 13 | CONGADRUM | VRC-107 B #32 (Congadrum), octave up |
| 14 | BONGO 1 | VRC-1003 A (1-32) #11 (Bongo 1) |
| 15 | BONGO 2 | VRC-1003 A (1-32) #12 (Bongo 2), octave up |
| 16 | HANDRUM | VRC-107 B #31 (Handrum) |
| 17 | CLAVE DRUM | VRC-108 B #10 (Clave-Drum), octave up |
| 18 | CONGACLAVE | VRC-108 B #9 (CongaClave) |
| 19 | TIMBALE 1 | VRC-104 A #15 (TIMBALES 1) |
| 20 | TIMBALE 2 | VRC-104 A #16 (TIMBALES 2), octave up |
| 21 | TOM 1 | VRC-104 A #5 (TOM-TOM  2), octave up |
| 22 | TOM 2 | VRC-1003 A (1-32) #5 (Tom.1), octave up |
| 23 | ROTO TOM | DX5B2 #12 (ROTO TOMS), octave up |
| 24 | METAL TOM | VRC-109 B #27 (METAL TOM) |
| 25 | TIMPANI | VRC-104 A #24 (TIMPANI  1), octave up |
| 26 | IRON TIMPA | VRC-109 B #26 (IRON TIMPA), octave up |
| 27 | LOG DRUM | ROM2A #32 (LOG DRUM), octave up |
| 28 | HEXA DRUM | VRC-112 B #23 (HEXA-B-DR.) |
| 29 | BASS DRUM | VRC-104 A #7 (BASS DR. 2), octave up |
| 30 | KICK | DX5A2 #9 (KICK DRUM) |
| 31 | SIDESTICK | VRC-1003 B (1-32) #24 (Sidestick1) |
| 32 | SNARE | VRC-1003 A (1-32) #3 (Snare Dr.1) |

## Sound 13: pipes, wood, metal

`rain_13_pipes_wood_metal.syx`

| Voice | Name | Source |
|------:|------|--------|
| 1 | PIPE LOW | *original* |
| 2 | PIPE HIGH | *original* |
| 3 | BAMBOO | *original* |
| 4 | BOTTLE | *original* |
| 5 | BAMBOO MAR | VRC-101 B #15 (BAMBOO MAR) |
| 6 | STONEPHONE | DX7IIFDVoice64B #6 (StonePhone) |
| 7 | QUENA | VRC-1002 B (1-32) #4 (Quena 2) |
| 8 | MUKKURI | VRC-1003 B (1-32) #19 (Mukkuri) |
| 9 | WOODBLOCK | VRC-104 A #29 (W. BLOCK 1) |
| 10 | WOOD BALLS | VRC-110 A #14 (WoodBalls), octave up |
| 11 | WOOD GONG1 | VRC-112 B #17 (WOOD GONG1) |
| 12 | WOOD GONG3 | VRC-112 B #19 (WOOD GONG3), octave up |
| 13 | CLAVES | VRC-104 B #1 (CLAVES) |
| 14 | KALIMBA | VRC-101 B #16 (KARIMBA) |
| 15 | THUMBPICK | VRC-1001 A (33-64) #6 (Thumbpick1) |
| 16 | MARIMBAHH | VRC-111 A #4 (MarimBahh) |
| 17 | XYLO WOOD | VRC-110 A #15 (XyloHrdWd) |
| 18 | BAKKET | VRC-1001 A (33-64) #10 (Bakket 2) |
| 19 | GUIRO | VRC-104 B #2 (GUIRO) |
| 20 | CABASA | VRC-104 B #4 (KABASA) |
| 21 | GAMEL BELL | VRC-1001 B (1-32) #28 (Gamel.Bell) |
| 22 | GAMELAN | VRC-1003 A (33-64) #29 (Gamelan  1) |
| 23 | BALI GONG | VRC-112 A #24 (BALI GONG) |
| 24 | AGOGO | VRC-1003 A (33-64) #11 (Agogobell1) |
| 25 | COWBELL | VRC-104 B #15 (COW BELL 2) |
| 26 | STEEL DRUM | ROM1A #27 (STEEL DRUM) |
| 27 | HANDBELL | VRC-101 B #31 (HANDBELL 1) |
| 28 | TEMPLEBELL | VRC-105 B #15 (TEMP.BELL1), octave up |
| 29 | LONG GONG | VRC-107 B #21 (Long gong) |
| 30 | WINDCHIME | VRC-1003 A (33-64) #4 (Windchime2) |
| 31 | FLEXATONE | VRC-1003 A (33-64) #21 (Flexatone) |
| 32 | TAMBOURINE | VRC-104 B #5 (TAMBLN.  1) |
