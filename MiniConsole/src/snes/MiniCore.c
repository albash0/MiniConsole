#if defined(MINICONSOLE_TFT114) && !defined(MINICONSOLE_LEGACY_DOOM)
#include "MiniAlloc.h"
#include "snes9x.h"
#include "memmap.h"
#include "apu.h"
#include "display.h"
#include "gfx.h"
#include "cpuexec.h"
#include "soundux.h"

enum { PitchPixels = 512, Lines = SNES_HEIGHT_EXTENDED + 2, Pixels = PitchPixels * Lines };
static uint8_t *video;
static uint16_t joypad;
static bool soundReady;
void MiniSnesMappedROM(const uint8_t *rom, size_t length);
void MiniSnesFreeSound(void);

bool S9xInitDisplay(void) {
    // Keep the main/sub buffers adjacent, as the renderer uses their delta.
    video = calloc(Pixels, 6);
    if (!video) return false;
    GFX.Pitch = PitchPixels * 2;
    GFX.Screen = video;
    GFX.SubScreen = video + Pixels * 2;
    GFX.ZBuffer = video + Pixels * 4;
    GFX.SubZBuffer = video + Pixels * 5;
    return true;
}
void S9xDeinitDisplay(void) { free(video); video = NULL; }
uint32_t S9xReadJoypad(int32_t port) { return port ? 0 : 0x80000000 | joypad; }
bool S9xReadMousePosition(int32_t which, int32_t *x, int32_t *y, uint32_t *buttons) { return false; }
bool S9xReadSuperScopePosition(int32_t *x, int32_t *y, uint32_t *buttons) { return false; }
bool JustifierOffscreen(void) { return true; }
void JustifierButtons(uint32_t *justifiers) {}

void miniSnesStop(void) {
    S9xDeinitGFX();
    if (soundReady) MiniSnesFreeSound();
    soundReady = false;
    S9xDeinitAPU();
    S9xDeinitMemory();
    S9xDeinitDisplay();
    MiniSnesMappedROM(NULL, 0);
}

bool miniSnesStart(const uint8_t *rom, size_t bytes, bool hirom) {
    memset(&Settings, 0, sizeof(Settings));
    joypad = 0;
    MiniSnesMappedROM(rom, bytes);
    Settings.CyclesPercentage = 100;
    Settings.H_Max = SNES_CYCLES_PER_SCANLINE;
    Settings.FrameTimePAL = 20000;
    Settings.FrameTimeNTSC = 16667;
    Settings.ControllerOption = SNES_JOYPAD;
    Settings.HBlankStart = (256 * Settings.H_Max) / SNES_HCOUNTER_MAX;
    Settings.SoundPlaybackRate = 22050;
    Settings.SoundInputRate = 22050;
    Settings.ForceHiROM = hirom;
    Settings.ForceLoROM = !hirom;
    Settings.ForceNotInterleaved = true;
    Settings.DisableSoundEcho = true;
    if (S9xInitDisplay() && S9xInitMemory() && S9xInitAPU() &&
        (soundReady = S9xInitSound(0, 0)) && S9xInitGFX() && LoadROM(NULL)) {
        S9xSetPlaybackRate(Settings.SoundPlaybackRate);
        return true;
    }
    miniSnesStop();
    return false;
}

uint32_t miniSnesPeriod(void) { return Settings.PAL ? 20000 : 16667; }
const uint16_t *miniSnesFrame(uint16_t keys, bool render, int *width, int *height) {
    joypad = keys;
    IPPU.RenderThisFrame = render;
    S9xMainLoop();
    *width = IPPU.RenderedScreenWidth;
    *height = IPPU.RenderedScreenHeight;
    return (const uint16_t *)GFX.Screen;
}

#endif
