// Presets propios de texturr. Cada uno parte de los valores por defecto y
// cambia solo lo indicado ("id=valor"; en las listas, el indice).
#pragma once

namespace texturr
{
struct Preset { const char* name; const char* values; };

inline constexpr Preset presets[] = {
    { "Init", "" },
    // Texturas
    { "Texture - Warm halo", "a_mode=3 a_size=260 a_density=30 a_chord=2 a_blur=0.7 a_shimmer=0.1 a_evolve=0.3 a_cutoff=6000 mix=0.65 rv_on=1 rv_decay=6 rv_mix=0.35" },
    { "Texture - Glass choir", "a_mode=3 a_size=220 a_density=35 a_chord=6 a_blur=0.8 a_shimmer=0.7 a_evolve=0.4 a_phrase=3 a_feedback=0.4 mix=0.7 rv_on=1 rv_decay=9 rv_colour=0 rv_mix=0.45" },
    { "Texture - Slow chords", "a_mode=3 a_size=350 a_density=28 a_chord=4 a_evolve=1 a_phrase=5 a_sync=1 a_blur=0.6 mix=0.7 rv_on=1 rv_decay=5 rv_mix=0.3" },
    { "Texture - Deep bed", "a_mode=3 a_size=400 a_density=30 a_chord=1 a_pitch=-12 a_blur=0.9 a_shimmer=0 a_evolve=0.3 a_cutoff=1800 a_feedback=0.5 b_on=1 b_mode=3 b_size=300 b_chord=2 b_level=-10 mix=0.7 rv_on=1 rv_colour=1 rv_decay=10 rv_mix=0.4" },
    { "Texture - Tape dream", "a_mode=3 a_size=200 a_density=25 a_chord=3 a_evolve=0.6 a_phrase=7 a_reverse=0.3 a_blur=0.5 mix=0.6 ch_on=1 ch_mode=0 dl_on=1 dl_style=1 dl_sync=2 dl_feedback=0.55 dl_mix=0.3 rv_on=1 rv_mix=0.3" },
    { "Texture - Pulse garden", "a_mode=3 a_size=100 a_density=20 a_chord=7 a_evolve=0.9 a_phrase=11 a_sync=2 a_blur=0.35 a_spread=1 mix=0.65 dl_on=1 dl_sync=2 dl_mix=0.3 rv_on=1 rv_mode=1 rv_mix=0.3" },
    { "Texture - Frozen light", "a_mode=3 a_size=450 a_density=40 a_chord=5 a_blur=1 a_shimmer=0.5 a_evolve=0.2 a_feedback=0.7 mix=0.8 ch_on=1 ch_mode=1 rv_on=1 rv_decay=12 rv_mix=0.5" },
    { "Texture - Phrase maker", "a_mode=3 a_size=60 a_density=15 a_chord=4 a_evolve=1 a_phrase=4 a_sync=2 a_blur=0.2 a_shimmer=0.15 a_accent=0.5 mix=0.75 dl_on=1 dl_sync=3 dl_feedback=0.4 dl_mix=0.3 rv_on=1 rv_mix=0.25" },
    { "Texture - Accents", "a_mode=3 a_size=45 a_density=20 a_chord=2 a_evolve=0.5 a_phrase=13 a_sync=4 a_blur=0 a_accent=1 a_spread=0.8 mix=0.7 rv_on=1 rv_mode=1 rv_decay=2 rv_mix=0.25" },
    { "Texture - Broken silk", "a_mode=3 a_size=220 a_chord=6 a_blur=0.7 a_evolve=0.5 a_phrase=2 b_on=1 b_mode=2 b_sync=3 b_chance=0.75 b_repeats=4 b_level=-6 b_spread=0.8 mix=0.7 rv_on=1 rv_mix=0.3" },
    { "Texture - Three skies", "a_mode=3 a_size=250 a_chord=2 a_evolve=0.7 a_phrase=9 a_sync=1 b_on=1 b_mode=3 b_size=180 b_chord=0 b_pitch=12 b_shimmer=0.4 b_evolve=0.9 b_phrase=2 b_sync=2 b_level=-9 b_spread=1 c_on=1 c_mode=3 c_size=400 c_chord=0 c_pitch=-12 c_level=-8 mix=0.7 rv_on=1 rv_decay=7 rv_mix=0.35" },
    // Nubes
    { "Cloud - Cafe con leche", "a_size=260 a_density=25 a_spray=400 a_feedback=0.5 a_feedbackLp=4500 a_shape=0 mix=0.6 a_move=3 a_range=1500 rv_on=1 rv_colour=2 rv_mix=0.3" },
    { "Cloud - Vapor", "a_size=400 a_density=30 a_spray=700 a_pitch=12 a_level=-6 b_on=1 b_size=350 b_spray=500 b_feedback=0.6 mix=0.7 a_move=3 b_move=2 b_speed=0.25 rv_on=1 rv_decay=6 rv_mix=0.4" },
    { "Cloud - Pentatonic rain", "a_size=120 a_density=18 a_pitchRandom=12 a_scale=4 a_spray=500 a_feedback=0.45 mix=0.6 a_jitter=0.8 dl_on=1 dl_sync=2 dl_mix=0.3 rv_on=1 rv_mode=1 rv_mix=0.3" },
    { "Cloud - Deep roast", "a_size=450 a_pitch=-12 a_spray=300 a_cutoff=1800 a_feedback=0.55 b_on=1 b_size=300 b_pitch=-24 b_level=-9 mix=0.6 a_move=2 a_speed=0.2 rv_on=1 rv_colour=1 rv_decay=7" },
    { "Cloud - Backwards", "a_size=350 a_reverse=1 a_spray=250 a_feedback=0.5 mix=0.65 a_move=2 rv_on=1 rv_mix=0.35" },
    // Reverb
    { "Space - Small wood room", "a_size=70 a_density=90 a_offset=12 a_spray=60 a_feedback=0.35 a_feedbackLp=3500 a_spread=1 mix=0.35" },
    { "Space - Long hall", "a_size=200 a_density=60 a_offset=40 a_spray=350 a_feedback=0.82 a_feedbackLp=5000 a_spread=1 b_on=1 b_size=260 b_density=40 b_offset=120 b_spray=600 b_feedback=0.8 b_level=-8 mix=0.45" },
    { "Space - Shimmer", "a_size=250 a_density=35 a_spray=300 a_feedback=0.75 b_on=1 b_pitch=12 b_size=200 b_spray=400 b_feedback=0.7 b_feedbackHp=500 b_level=-9 mix=0.5 rv_on=1 rv_decay=9 rv_colour=0 rv_mix=0.4" },
    // Chorus
    { "Chorus - Gentle", "a_size=90 a_density=35 a_offset=14 a_spray=12 a_pitchRandom=0.15 a_spread=1 a_feedback=0 mix=0.5" },
    { "Chorus - Wide trio", "a_size=80 a_offset=10 a_spray=8 a_pitch=0.1 a_feedback=0 b_on=1 b_size=110 b_offset=22 b_spray=10 b_pitch=-0.1 b_level=0 c_on=1 c_size=60 c_offset=34 c_spray=15 c_level=-6 m1_rate=0.35 m1_dest1=4 m1_amount1=0.12 mix=0.55" },
    // Wow y cinta
    { "Tape - Wow", "a_size=120 a_density=40 a_offset=20 a_spray=0 a_spread=0 a_feedback=0 a_cutoff=7000 m1_rate=0.8 m1_dest1=1 m1_amount1=0.16 m3_rate=6 m3_dest1=1 m3_amount1=0.07 drive=6 mix=1" },
    { "Tape - Warped memory", "a_size=250 a_offset=250 a_spray=40 a_feedback=0.55 a_feedbackLp=2800 a_cutoff=4500 m1_rate=0.25 m1_dest1=1 m1_amount1=0.22 drive=8 mix=0.6 dl_on=1 dl_style=1 dl_wow=0.7 dl_time=420" },
    // Radio
    { "Radio - Small speaker", "a_size=60 a_density=50 a_spray=0 a_spread=0 a_feedback=0 a_filter=2 a_slope=1 a_cutoff=1500 a_reso=0.9 drive=16 mix=1 output=-4" },
    { "Radio - Lost signal", "a_size=45 a_density=25 a_spray=30 a_filter=2 a_cutoff=1800 a_reso=2.5 m3_rate=7 m3_smooth=0 m3_dest1=6 m3_amount1=0.6 m3_dest2=7 m3_amount2=0.7 drive=12 mix=0.9" },
    // Bateria
    { "Drums - Thickener", "a_size=30 a_density=80 a_offset=8 a_spray=4 a_pitch=-12 a_spread=0.3 a_feedback=0 a_cutoff=2500 drive=9 mix=0.35" },
    { "Drums - Room smack", "a_size=50 a_density=70 a_offset=18 a_spray=25 a_feedback=0.4 a_spread=1 m2_attack=2 m2_release=120 m2_dest1=7 m2_amount1=0.5 drive=10 mix=0.4 rv_on=1 rv_mode=0 rv_decay=0.8 rv_mix=0.3" },
    { "Drums - Ghost hits", "a_sync=4 a_size=70 a_offset=250 a_spray=250 a_reverse=0.3 a_feedback=0.3 mix=0.45" },
    // Ritmo
    { "Rhythm - Sixteenths", "a_sync=4 a_size=80 a_spray=0 a_feedback=0.3 a_shape=0.7 mix=0.6" },
    { "Rhythm - Triplet steps", "a_sync=3 a_size=140 a_spray=0 a_offset=200 a_pitchRandom=12 a_scale=5 a_shape=0.6 a_feedback=0.4 mix=0.6" },
    { "Rhythm - Call and answer", "a_sync=2 a_size=160 a_spray=0 a_spread=1 b_on=1 b_sync=3 b_size=90 b_offset=330 b_pitch=7 b_spray=0 b_level=-4 b_shape=0.8 mix=0.6 dl_on=1 dl_sync=2 dl_style=0 dl_mix=0.3" },
    { "Rhythm - Filter pulse", "a_sync=4 a_size=110 a_cutoff=1200 a_reso=3 m1_sync=5 m1_wave=1 m1_dest1=6 m1_amount1=0.65 a_feedback=0.45 mix=0.7" },
    // Movimiento
    { "Motion - Slow drift", "a_move=3 a_speed=0.3 a_range=2200 a_size=220 a_density=22 a_jitter=0.6 a_spray=80 b_on=1 b_move=1 b_speed=0.5 b_pitch=12 b_level=-12 rv_on=1 rv_decay=8 rv_mix=0.45 mix=0.75" },
    { "Motion - Rewinding", "a_move=2 a_speed=1.2 a_range=1800 a_size=140 a_spray=20 dl_on=1 dl_style=1 dl_sync=2 dl_mix=0.4 rv_on=1 rv_mode=1 mix=0.7" },
    { "Motion - Scrub loop", "a_move=1 a_speed=2 a_range=600 a_size=90 a_density=30 a_spray=0 a_jitter=0.1 a_shape=0.5 dl_on=1 dl_sync=4 mix=0.8" },
    { "Motion - Constellation", "a_move=3 a_speed=1.4 a_range=2500 a_size=60 a_density=10 a_jitter=0.9 a_pitchRandom=12 a_scale=5 a_spread=1 dl_on=1 dl_sync=2 dl_feedback=0.55 rv_on=1 rv_mode=2 rv_decay=10 rv_colour=0 rv_mix=0.5 mix=0.7" },
    // Bucles
    { "Loop - Eighth echoes", "a_mode=1 a_sync=2 a_repeats=4 a_shape=0.5 a_spread=0.3 mix=0.6 dl_on=1 dl_sync=2 dl_mix=0.25" },
    { "Loop - Octave ladder", "a_mode=1 a_sync=4 a_repeats=8 a_pitchRandom=12 a_scale=5 a_shape=0.7 a_spread=0.8 b_on=1 b_mode=1 b_sync=1 b_repeats=2 b_pitch=-12 b_level=-6 mix=0.65 rv_on=1 rv_mix=0.3" },
    { "Loop - Dream repeater", "a_mode=1 a_sync=1 a_repeats=4 a_shape=0 a_feedback=0.45 b_on=1 b_pitch=12 b_size=260 b_density=30 b_smooth=0.9 b_level=-10 mix=0.55 ch_on=1 rv_on=1 rv_decay=7 rv_mix=0.4" },
    // Glitch
    { "Glitch - Broken beat", "a_mode=2 a_sync=2 a_chance=0.6 a_repeats=2 a_shape=0.9 a_spread=0.2 mix=0.8" },
    { "Glitch - Stutter garden", "a_mode=2 a_sync=2 a_chance=0.85 a_repeats=4 a_shape=0.8 a_pitchRandom=12 a_scale=5 a_spread=0.7 mix=0.75 dl_on=1 dl_sync=2 dl_mix=0.3 rv_on=1 rv_mix=0.25" },
    { "Glitch - Three streams", "a_mode=2 a_sync=2 a_chance=0.5 a_shape=0.8 b_on=1 b_mode=1 b_sync=4 b_repeats=8 b_pitch=12 b_offset=500 b_level=-8 b_spread=1 c_on=1 c_size=300 c_density=25 c_smooth=0.9 c_pitch=-12 c_level=-8 mix=0.7 rv_on=1 rv_mix=0.3" },
    // Pasos
    { "Steps - Infiltrated", "a_on=0 mix=0 sq_on=1 sq_s3=1 sq_s7=3 sq_s8=7 sq_s11=5 sq_s13=1 sq_s15=4 sq_s16=2" },
    { "Steps - Chopped tape", "a_on=0 mix=0 sq_on=1 sq_s2=7 sq_s4=4 sq_s6=9 sq_s8=3 sq_s10=8 sq_s12=2 sq_s14=6 sq_s16=4 ch_on=1 ch_mode=1" },
    { "Steps - Grain and gate", "a_mode=1 a_sync=2 a_repeats=2 mix=0.5 sq_on=1 sq_s4=7 sq_s7=1 sq_s8=1 sq_s12=3 sq_s15=6 sq_s16=4 rv_on=1 rv_mix=0.25" },
    // Juego
    { "Play - Glitch table", "a_sync=4 a_size=55 a_offset=300 a_reverse=0.4 a_shape=1 m3_rate=8 m3_smooth=0 m3_dest1=4 m3_amount1=0.6 m3_dest2=1 m3_amount2=0.7 a_scale=5 mix=0.7" },
    { "Play - Follow my touch", "a_size=100 a_density=12 a_spray=200 m2_dest1=3 m2_amount1=0.8 m2_dest2=1 m2_amount2=0.7 a_scale=2 mix=0.6" },
    { "Play - Macro bloom", "a_size=120 a_spray=80 m4_dest1=5 m4_amount1=0.9 m4_dest2=8 m4_amount2=0.9 b_on=1 b_pitch=12 b_level=-18 mix=0.55" },
};
inline constexpr int numPresets = static_cast<int> (sizeof (presets) / sizeof (presets[0]));
}
