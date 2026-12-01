/* snd_psglib.h - neslib_sms PSGlib adapter (PSGlib + PAL/NTSC rate compensation).
   Data: PSGlib streams with a 1-byte rate header (tools/vgm2psg default). */
#ifndef SND_PSGLIB_H
#define SND_PSGLIB_H

#ifndef SFX_CHANNEL2
#define SFX_CHANNEL2       0x01
#define SFX_CHANNEL3       0x02
#define SFX_CHANNELS2AND3  0x03
#endif

extern unsigned char snd_display_hz;   /* 50 or 60, measured by snd_init()   */
extern unsigned char snd_music_hz;     /* rate of the current tune (50/60)    */
extern unsigned char snd_sfx_hz;
extern unsigned int  snd_music_frames; /* tune frames played since start      */

void snd_init(void);
void snd_frame(void);                  /* once per vblank                     */
void __CALLEE__ snd_music_start(unsigned char bank, const void *data);
void snd_music_stop(void);
void __FASTCALL__ snd_music_pause(unsigned char paused);
void __CALLEE__ snd_sfx_start(unsigned char bank, const void *data, unsigned char chans);
void snd_sfx_stop(void);

#endif
