# Research foundation: sample-free piano synthesis

This document records the technical basis for the implementation. Papers are references for model design, not proof that the software has achieved acoustic fidelity.

## Core literature

1. Julien Bensa, Stefan Bilbao, Richard Kronland-Martinet, Julius O. Smith III, “The simulation of piano string vibration: from physical models to finite difference schemes and digital waveguides,” *Journal of the Acoustical Society of America* 114(2), 1095–1107 (2003), DOI: 10.1121/1.1587146. The paper derives a transverse stiff-string model with frequency-dependent losses and dispersion, relates stable finite-difference schemes to digital waveguides, discusses parameter extraction across the grand-piano range, and extends the model to coupled strings.
2. Julien Bensa, Olivier Gipouloux, Richard Kronland-Martinet, “Parameter fitting for piano sound synthesis by physical modeling,” *JASA* 118(1), 495–504 (2005), DOI: 10.1121/1.1929230. Uses measured string vibration and perceptually weighted spectral criteria to fit hammer/string parameters.
3. N. Giordano and M. Jiang, “Physical Modeling of the Piano,” *EURASIP Journal on Applied Signal Processing* (2004), 926–933. Describes a piano model calculated from Newtonian mechanics and experimental validation.
4. J. Chabassier, A. Chaigne, P. Joly, “Time domain simulation of a piano. Part 1: model description,” *ESAIM: M2AN* 48(5), 1241–1278 (2014), DOI: 10.1051/m2an/2013136. Models nonlinear hammer contact, stiff strings, longitudinal effects, a damped orthotropic Reissner–Mindlin soundboard plate, bridge coupling, and acoustic radiation.
5. Balázs Bank et al., “Physically Informed Signal Processing Methods for Piano Sound Synthesis: A Research Overview,” *EURASIP JASP* (2003), 941–952. Surveys finite differences, modal methods, digital waveguides, wave-digital filters, hammer, strings, and soundboard.
6. Balázs Bank and László Sujbert, “On the Nonlinear Commuted Synthesis of the Piano,” DAFx-02. Studies nonlinear hammer/string contact and efficient waveguide-based implementation.

## Engineering conclusions

- The string must be stiff and lossy, not an ideal harmonic oscillator. Partial inharmonicity, frequency-dependent damping, and dispersion are essential.
- Hammer/string contact is nonlinear and velocity-dependent. A fixed impulse or velocity-to-volume mapping is not an adequate final model.
- A piano note is generally a string course: one, two, or three strings depending on register. The strings need slight detuning and mechanical coupling to reproduce beating.
- The bridge and soundboard are coupled resonators. A small modal soundboard model is a practical real-time approximation; it must be expanded and calibrated rather than replaced by a generic reverb.
- Sustain pedal changes damper boundary conditions and enables sympathetic energy transfer. It is not merely a long release envelope.
- Model parameters should be estimated from measured instruments and evaluated using attack/envelope, partial frequencies, decay curves, spectral error, and listening tests.

## Online source links

- Bensa et al. 2003: https://pubmed.ncbi.nlm.nih.gov/12942987/
- Bensa et al. 2005: https://pubmed.ncbi.nlm.nih.gov/16119368/
- Giordano & Jiang 2004: https://asp-eurasipjournals.springeropen.com/articles/10.1155/S111086570440105X
- Chabassier et al. 2014: https://www.cambridge.org/core/journals/esa im-mathematical-modelling-and-numerical-analysis/article/abs/time-domain-simulation-of-a-piano-part-1-model-description/4798FFC6D8D748567CC8C7C6FE023BC2
- Bank et al. overview: https://expertise.unimi.it/resource/item/728546?language=en_US

## No-sample policy

No recorded piano audio, SF2/SF3, WAV/AIFF samples, multisamples, impulse-response recordings, or prerecorded wavetable content may be used as a source of musical tone. Synthetic excitation, computed wave propagation, and analytically generated modal responses are allowed. Calibration measurements may inform physical parameters but must not be embedded or replayed as audio samples.