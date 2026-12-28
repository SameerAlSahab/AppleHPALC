// hp-mute-led: mirror macOS mute state to the HP mute LEDs on CX8200 (HP 103C:827D).
// Speaker mute LED = codec GPIO0 (HP INF: EnableGPIO0MuteSignal; Linux: mask 0x01).
// Mic mute LED = codec GPIO1 (Linux mask 0x02; unverified on this model).
// Needs AppleALC.kext with boot-arg alcverbs=1.
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define CX8200_ID 0x14F12008
#define AFG 0x01

static io_connect_t conn = IO_OBJECT_NULL;

static int openCodec(void) {
    if (conn) return 1;
    io_iterator_t it;
    if (IOServiceGetMatchingServices(0, IOServiceMatching("ALCUserClientProvider"), &it) != KERN_SUCCESS) return 0;
    io_service_t s;
    while ((s = IOIteratorNext(it))) {
        // HDMI codecs match too, so pick the Conexant one by vendor ID.
        CFTypeRef v = IORegistryEntrySearchCFProperty(s, kIOServicePlane, CFSTR("IOHDACodecVendorID"),
            kCFAllocatorDefault, kIORegistryIterateRecursively | kIORegistryIterateParents);
        uint32_t id = 0;
        if (v) {
            if (CFGetTypeID(v) == CFNumberGetTypeID()) CFNumberGetValue((CFNumberRef)v, kCFNumberSInt32Type, &id);
            CFRelease(v);
        }
        if (id == CX8200_ID && !conn && IOServiceOpen(s, mach_task_self(), 0, &conn) != KERN_SUCCESS) conn = IO_OBJECT_NULL;
        IOObjectRelease(s);
    }
    IOObjectRelease(it);
    return conn != IO_OBJECT_NULL;
}

static int verb(uint16_t nid, uint16_t v, uint16_t param, uint32_t *out) {
    if (!openCodec()) return 0;
    uint64_t in[3] = { nid, v, param }, res = 0;
    uint32_t n = 1;
    if (IOConnectCallScalarMethod(conn, 0, in, 3, &res, &n) != KERN_SUCCESS) {
        IOServiceClose(conn);
        conn = IO_OBJECT_NULL;
        return 0;
    }
    if (out) *out = (uint32_t)res;
    return 1;
}

// Read-modify-write so other GPIO bits are left as they were.
static int setBits(uint16_t getv, uint16_t setv, uint8_t mask, uint8_t val) {
    uint32_t cur = 0;
    if (!verb(AFG, getv, 0, &cur)) return 0;
    return verb(AFG, setv, (uint16_t)(((cur & 0xFF) & ~mask) | (val & mask)), NULL);
}

static int writeLeds(uint8_t val) {
    return setBits(0xF16, 0x716, 0x03, 0x03)      // GPIO enable
        && setBits(0xF17, 0x717, 0x03, 0x03)      // direction: output
        && setBits(0xF15, 0x715, 0x03, val);      // data
}

static int isMuted(AudioObjectPropertySelector which, AudioObjectPropertyScope scope) {
    AudioObjectPropertyAddress a = { which, kAudioObjectPropertyScopeGlobal, 0 };
    AudioDeviceID dev = 0;
    UInt32 size = sizeof(dev), mute = 0;
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, 0, NULL, &size, &dev) != noErr || !dev) return 0;
    a.mSelector = kAudioDevicePropertyMute;
    a.mScope = scope;
    size = sizeof(mute);
    if (AudioObjectGetPropertyData(dev, &a, 0, NULL, &size, &mute) != noErr) return 0;
    return mute != 0;
}

// Speaker amp settings HP's Windows preset sends for 827D (PASettings.ini). Opt-in only.
static int hpAmp(void) {
    static const uint32_t cmd[] = { 0x01C3A00B, 0x01C64F01, 0x01B30504, 0x01C6A20C, 0x01C6A20F };
    for (size_t i = 0; i < sizeof(cmd) / sizeof(cmd[0]); i++)
        if (!verb((cmd[i] >> 20) & 0xFF, (cmd[i] >> 16) & 0xF, cmd[i] & 0xFFFF, NULL)) return 0;
    return 1;
}

int main(int argc, char **argv) {
    int invert = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--invert")) invert = 1;
        else if (!strcmp(argv[i], "--test") && i + 1 < argc) {
            int ok = writeLeds((uint8_t)strtoul(argv[i + 1], NULL, 0));
            puts(ok ? "sent" : "failed: check alcverbs=1 and AppleALC");
            return !ok;
        } else if (!strcmp(argv[i], "--hp-amp")) {
            int ok = hpAmp();
            puts(ok ? "HP amp verbs sent" : "failed: check alcverbs=1 and AppleALC");
            return !ok;
        } else {
            fprintf(stderr, "usage: %s [--invert] [--test 0..3] [--hp-amp]\n", argv[0]);
            return 2;
        }
    }
    int last = -1;
    time_t prev = time(NULL), written = 0;
    for (;;) {
        int val = isMuted(kAudioHardwarePropertyDefaultOutputDevice, kAudioDevicePropertyScopeOutput)
                | isMuted(kAudioHardwarePropertyDefaultInputDevice, kAudioDevicePropertyScopeInput) << 1;
        if (invert) val ^= 3;
        time_t now = time(NULL);
        // Rewrite on change, after sleep (time jump) and every 10 s in case the codec was reset.
        if (val != last || now - prev > 2 || now - written >= 10) {
            if (writeLeds((uint8_t)val)) { last = val; written = now; }
            else last = -1;
        }
        prev = now;
        usleep(last < 0 ? 1000000 : 250000);
    }
}
