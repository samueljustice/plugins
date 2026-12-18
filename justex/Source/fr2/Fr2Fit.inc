// The limiter's constants. Mode 4 (two stores in volts that drain back into the signal), fitted on 18 Dec 2026 to the unit's own gain
// read from pilot tones on the linked quiet channel of the 17 Dec recording (held tones, thumps, a burst on a step, 60 Hz + 7 kHz),
// to both channels' waveforms there, and to the steady reduction on the stepped recording of 17 Dec up to 45 dB over full scale.
// Goes with detectorHz 0.826, detectorOrder 4 and releaseKnee 2 in Fr2Limiter.h. NOT YET REVIEWED BY EAR.
// Before this (mode 0, two followers in dB with a fixed 102 dB a second release): { 0, -4.300f, 0.8082f, 14.07f, 24.0f, 0.0052f, 0.0318f, 0.6157f, 102.1f }
inline constexpr Fit FIT { 4, -4.150f, 0.822f, 14.17f, 10.9f, 0.00912f, 0.1117f, 0.827f, 145.1f };
