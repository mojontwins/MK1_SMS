/* rate test: plays tune A (music) and loops; fires an SFX every 2 s. */
#include <sms.h>
#include <interrupt.h>
#include "../../neslib_sms/include/snd_psglib.h"

extern unsigned char tune[];
extern unsigned char sfx[];

unsigned int vblanks;
unsigned char done_flag;

void isr(void) {
    snd_frame();
    ++vblanks;
}

void main(void) {
    snd_init();
    snd_music_start(2, tune);
    add_raster_int(isr);
    set_vdp_reg(VDP_REG_FLAGS1, VDP_REG_FLAGS1_BIT7 | VDP_REG_FLAGS1_SCREEN | VDP_REG_FLAGS1_VINT);
    while (1) {
#ifndef NO_SFX
        if (vblanks == 120) { snd_sfx_start(2, sfx, SFX_CHANNELS2AND3); }
#endif
        done_flag = 0xA5;
    }
}
