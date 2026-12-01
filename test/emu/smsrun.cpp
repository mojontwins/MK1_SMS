// smsrun - headless Gearsystem runner for AGNES-SMS tests.
// usage: smsrun rom.sms frames ntsc|pal [out.vgm] [out.wav] [ramdump_addr ramdump_len]
// Records the PSG writes (VGM, via Gearsystem's VgmRecorder) and the audio (WAV),
// then hex-dumps a RAM range (addresses in $C000-$DFFF) after the last frame.
#include "gearsystem.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
bool g_mcp_stdio_mode = false;

static void wav_write(const char* fn, const std::vector<s16>& s) {
    FILE* f = fopen(fn, "wb"); if (!f) return;
    u32 n = s.size() * 2, sr = GS_AUDIO_SAMPLE_RATE, br = sr * 4;
    u16 ch = 2, ba = 4, bits = 16, fmt = 1; u32 v;
    fwrite("RIFF", 1, 4, f); v = 36 + n; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
    fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&n, 4, 1, f); fwrite(s.data(), 2, s.size(), f); fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 4) { fprintf(stderr, "usage: smsrun rom frames ntsc|pal [vgm] [wav] [addr len]\n"); return 1; }
    int frames = atoi(argv[2]);
    bool pal = !strcmp(argv[3], "pal");
    GearsystemCore core; core.Init();
    Cartridge::ForceConfiguration cfg;
    cfg.type = Cartridge::CartridgeSegaMapper; cfg.zone = Cartridge::CartridgeExportSMS;
    cfg.region = pal ? Cartridge::CartridgePAL : Cartridge::CartridgeNTSC; cfg.system = Cartridge::CartridgeSMS;
    if (!core.LoadROM(argv[1], &cfg)) { fprintf(stderr, "can't load rom\n"); return 1; }
    if (argc > 4 && strcmp(argv[4], "-")) {
        VgmMetadata md; md.game_name = "smsrun"; md.system_name = "SMS";
        core.GetAudio()->StartVgmRecording(argv[4], pal ? 3546893 : 3579545, pal, false, md);
    }
    std::vector<u8> fb(256 * 224 * 4); std::vector<s16> buf(GS_AUDIO_BUFFER_SIZE * 2), all;
    for (int i = 0; i < frames; i++) {
        int cnt = 0; core.RunToVBlank(fb.data(), buf.data(), &cnt);
        all.insert(all.end(), buf.begin(), buf.begin() + cnt);
    }
    if (argc > 4 && strcmp(argv[4], "-")) core.GetAudio()->StopVgmRecording();
    if (argc > 5 && strcmp(argv[5], "-")) wav_write(argv[5], all);
    if (argc > 7) {
        int a = strtol(argv[6], 0, 0), l = strtol(argv[7], 0, 0);
        for (int i = 0; i < l; i++) printf("%02x%s", core.GetMemory()->Retrieve(a + i), (i % 16 == 15) ? "\n" : " ");
        printf("\n");
    }
    return 0;
}
