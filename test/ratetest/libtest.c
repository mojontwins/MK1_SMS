#include <sms.h>
#include <interrupt.h>
#include "../../neslib_sms/include/snd_psglib.h"
void __FASTCALL__ music_play(unsigned char id);
void __CALLEE__ sfx_play(unsigned char id, unsigned char channel);
unsigned int vblanks;
void isr(void) { snd_frame(); ++vblanks; }
void main(void) {
    snd_init();
    music_play(0);
    add_raster_int(isr);
    set_vdp_reg(VDP_REG_FLAGS1, VDP_REG_FLAGS1_BIT7 | VDP_REG_FLAGS1_SCREEN | VDP_REG_FLAGS1_VINT);
    while (1) { if (vblanks == 120) sfx_play(1, 2); }
}
