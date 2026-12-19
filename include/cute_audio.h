/*
	Cute Framework
	Copyright (C) 2024 Randy Gaul https://randygaul.github.io/

	This software is dual-licensed with zlib or Unlicense, check LICENSE.txt for more info
*/

#ifndef CF_AUDIO_H
#define CF_AUDIO_H

#include "cute_defines.h"
#include "cute_multithreading.h"
#include "cute_result.h"

//--------------------------------------------------------------------------------------------------
// C API

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * @struct   CF_Sound
 * @category audio
 * @brief    An opaque pointer representing a sound created by `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
typedef struct CF_Sound { uint64_t id; } CF_Sound;
// @end

/**
 * @struct   CF_Audio
 * @category audio
 * @brief    An opaque pointer representing raw audio samples loaded as a resource.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy cf_music_play cf_music_switch_to cf_music_crossfade cf_play_sound
 */
typedef struct CF_Audio { uint64_t id; } CF_Audio;
// @end

/**
 * @function cf_audio_load_ogg
 * @category audio
 * @brief    Loads a .ogg audio file.
 * @param    path         The virtual path to a .ogg file. See [Virtual File System](https://randygaul.github.io/cute_framework/topics/virtual_file_system).
 * @return   Returns a pointer to `CF_Audio`. Free it up with `cf_audio_destroy` when done.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy
 */
CF_API CF_Audio CF_CALL cf_audio_load_ogg(const char* path);

/**
 * @function cf_audio_load_wav
 * @category audio
 * @brief    Loads a .wav audio file.
 * @param    path         The virtual path to a .wav file. See [Virtual File System](https://randygaul.github.io/cute_framework/topics/virtual_file_system).
 * @return   Returns a pointer to `CF_Audio`. Free it up with `cf_audio_destroy` when done.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy
 */
CF_API CF_Audio CF_CALL cf_audio_load_wav(const char* path);

/**
 * @function cf_audio_load_ogg_from_memory
 * @category audio
 * @brief    Loads a .ogg audio file from memory.
 * @param    memory       A buffer containing the bytes of a .ogg file.
 * @param    byte_count   The number of bytes in `memory`.
 * @return   Returns a pointer to `CF_Audio`. Free it up with `cf_audio_destroy` when done.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy
 */
CF_API CF_Audio CF_CALL cf_audio_load_ogg_from_memory(void* memory, int byte_count);

/**
 * @function cf_audio_load_wav_from_memory
 * @category audio
 * @brief    Loads a .wav audio file from memory.
 * @param    memory       A buffer containing the bytes of a .wav file.
 * @param    byte_count   The number of bytes in `memory`.
 * @return   Returns a pointer to `CF_Audio`. Free it up with `cf_audio_destroy` when done.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy
 */
CF_API CF_Audio CF_CALL cf_audio_load_wav_from_memory(void* memory, int byte_count);

/**
 * @function cf_audio_destroy
 * @category audio
 * @brief    Frees all resources used by a `CF_Audio`.
 * @param    audio        A pointer to the `CF_Audio`.
 * @related  CF_Audio cf_audio_load_ogg cf_audio_load_ogg_from_memory cf_audio_load_wav cf_audio_load_wav_from_memory cf_audio_destroy
 */
CF_API void CF_CALL cf_audio_destroy(CF_Audio audio);

/**
 * @function cf_audio_sample_rate
 * @category audio
 * @brief    Returns the sample rate for a loaded audio resource.
 * @related  CF_Audio cf_audio_sample_rate cf_audio_sample_count cf_audio_channel_count
 */
CF_API int CF_CALL cf_audio_sample_rate(CF_Audio audio);

/**
 * @function cf_audio_sample_count
 * @category audio
 * @brief    Returns the sample count for a loaded audio resource.
 * @related  CF_Audio cf_audio_sample_rate cf_audio_sample_count cf_audio_channel_count
 */
CF_API int CF_CALL cf_audio_sample_count(CF_Audio audio);

/**
 * @function cf_audio_channel_count
 * @category audio
 * @brief    Returns the channel count for a loaded audio resource.
 * @related  CF_Audio cf_audio_sample_rate cf_audio_sample_count cf_audio_channel_count
 */
CF_API int CF_CALL cf_audio_channel_count(CF_Audio audio);

// -------------------------------------------------------------------------------------------------
// Global controls.

/**
 * @function cf_audio_set_pan
 * @category audio
 * @brief    Sets the global stereo pan for all audio.
 * @param    pan          0.5f means perfect balance for left/right speakers. 0.0f means only left speaker, 1.0f means only right speaker.
 * @remarks  This is a balance control: at 0.5f both speakers play at full volume, and panning to one side only lowers
 *           the other speaker.
 * @related  cf_audio_set_pan cf_audio_set_global_volume cf_audio_set_sound_volume cf_audio_set_pause cf_sound_set_pan cf_sound_get_pan
 */
CF_API void CF_CALL cf_audio_set_pan(float pan);

/**
 * @function cf_audio_set_global_volume
 * @category audio
 * @brief    Sets the global volume for all audio.
 * @param    volume       A value from 0.0f to 1.0f, where 0.0f means no volume, and 1.0f means full volume.
 * @related  cf_audio_set_pan cf_audio_set_global_volume cf_audio_set_sound_volume cf_audio_set_pause
 */
CF_API void CF_CALL cf_audio_set_global_volume(float volume);

/**
 * @function cf_audio_set_sound_volume
 * @category audio
 * @brief    Sets the volume for all sound effects.
 * @param    volume       A value from 0.0f to 1.0f, where 0.0f means no volume, and 1.0f means full volume.
 * @remarks  Sounds come from `cf_play_sound`, as opposed to music coming from `cf_music_play`.
 * @related  cf_audio_set_pan cf_audio_set_global_volume cf_audio_set_sound_volume cf_audio_set_pause cf_play_sound
 */
CF_API void CF_CALL cf_audio_set_sound_volume(float volume);

/**
 * @function cf_audio_set_pause
 * @category audio
 * @brief    Pauses all audio.
 * @param    true_for_paused  True to pause all audio, false to unpause.
 * @related  cf_audio_set_pan cf_audio_set_global_volume cf_audio_set_sound_volume cf_audio_set_pause
 */
CF_API void CF_CALL cf_audio_set_pause(bool true_for_paused);

// -------------------------------------------------------------------------------------------------
// Music API.

/**
 * @function cf_music_play
 * @category audio
 * @brief    Plays audio as music.
 * @param    audio_source   A `CF_Audio` containing your music.
 * @param    fade_in_time   A number of seconds to fade the music in. Can be 0.0f to instantly play your music.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_play(CF_Audio audio_source, float fade_in_time);

/**
 * @function cf_music_stop
 * @category audio
 * @brief    Stop the music currently playing.
 * @param    fade_out_time  A number of seconds to fade the music out. Can be 0.0f to instantly stop your music.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_stop(float fade_out_time);

/**
 * @function cf_music_set_volume
 * @category audio
 * @brief    Set the volume for music.
 * @param    volume         A value from 0.0f to 1.0f, where 0.0f means no volume, and 1.0f means full volume.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_set_volume(float volume);

/**
 * @function cf_music_set_loop
 * @category audio
 * @brief    Turns on or off music looping.
 * @param    true_to_loop   True to loop the music.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_set_loop(bool true_to_loop);

/**
 * @function cf_music_set_pitch
 * @category audio
 * @brief    Sets the pitch for the music.
 * @param    pitch    The pitch to set, default to 1.0f.
 * @remarks  This is a playback speed multiplier, meaning negative numbers will play the music backwards,
 *           while positive numbers play forwards.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_set_pitch(float pitch);

/**
 * @function cf_music_pause
 * @category audio
 * @brief    Pauses the music.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_pause(void);

/**
 * @function cf_music_resume
 * @category audio
 * @brief    Resumes the music if the music was paused.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_resume(void);

/**
 * @function cf_music_switch_to
 * @category audio
 * @brief    Switches from the currently playing music to another track.
 * @param    fade_out_time  A number of seconds to fade the currently playing track out. Can be 0.0f to instantly stop your music.
 * @param    fade_in_time   A number of seconds to fade the next track in. Can be 0.0f to instantly play your music.
 * @remarks  The currently playing track is faded out, then the second track is faded in.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_switch_to(CF_Audio audio_source, float fade_out_time, float fade_in_time);

/**
 * @function cf_music_crossfade
 * @category audio
 * @brief    Crossfades the currently playing track out with the next track in.
 * @param    cross_fade_time  A number of seconds to crossfade to the next track. Can be 0.0f to instantly switch to the next track.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API void CF_CALL cf_music_crossfade(CF_Audio audio_source, float cross_fade_time);

/**
 * @function cf_music_get_time
 * @category audio
 * @brief    Returns the current playback time of the music in seconds.
 * @remarks  This can be useful to sync a dynamic audio system that can turn on/off different instruments or sounds.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API double CF_CALL cf_music_get_time(void);

/**
 * @function cf_music_set_time
 * @category audio
 * @brief    Seeks to a specific time in the currently playing music.
 * @param    time_in_seconds   The playback position to seek to, in seconds.
 * @remarks  This can be useful to sync a dynamic audio system that can turn on/off different instruments or sounds.
 * @related  cf_music_play cf_music_stop cf_music_set_volume cf_music_set_loop cf_music_pause cf_music_resume cf_music_switch_to cf_music_crossfade cf_music_get_time cf_music_set_time cf_music_set_pitch
 */
CF_API CF_Result CF_CALL cf_music_set_time(double time_in_seconds);

/**
 * @function cf_music_set_on_finish_callback
 * @category audio
 * @brief    Sets the callback for notifications of when the current song finishes playing.
 * @param    on_finished      Called whenever the current song finishes.
 * @param    udata            An optional pointer handed back to you within the `on_finished` callback.
 * @param    single_threaded  Set to true to queue up callbacks and invoke them on the main thread. Otherwise this callback is called from the mixing thread directly.
 * @related  CF_Audio cf_audio_sample_rate cf_audio_sample_count cf_audio_channel_count
 */
CF_API void CF_CALL cf_music_set_on_finish_callback(void (*on_finished)(void* udata), void* udata, bool single_threaded);

// -------------------------------------------------------------------------------------------------
// Sound API.

/**
 * @struct   CF_SoundParams
 * @category audio
 * @brief    Parameters for the function `cf_play_sound`.
 * @remarks  You can use default settings from the `cf_sound_params_defaults` function.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
typedef struct CF_SoundParams
{
	/* @member Default: false. True to start the sound in a paused state. False to start immediately playing the sound. */
	bool paused;

	/* @member Default: false. True to loop the sound. */
	bool looped;

	/* @member Default: 0.5f. A volume control from 0.0f to 1.0f. 0.0f meaning silent, 1.0f meaning max volume. */
	float volume;

	/* @member Default: 0.5f. A stereo pan control from 0.0f to 1.0f. 0.0f means left-speaker, 1.0f means right speaker, 0.5f means equal both. Can be updated while playing with `cf_sound_set_pan`. */
	float pan;

	/* @member Default: 1.0f. Lower numbers lower the pitch and increase playback speed. Higher numbers increase the pitch and reduce playback speed. */
	float pitch;

	/* @member Default: 0.0. The starting time in seconds to begin playback from. */
	double start_time;
} CF_SoundParams;
// @end

/**
 * @function cf_sound_params_defaults
 * @category audio
 * @brief    Returns a `CF_SoundParams` filled with default state, to use with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_INLINE CF_SoundParams CF_CALL cf_sound_params_defaults(void)
{
	CF_SoundParams params;
	params.paused = false;
	params.looped = false;
	params.volume = 1.0f;
	params.pan = 0.5f;
	params.pitch = 1.0f;
	params.start_time = 0.0;
	return params;
}

/**
 * @function cf_play_sound
 * @category audio
 * @brief    Plays a sound.
 * @param    audio_source   The `CF_Audio` samples for the sound to play.
 * @param    params         `CF_SoundParams` on how to play the sound. You can use default values by calling `cf_sound_params_defaults`.
 * @return   Returns a playing sound `CF_Sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API CF_Sound CF_CALL cf_play_sound(CF_Audio audio_source, CF_SoundParams params);

