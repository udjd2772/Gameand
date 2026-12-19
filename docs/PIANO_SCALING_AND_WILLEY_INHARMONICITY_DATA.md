# Piano scaling reference and A0–C8 inharmonicity data

**Added:** 2026-12-19  
**Purpose:** source-backed piano scale reference and a complete 88-key generic inharmonicity prior.  
**Status:** reference data only; not a measured calibration of the active Gameand instrument and not automatically applied to the production engine.

## 1. Engelbrecht, Mägi and Stulov — piano scaling in Estonia

**Jüri Engelbrecht, Avo Mägi and Anatoli Stulov**, “Grand Piano Manufacturing in Estonia: The Problem of Piano Scaling,” *Proceedings of the Estonian Academy of Sciences, Engineering*, 5(2), 155–167 (1999), DOI [10.3176/eng.1999.2.06](https://doi.org/10.3176/eng.1999.2.06). [Journal PDF](https://kirj.ee/wp-content/plugins/kirj/pub/eng-2-1999-155-167_20230201181700.pdf).

The abstract describes cooperation between the Tallinn Piano Factory and the Institute of Cybernetics and says the scaling of a medium-sized Estonia piano is considered. In the body, the detailed worked scale and Table 1 are identified as the medium-sized grand piano *Parlour*. This record therefore preserves the supplied article title while retaining the actual model label used for its detailed Table 1. It must not be relabelled as the existing Gameand Estonia-Minion string table.

### What the paper contributes

- It treats piano mensure as a complete per-note string design: speaking length \(L\), strike distance \(l\), string count \(N\), tension \(T\), linear density \(\mu\), steel-core diameter \(d_1\), and one-/two-layer copper winding diameters.
- Equation (1), p. 156, relates tension to target frequency and linear density:
  \[
  T=(2fL)^2\mu.
  \]
  For a solid steel core it also writes \(T=\pi\rho_s(Lfd_1)^2\), using \(\rho_s=7860\ \mathrm{kg\,m^{-3}}\).
- Equation (2), p. 156, defines the equal-tempered semitone progression \(f_{n+1}=2^{1/12}f_n\).
- Equations (3)–(7), pp. 157–158, derive smooth per-string tension transitions as strings per note change from one to two and from two to three. The ideal transition relations are \(T_{10}=\sqrt{2}T_{11}\) and \(T_{25}=\sqrt{3/2}T_{26}\), with relative jumps \(r_{12}=0.3431\) and \(r_{23}=0.2020\).
- Equations (8)–(12), p. 159, determine preliminary linear density and core diameter, account for discrete wire-gauge steps, and constrain relative string stress.
- Equations (13)–(15), pp. 160–161, estimate the mass of singly/doubly wrapped strings. The winding-wire density is given as \(\rho_c=8950\ \mathrm{kg\,m^{-3}}\). The derived expression is
  \[
  \mu_0=\frac{\pi}{4}\left[\rho_s d_1^2+\pi\rho_c(d_2+d_3)(d_1+d_2+d_3)\right].
  \]
- Table 1, pp. 161–163, contains 88 rows of Parlour scale parameters. It shows register-dependent speaking length, one/two/three-string choir, tension, linear density, and wire diameters. The paper states that the Parlour scale uses one string in its lowest ten notes, two strings in the next fifteen, and three strings above that region.

**Important notation warning:** Table 1's column headed \(\sigma\) is the *relative string-stress ratio* associated with Eq. (12), not the stiff-string inharmonicity coefficient \(B\). These two quantities must never be merged.

### Transfer to Gameand

This paper supplies a concrete, internally related piano-scale design example and winding-mass construction. It is a medium-sized Parlour scale, not a universal piano template. Its dimensions, wire gauges, string counts and tensions are not a drop-in replacement for the existing 88-note source data. The existing source file PianoScale.cpp identifies its table as an Estonia-Minion scale. Keep these as separately attributed datasets and compare their assumptions before any parameter transfer.

The paper focuses on scale design, tension distribution and winding diameters. It does not provide the Anthony Willey 88-key \(B\)-coefficient series, and its \(\sigma\) column is not \(B\).

## 2. Anthony Willey, RPT — 88 average inharmonicity coefficients

Source: Anthony Willey, Registered Piano Technician, post dated **2020-07-06 13:06**, “Best Answer” in the Piano Technicians Guild (PTG) Pianotech thread [Incorporating the average inharmonicity constant of each note into the theoretical mathematical model of each temperament](https://my.ptg.org/communities/community-home/digestviewer/viewthread?GroupId=43&MessageKey=8a9b4611-cf64-41ce-9334-5426aa073960&CommunityKey=6265a40b-9fd2-4152-a628-bd7c7d770cbf&tab=digestviewer).

Willey says the list is **not representative of any one piano**. He describes it as an idealized, smoothly varying set based on average parameters from different pianos he measured, provided as a starting point for exploring the mathematics. The forum discussion explicitly notes that inharmonicity varies from piano to piano and depends on scale/size; an averaged curve is not a substitute for measuring the actual instrument.

The post supplies 88 values in ascending chromatic order from A0 through C8. The table below preserves the supplied values; note names and MIDI numbers are added here by mapping the 88 consecutive notes to MIDI 21–108 (A0–C8). \(B_{\mathrm{average}}\) is dimensionless.

| MIDI | Note | B average |
|---:|:---:|---:|
| 21 | A0 | 0.000639 |
| 22 | A#0 | 0.000577 |
| 23 | B0 | 0.000521 |
| 24 | C1 | 0.000471 |
| 25 | C#1 | 0.000426 |
| 26 | D1 | 0.000386 |
| 27 | D#1 | 0.000350 |
| 28 | E1 | 0.000318 |
| 29 | F1 | 0.000289 |
| 30 | F#1 | 0.000264 |
| 31 | G1 | 0.000242 |
| 32 | G#1 | 0.000222 |
| 33 | A1 | 0.000204 |
| 34 | A#1 | 0.000189 |
| 35 | B1 | 0.000176 |
| 36 | C2 | 0.000164 |
| 37 | C#2 | 0.000154 |
| 38 | D2 | 0.000146 |
| 39 | D#2 | 0.000140 |
| 40 | E2 | 0.000135 |
| 41 | F2 | 0.000131 |
| 42 | F#2 | 0.000128 |
| 43 | G2 | 0.000127 |
| 44 | G#2 | 0.000127 |
| 45 | A2 | 0.000128 |
| 46 | A#2 | 0.000130 |
| 47 | B2 | 0.000133 |
| 48 | C3 | 0.000138 |
| 49 | C#3 | 0.000144 |
| 50 | D3 | 0.000151 |
| 51 | D#3 | 0.000159 |
| 52 | E3 | 0.000169 |
| 53 | F3 | 0.000180 |
| 54 | F#3 | 0.000193 |
| 55 | G3 | 0.000207 |
| 56 | G#3 | 0.000223 |
| 57 | A3 | 0.000240 |
| 58 | A#3 | 0.000260 |
| 59 | B3 | 0.000282 |
| 60 | C4 | 0.000306 |
| 61 | C#4 | 0.000333 |
| 62 | D4 | 0.000362 |
| 63 | D#4 | 0.000394 |
| 64 | E4 | 0.000429 |
| 65 | F4 | 0.000468 |
| 66 | F#4 | 0.000511 |
| 67 | G4 | 0.000557 |
| 68 | G#4 | 0.000608 |
| 69 | A4 | 0.000664 |
| 70 | A#4 | 0.000725 |
| 71 | B4 | 0.000792 |
| 72 | C5 | 0.000865 |
| 73 | C#5 | 0.000946 |
| 74 | D5 | 0.001033 |
| 75 | D#5 | 0.001129 |
| 76 | E5 | 0.001234 |
| 77 | F5 | 0.001349 |
| 78 | F#5 | 0.001475 |
| 79 | G5 | 0.001612 |
| 80 | G#5 | 0.001762 |
| 81 | A5 | 0.001926 |
| 82 | A#5 | 0.002106 |
| 83 | B5 | 0.002302 |
| 84 | C6 | 0.002517 |
| 85 | C#6 | 0.002751 |
| 86 | D6 | 0.003008 |
| 87 | D#6 | 0.003288 |
| 88 | E6 | 0.003595 |
| 89 | F6 | 0.003930 |
| 90 | F#6 | 0.004297 |
| 91 | G6 | 0.004698 |
| 92 | G#6 | 0.005136 |
| 93 | A6 | 0.005615 |
| 94 | A#6 | 0.006139 |
| 95 | B6 | 0.006712 |
| 96 | C7 | 0.007338 |
| 97 | C#7 | 0.008022 |
| 98 | D7 | 0.008771 |
| 99 | D#7 | 0.009589 |
| 100 | E7 | 0.010484 |
| 101 | F7 | 0.011462 |
| 102 | F#7 | 0.012531 |
| 103 | G7 | 0.013700 |
| 104 | G#7 | 0.014978 |
| 105 | A7 | 0.016376 |
| 106 | A#7 | 0.017903 |
| 107 | B7 | 0.019574 |
| 108 | C8 | 0.021400 |

Machine-readable copy: [data/anthony_willey_88_B_A0_C8.csv](data/anthony_willey_88_B_A0_C8.csv).

### Partial-frequency relation supplied by Willey

The post gives both equivalent conventions:

\[
F_n=F_0\,n\sqrt{1+B n^2},
\]

where \(F_0\) is the flexible/ideal fundamental, and

\[
F_1=F_0\sqrt{1+B}.
\]

Eliminating \(F_0\) gives the actual-first-partial form used elsewhere in this project:

\[
\boxed{
F_n=F_1\,n
\sqrt{\frac{1+B n^2}{1+B}}.
}
\]

When \(B=0\), this reduces to \(F_n=nF_1\). The first partial remains exactly \(F_1\) in the normalized form.

### Limits and correct engineering use

1. Treat the 88 values as a **generic, averaged reference curve**, not as measurements of the current piano, a named brand, or the Estonia-Minion/Parlour scale.
2. Do not overwrite the source's \(B_{\mathrm{average}}\) values with values computed from the current wire geometry. Store them as a separate research/reference dataset so comparisons remain reproducible.
3. For a physically specified string, the stiff-string model derives
   \[
   B=\frac{\pi^2EI_A}{TL^2}.
   \]
   This geometry-derived \(B\) is instrument- and string-specific. The Willey curve can be used as an initial prior or plausibility comparison, but any fit must preserve provenance and be validated against measured partial frequencies.
4. Do not confuse the PTG thread's averaged \(B\) with Engelbrecht et al.'s Table 1 stress-ratio \(\sigma\).
5. The published thread also contains Willey's caution that piano-to-piano variation is substantial; the averaged series is not an accuracy guarantee or a tuning target for every instrument.

## 3. Relationship to the existing Gameand sources

- PianoScale.cpp currently holds a separately attributed Estonia-Minion 88-note scale with frequency, speaking length, hammer distance, tension, string count, linear density and core diameter.
- The active processor computes an effective core bending rigidity from its steel-core diameter and Young's-modulus assumption, then derives note-specific tension. This yields a geometry-dependent inharmonicity basis; the PTG series is not presently a runtime field in PianoScaleEntry.
- The new Parlour scale table and Willey coefficients are therefore **documentation/reference inputs only**. No production note parameters, tension values, \(EI\), \(B\), modal frequencies, sound or user-visible tuning were changed by adding this source record.

## References

1. Engelbrecht, J., Mägi, A. and Stulov, A. (1999). “Grand Piano Manufacturing in Estonia: The Problem of Piano Scaling.” *Proc. Estonian Acad. Sci. Eng.*, 5(2), 155–167. [DOI](https://doi.org/10.3176/eng.1999.2.06), [journal PDF](https://kirj.ee/wp-content/plugins/kirj/pub/eng-2-1999-155-167_20230201181700.pdf). Relevant sections: §2 and Eqs. (1)–(2), p. 156; §3 and Eqs. (3)–(7), pp. 157–158; §4 and Eqs. (8)–(12), p. 159; §5 and Eqs. (13)–(15), pp. 160–161; Table 1, pp. 161–163.
2. Willey, A. (2020-07-06 13:06). PTG Pianotech thread, Best Answer, [original discussion and 88-note series](https://my.ptg.org/communities/community-home/digestviewer/viewthread?GroupId=43&MessageKey=8a9b4611-cf64-41ce-9334-5426aa073960&CommunityKey=6265a40b-9fd2-4152-a628-bd7c7d770cbf&tab=digestviewer), values in the public thread rendering at the Best Answer post.

This record adds source data and traceability only. It is not a parameter-fitting result, a claim of measured current-piano inharmonicity, or acoustic approval.
