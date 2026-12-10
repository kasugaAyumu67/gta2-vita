/*
 * Phase 2 stand-in for winrecomp's audio (runtime/src/audio/wr_audio.c, SDL audio). The game runs silently until
 * phase 3, which plays the voices through sceAudioOut. Every function keeps the real signature. MIT, see CREDITS.md.
 */
#include "audio/wr_audio.h"
#include <stdint.h>

int wr_audio_init(void) { return 0; }   /* 0 = no device: the game carries on silently */
void wr_audio_master(float vol) { (void)vol; }
void wr_audio_music(wr_music_fn fn) { (void)fn; }
void wr_audio_music_volume(float vol) { (void)vol; }
void wr_audio_pause(int paused) { (void)paused; }
void wr_audio_shutdown(void) {}

int wr_voice_new(void) { return -1; }
void wr_voice_end(int v) { (void)v; }
void wr_voice_free(int v) { (void)v; }
uint32_t wr_voice_get_rate(int v) { (void)v; return 0; }
void wr_voice_loop(int v, int count, uint32_t start, uint32_t end) { (void)v; (void)count; (void)start; (void)end; }
uint32_t wr_voice_ms(int v, uint32_t *total) { (void)v; if (total) *total = 0; return 0; }
void wr_voice_pan(int v, float pan) { (void)v; (void)pan; }
void wr_voice_pcm(int v, const void *data, uint32_t bytes, int bits, int channels, uint32_t rate)
{
    (void)v; (void)data; (void)bytes; (void)bits; (void)channels; (void)rate;
}
void wr_voice_play(int v) { (void)v; }
void wr_voice_queue(int v, const void *data, uint32_t bytes) { (void)v; (void)data; (void)bytes; }
void wr_voice_rate(int v, uint32_t rate) { (void)v; (void)rate; }
void wr_voice_seek_ms(int v, uint32_t ms) { (void)v; (void)ms; }
int wr_voice_status(int v) { (void)v; return 0; }
void wr_voice_stop(int v) { (void)v; }
int wr_voice_stream(int v, const char *host_path) { (void)v; (void)host_path; return 0; }
uint32_t wr_voice_switches(int v) { (void)v; return 0; }
void wr_voice_volume(int v, float vol) { (void)v; (void)vol; }