/**
 * @function cf_sound_set_on_finish_callback
 * @category audio
 * @brief    Sets the callback for notifications of when a sound finishes playing, excluding music.
 * @param    on_finished      Called whenever a `CF_Sound` finishes playing, excluding music.
 * @param    udata            An optional pointer handed back to you within the `on_finished` callback.
 * @param    single_threaded  Set to true to queue up callbacks and invoke them on the main thread. Otherwise this callback is called from the mixing thread directly.
 * @related  CF_Audio cf_audio_sample_rate cf_audio_sample_count cf_audio_channel_count
 */
CF_API void CF_CALL cf_sound_set_on_finish_callback(void (*on_finished)(CF_Sound snd, void* udata), void* udata, bool single_threaded);

/**
 * @function cf_sound_is_active
 * @category audio
 * @brief    Returns whether or not a sound is active.
 * @param    sound          The sound.
 * @return   Returns true if the sound is active, or false if it finished playing (and was not looped).
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API bool CF_CALL cf_sound_is_active(CF_Sound sound);

/**
 * @function cf_sound_get_is_paused
 * @category audio
 * @brief    Returns whether or not a sound is paused.
 * @param    sound          The sound.
 * @remarks  You can set a sound to paused with `cf_sound_set_is_paused`, or upon creation with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API bool CF_CALL cf_sound_get_is_paused(CF_Sound sound);

/**
 * @function cf_sound_get_is_looped
 * @category audio
 * @brief    Returns whether or not a sound is looped.
 * @param    sound          The sound.
 * @remarks  You can set a sound to looped with `cf_sound_set_is_looped`, or upon creation with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API bool CF_CALL cf_sound_get_is_looped(CF_Sound sound);

/**
 * @function cf_sound_get_volume
 * @category audio
 * @brief    Returns the volume of the sound.
 * @param    sound          The sound.
 * @remarks  You can set a sound volume with `cf_sound_set_volume`, or upon creation with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API float CF_CALL cf_sound_get_volume(CF_Sound sound);

/**
 * @function cf_sound_get_pan
 * @category audio
 * @brief    Returns the stereo pan of the sound.
 * @param    sound          The sound.
 * @return   A value from 0.0f to 1.0f. 0.0f means left speaker, 1.0f means right speaker, 0.5f means equal both.
 * @remarks  You can set a sound pan with `cf_sound_set_pan`, or upon creation with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API float CF_CALL cf_sound_get_pan(CF_Sound sound);

/**
 * @function cf_sound_get_pitch
 * @category audio
 * @brief    Returns the pitch of the sound.
 * @param    sound          The sound.
 * @remarks  You can set a sound pitch with `cf_sound_set_pitch`, or upon creation with `cf_play_sound`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch cf_sound_get_pitch
 */
CF_API float CF_CALL cf_sound_get_pitch(CF_Sound sound);

/**
 * @function cf_sound_get_time
 * @category audio
 * @brief    Returns the current playback time of the sound in seconds.
 * @param    sound          The sound.
 * @remarks  You can set a sound's playback time with `cf_sound_set_time`. This can be useful to sync a dynamic audio system that
 *           can turn on/off different instruments or sounds.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API double CF_CALL cf_sound_get_time(CF_Sound sound);

/**
 * @function cf_sound_set_is_paused
 * @category audio
 * @brief    Sets the paused state for the sound.
 * @param    sound            The sound.
 * @param    true_for_paused  The pause state to set.
 * @remarks  You can get a sound's paused state with `cf_sound_get_is_paused`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_set_is_paused(CF_Sound sound, bool true_for_paused);

/**
 * @function cf_sound_set_is_looped
 * @category audio
 * @brief    Sets the looped state for the sound.
 * @param    sound            The sound.
 * @param    true_for_looped  The loop state to set.
 * @remarks  You can get a sound's looped state with `cf_sound_get_is_looped`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_set_is_looped(CF_Sound sound, bool true_for_looped);

/**
 * @function cf_sound_set_volume
 * @category audio
 * @brief    Sets the volume for the sound.
 * @param    sound      The sound.
 * @param    volume     A value from 0.0f to 1.0f. 0.0f meaning silent, 1.0f meaning max volume.
 * @remarks  You can get a sound's volume with `cf_sound_get_volume`.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_set_volume(CF_Sound sound, float volume);

/**
 * @function cf_sound_set_pan
 * @category audio
 * @brief    Sets the stereo pan for the sound.
 * @param    sound  The sound.
 * @param    pan    A value from 0.0f to 1.0f. 0.0f means left speaker, 1.0f means right speaker, 0.5f means equal both.
 * @remarks  You can get a sound's pan with `cf_sound_get_pan`. Use this to move a playing sound across the stereo field,
 *           for example when an object moves from left to right on screen.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_set_pan(CF_Sound sound, float pan);

/**
 * @function cf_sound_set_pitch
 * @category audio
 * @brief    Sets pitch for the sound.
 * @remarks  Defaults to 1.0f.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_set_pitch(CF_Sound sound, float pitch);

/**
 * @function cf_sound_set_time
 * @category audio
 * @brief    Seeks to a specific time in the sound.
 * @param    sound            The sound.
 * @param    time_in_seconds  The playback position to seek to, in seconds.
 * @remarks  You can get a sound's playback time with `cf_sound_get_time`. This can be useful to sync a dynamic audio system that
 *           can turn on/off different instruments or sounds.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API CF_Result CF_CALL cf_sound_set_time(CF_Sound sound, double time_in_seconds);

/**
 * @function cf_sound_stop
 * @category audio
 * @brief    Stops the sound instance so it no longer plays.
 * @related  CF_SoundParams CF_Sound cf_sound_params_defaults cf_play_sound cf_sound_is_active cf_sound_get_is_paused cf_sound_get_is_looped cf_sound_get_volume cf_sound_get_pan cf_sound_get_time cf_sound_set_time cf_sound_set_is_paused cf_sound_set_is_looped cf_sound_set_volume cf_sound_set_pan cf_sound_stop cf_sound_set_pitch
 */
CF_API void CF_CALL cf_sound_stop(CF_Sound sound);

#ifdef __cplusplus
}
#endif // __cplusplus

//--------------------------------------------------------------------------------------------------
// C++ API

#ifdef CF_CPP

namespace Cute
{

CF_INLINE CF_Audio audio_load_ogg(const char* path) { return cf_audio_load_ogg(path); }
CF_INLINE CF_Audio audio_load_wav(const char* path) { return cf_audio_load_wav(path); }
CF_INLINE CF_Audio audio_load_ogg_from_memory(void* memory, int byte_count) { return cf_audio_load_ogg_from_memory(memory, byte_count); }
CF_INLINE CF_Audio audio_load_wav_from_memory(void* memory, int byte_count) { return cf_audio_load_wav_from_memory(memory, byte_count); }
CF_INLINE void audio_destroy(CF_Audio audio) { cf_audio_destroy(audio); }
CF_INLINE int audio_sample_rate(CF_Audio audio) { return cf_audio_sample_rate(audio); }
CF_INLINE int audio_sample_count(CF_Audio audio) { return cf_audio_sample_count(audio); }
CF_INLINE int audio_channel_count(CF_Audio audio) { return cf_audio_channel_count(audio); }

// -------------------------------------------------------------------------------------------------

CF_INLINE void audio_set_pan(float pan) { cf_audio_set_pan(pan); }
CF_INLINE void audio_set_global_volume(float volume) { cf_audio_set_global_volume(volume); }
CF_INLINE void audio_set_sound_volume(float volume) { cf_audio_set_sound_volume(volume); }
CF_INLINE void audio_set_pause(bool true_for_paused) { cf_audio_set_pause(true_for_paused); }

// -------------------------------------------------------------------------------------------------

CF_INLINE void music_play(CF_Audio audio_source, float fade_in_time = 0) { cf_music_play(audio_source, fade_in_time); }
CF_INLINE void music_stop(float fade_out_time = 0) { cf_music_stop(fade_out_time); }
CF_INLINE void play_music(CF_Audio audio_source, float fade_in_time = 0) { cf_music_play(audio_source, fade_in_time); }
CF_INLINE void stop_music(float fade_out_time = 0) { cf_music_stop(fade_out_time); }
CF_INLINE void music_set_volume(float volume) { cf_music_set_volume(volume); }
CF_INLINE void music_set_loop(bool true_to_loop) { cf_music_set_loop(true_to_loop); }
CF_INLINE void music_set_pitch(float pitch = 1.0f) { cf_music_set_pitch(pitch); }
CF_INLINE void music_pause() { cf_music_pause(); }
CF_INLINE void music_resume() { cf_music_resume(); }
CF_INLINE void music_switch_to(CF_Audio audio_source, float fade_out_time = 0, float fade_in_time = 0) { cf_music_switch_to(audio_source, fade_out_time, fade_in_time); }
CF_INLINE void music_crossfade(CF_Audio audio_source, float cross_fade_time = 0) { cf_music_crossfade(audio_source, cross_fade_time); }
CF_INLINE CF_Result music_set_time(double time_in_seconds) { return cf_music_set_time(time_in_seconds); }
CF_INLINE double music_get_time() { return cf_music_get_time(); }

// -------------------------------------------------------------------------------------------------

CF_INLINE CF_Sound sound_play(CF_Audio audio_source, CF_SoundParams params = cf_sound_params_defaults()) { return cf_play_sound(audio_source, params); }
CF_INLINE CF_Sound play_sound(CF_Audio audio_source, CF_SoundParams params = cf_sound_params_defaults()) { return cf_play_sound(audio_source, params); }

CF_INLINE bool sound_is_active(CF_Sound sound) { return cf_sound_is_active(sound); }
CF_INLINE bool sound_get_is_paused(CF_Sound sound) { return cf_sound_get_is_paused(sound); }
CF_INLINE bool sound_get_is_looped(CF_Sound sound) { return cf_sound_get_is_looped(sound); }
CF_INLINE float sound_get_volume(CF_Sound sound) { return cf_sound_get_volume(sound); }
CF_INLINE float sound_get_pan(CF_Sound sound) { return cf_sound_get_pan(sound); }
CF_INLINE float sound_get_pitch(CF_Sound sound) { return cf_sound_get_pitch(sound); }
CF_INLINE double sound_get_time(CF_Sound sound) { return cf_sound_get_time(sound); }
CF_INLINE void sound_set_is_paused(CF_Sound sound, bool true_for_paused) { cf_sound_set_is_paused(sound, true_for_paused); }
CF_INLINE void sound_set_is_looped(CF_Sound sound, bool true_for_looped) { cf_sound_set_is_looped(sound, true_for_looped); }
CF_INLINE void sound_set_volume(CF_Sound sound, float volume) { cf_sound_set_volume(sound, volume); }
CF_INLINE void sound_set_pan(CF_Sound sound, float pan) { cf_sound_set_pan(sound, pan); }
CF_INLINE void sound_set_pitch(CF_Sound sound, float pitch = 1.0f) { cf_sound_set_pitch(sound, pitch); }
CF_INLINE CF_Result sound_set_time(CF_Sound sound, double time_in_seconds) { return cf_sound_set_time(sound, time_in_seconds); }
CF_INLINE void sound_stop(CF_Sound sound) { cf_sound_stop(sound); }

CF_INLINE void music_set_on_finish_callback(void (*on_finished)(void* udata), void* udata = NULL, bool single_threaded = true) { cf_music_set_on_finish_callback(on_finished, udata, single_threaded); }
CF_INLINE void sound_set_on_finish_callback(void (*on_finished)(CF_Sound snd, void* udata), void* udata = NULL, bool single_threaded = true) { cf_sound_set_on_finish_callback(on_finished, udata, single_threaded); }

}

#endif // CF_CPP

#endif // CF_AUDIO_H
