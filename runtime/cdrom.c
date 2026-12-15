/* CD-ROM controller emulation backed by a 2352-byte/sector BIN image. */
#include "hw.h"
#include <stdlib.h>
#include <stdarg.h>

/* The disc: one or more image files laid end to end (a .cue may name one file per track), and its track list,
   from the .cue or from a CloneCD .ccd beside the image (cd_load_toc). Without either, the disc is one data track. */
typedef struct { FILE *f; u32 start, n; } Seg;
static Seg segs[100]; static int nsegs;
static u32 bin_sectors;           /* the whole disc, every file */
typedef struct { u32 idx0, idx1; int audio; } Track;
static Track tracks[99]; static int ntracks;   /* tracks[0] is track 1; idx0 = start of the pregap, idx1 = INDEX 01 */
static int playing, play_track;   /* CD audio (Play): the track it is in */
static u8 audio_sector[2352];     /* audio has its own buffer: a data sector the game has not fetched yet stays in sector[] */

static u8 idx, ie = 0x1f, ifl;   /* BIOS leaves all CD IRQs enabled */
static u8 params[16]; static int nparams;
static u8 resp[16]; static int nresp, resp_pos;
static u8 mode, stat = 0x02, filt_file, filt_chan, muted;
static u32 setloc_lba, cur_lba; static int setloc_pending;
static int reading, read_xa;
static u8 sector[2352];
static u8 data[2352]; static int data_len, data_pos;
static u8 last_hdr[8];

typedef struct { u8 type; u8 n; u8 b[12]; u32 delay; } Resp;
static Resp q[8]; static int qn;
static u64 t_resp = ~0ull, t_read = ~0ull;

static u8 bcd(int v) { return (u8)(((v / 10) << 4) | (v % 10)); }
static int unbcd(u8 v) { return (v >> 4) * 10 + (v & 15); }

int cd_read_sector_raw(u32 lba, u8 *out) {
    const Seg *sg = NULL;
    for (int i = 0; i < nsegs; i++) if (lba >= segs[i].start && lba - segs[i].start < segs[i].n) { sg = &segs[i]; break; }
    if (!sg) { memset(out, 0, 2352); return 0; }
    /* a failed seek or a short read (an image cut short after it was opened, a drive error) gives zeros, never what
       the buffer held from the sector before */
    if (fseek(sg->f, (long)(lba - sg->start) * 2352, SEEK_SET) == 0 && fread(out, 1, 2352, sg->f) == 2352) return 1;
    static int said;   /* said once per run */
    if (!said) { said = 1; fprintf(stderr, "[cd] could not read sector %u of the disc image; it reads as zeros\n", (unsigned)lba); }
    memset(out, 0, 2352);
    return 0;
}

static void resched(void) {
    u64 t = t_resp < t_read ? t_resp : t_read;
    if (t == ~0ull) event_cancel(EV_CD); else event_at(EV_CD, t);
}

static void push(u8 type, u32 delay, int n, ...) {
    if (qn >= 8) return;
    Resp *r = &q[qn++];
    r->type = type; r->n = (u8)n; r->delay = delay;
    va_list ap; va_start(ap, n);
    for (int i = 0; i < n; i++) r->b[i] = (u8)va_arg(ap, int);
    va_end(ap);
    if (qn == 1 && ifl == 0) { t_resp = cpu.cycles + delay; resched(); }
}

static void deliver(void) {
    if (g_log_bios) fprintf(stderr, "[cd] deliver INT%d (ie=%x)\n", q[0].type, ie);
    Resp r = q[0];
    memmove(q, q + 1, sizeof(Resp) * (size_t)(--qn));
    ifl = r.type;
    memcpy(resp, r.b, r.n); nresp = r.n; resp_pos = 0;
    if (ifl & ie & 0x1f) irq_raise(IRQ_CDROM);
}

static u32 sector_period(void) { return (mode & 0x80) ? CLOCK_HZ / 150 : CLOCK_HZ / 75; }

/* ---- XA ADPCM ---------------------------------------------------------- */
static s32 xa_old[2], xa_older[2];
static const s32 K0[4] = { 0, 60, 115, 98 }, K1[4] = { 0, 0, -52, -55 };
static double xa_phase;
static s16 xa_last[2];

static void xa_decode(const u8 *raw) {
    u8 coding = raw[19];
    int stereo = (coding & 3) == 1, rate = ((coding >> 2) & 3) ? 18900 : 37800, bits8 = ((coding >> 4) & 3) == 1;
    static s16 pcm[2][4032]; int n[2] = { 0, 0 };
    const u8 *p = raw + 24;
    for (int g = 0; g < 18; g++, p += 128) {
        int units = bits8 ? 4 : 8;
        for (int u = 0; u < units; u++) {
            u8 prm = p[4 + u];
            int shift = prm & 15, filt = (prm >> 4) & 3, ch = stereo ? (u & 1) : 0;
            for (int i = 0; i < 28; i++) {
                s32 t;
                if (bits8) t = (s32)(s8)p[16 + i * 4 + u] << 8;
                else { u8 b = p[16 + i * 4 + (u >> 1)]; int nib = (u & 1) ? b >> 4 : b & 15; t = (s32)(s16)(nib << 12); }
                t >>= shift > 12 ? 12 : shift;
                t += (xa_old[ch] * K0[filt] + xa_older[ch] * K1[filt] + 32) / 64;
                if (t > 32767) t = 32767; if (t < -32768) t = -32768;
                xa_older[ch] = xa_old[ch]; xa_old[ch] = t;
                pcm[ch][n[ch]++] = (s16)t;
            }
        }
    }
    if (!stereo) { memcpy(pcm[1], pcm[0], sizeof(s16) * (size_t)n[0]); n[1] = n[0]; }
    /* linear resample to 44100 */
    static s16 out[2 * 9600]; int o = 0;
    double step = (double)rate / 44100.0;
    int count = n[0];
    if (xa_phase < 0) xa_phase = 0;
    while (xa_phase < count && o < 9600) {
        int i = (int)xa_phase; double f = xa_phase - i;
        for (int ch = 0; ch < 2; ch++) {
            s16 a = i == 0 ? xa_last[ch] : pcm[ch][i - 1], b = pcm[ch][i];
            out[o * 2 + ch] = (s16)(a + (b - a) * f);
        }
        o++; xa_phase += step;
    }
    xa_phase -= count;
    xa_last[0] = pcm[0][count - 1]; xa_last[1] = pcm[1][count - 1];
    if (!muted) spu_cd_audio(out, o);
}

/* ---- tracks and CD audio ------------------------------------------------ */
static int track_at(u32 lba) {   /* index into tracks[] of the track (its pregap included) that holds lba */
    int t = 0;
    for (int i = 1; i < ntracks; i++) if (lba >= tracks[i].idx0) t = i;
    return t;
}

/* One sector of CD audio: 588 stereo samples at 44100 Hz, 75 sectors a second. With the autopause mode bit the drive
   pauses (INT4) when the track ends; with the report bit it sends its position (INT1) for the sectors whose absolute
   frame is 00, 10, 20 ... (every other one, the 10s, as the position in the track). */
static void play_sector(void) {
    int t = track_at(cur_lba);
    if (cur_lba >= bin_sectors || ((mode & 0x02) && t != play_track)) {
        playing = 0; stat = 0x02; push(4, 0, 1, stat);
        if (g_log_bios) fprintf(stderr, "[cd] play ends at %u (track %d)\n", cur_lba, t + 1);
        return;
    }
    play_track = t;
    const u8 *sector = audio_sector;
    cd_read_sector_raw(cur_lba, audio_sector);
    s16 lr[588 * 2]; int peak = 0;
    for (int i = 0; i < 588 * 2; i++) {
        lr[i] = (s16)(sector[i * 2] | (sector[i * 2 + 1] << 8));
        int a = lr[i] < 0 ? -lr[i] : lr[i]; if (a > peak) peak = a;
    }
    if (!muted && tracks[t].audio) spu_cd_audio(lr, 588);
    u32 lba = cur_lba++, a = lba + 150, f = a % 75;   /* the sector just played */
    if ((mode & 0x04) && f % 10 == 0 && ifl == 0 && qn == 0) {
        int in1 = lba >= tracks[t].idx1;
        if ((f / 10) & 1) {   /* the position in the track, with bit 7 of the seconds set */
            u32 r = in1 ? lba - tracks[t].idx1 : tracks[t].idx1 - lba;
            push(1, 0, 8, stat, bcd(t + 1), in1, bcd(r / 4500), bcd((r / 75) % 60) | 0x80, bcd(r % 75), peak & 0xff, peak >> 8);
        } else
            push(1, 0, 8, stat, bcd(t + 1), in1, bcd(a / 4500), bcd((a / 75) % 60), bcd(f), peak & 0xff, peak >> 8);
    }
    t_read = cpu.cycles + CLOCK_HZ / 75;
}

/* ---- reading ----------------------------------------------------------- */
static void do_read(void) {
    cd_read_sector_raw(cur_lba, sector);
    memcpy(last_hdr, sector + 12, 8);
    cur_lba++;
    t_read = cpu.cycles + sector_period();
    u8 submode = sector[18];
    if ((mode & 0x40) && (submode & 0x04)) {        /* XA audio sector */
        if (!(mode & 0x08) || (sector[16] == filt_file && sector[17] == filt_chan)) xa_decode(sector);
        return;
    }
    if ((mode & 0x08) && read_xa && (submode & 0x04)) return;
    { extern unsigned g_stat_sectors; g_stat_sectors++; }
    stat = 0x22;
    push(1, 0, 1, stat);
}

void cd_event(void) {
    if (cpu.cycles >= t_resp) {
        t_resp = ~0ull;
        if (qn && ifl == 0) deliver();
    }
    if (cpu.cycles >= t_read) {
        t_read = ~0ull;
        if (playing) play_sector();   /* audio does not wait for the game to take an answer */
        else if (reading) {
            if (ifl == 0 && qn == 0) do_read();
            else t_read = cpu.cycles + 2000;   /* host hasn't acked yet */
        }
    }
    resched();
}

static void start_read(int xa) {
    if (setloc_pending) { cur_lba = setloc_lba; setloc_pending = 0; }
    reading = 1; read_xa = xa; stat = 0x22; playing = 0;
    t_read = cpu.cycles + sector_period() + 20000;
}

static void command(u8 c) {
    const u32 D = 25000;
    if (g_log_bios) fprintf(stderr, "[cd] cmd %02x (%d params %02x %02x %02x) lba=%u stat=%02x\n", c, nparams, params[0], params[1], params[2], cur_lba, stat);
    if (g_log_bios && (c == 0x03 || c == 0x09 || c == 0x0e)) {   /* who asks for music: return addresses on the guest stack */
        void host_print_stack(FILE *o, int max);
        fprintf(stderr, "[cd]   stack:"); host_print_stack(stderr, 12); fprintf(stderr, "\n");
    }
    switch (c) {
    case 0x01: push(3, D, 1, stat); break;
    case 0x02:
        setloc_lba = (u32)((unbcd(params[0]) * 60 + unbcd(params[1])) * 75 + unbcd(params[2])) - 150;
        if (g_log_bios) fprintf(stderr, "[cd] setloc %u\n", setloc_lba);
        setloc_pending = 1; push(3, D, 1, stat); break;
    case 0x03: {   /* Play: the track given, else from the Setloc position, else from where the head is */
        int t = nparams ? unbcd(params[0]) : 0;
        if (t >= 1 && t <= ntracks) { cur_lba = tracks[t - 1].idx1; setloc_pending = 0; }
        else if (setloc_pending) { cur_lba = setloc_lba; setloc_pending = 0; }
        if (g_log_bios) fprintf(stderr, "[cd] play from %u (track %d)\n", cur_lba, track_at(cur_lba) + 1);
        reading = 0; playing = 1; play_track = track_at(cur_lba); stat = 0x82;
        t_read = cpu.cycles + CLOCK_HZ / 75; push(3, D, 1, stat); break;
    }
    case 0x06: start_read(0); push(3, D, 1, stat); break;
    case 0x1b: start_read(1); push(3, D, 1, stat); break;
    case 0x07: playing = 0; reading = 0; t_read = ~0ull; stat = 0x02; push(3, D, 1, stat); push(2, 100000, 1, stat); break;
    case 0x08: playing = 0; reading = 0; t_read = ~0ull; stat = 0x02; push(3, D, 1, stat); stat = 0x00; push(2, 400000, 1, stat); break;
    case 0x09: {
        u8 s = stat; int was = reading || playing; reading = playing = 0; t_read = ~0ull; stat = 0x02;
        push(3, D, 1, s); push(2, was ? 1000000 : 70000, 1, stat); break;
    }
    case 0x0a: mode = 0; playing = 0; reading = 0; t_read = ~0ull; stat = 0x02; push(3, D, 1, stat); push(2, 100000, 1, stat); break;
    case 0x0b: muted = 1; push(3, D, 1, stat); break;
    case 0x0c: muted = 0; push(3, D, 1, stat); break;
    case 0x0d: filt_file = params[0]; filt_chan = params[1]; push(3, D, 1, stat); break;
    case 0x0e: mode = params[0]; push(3, D, 1, stat); break;
    case 0x0f: push(3, D, 5, stat, mode, 0, filt_file, filt_chan); break;
    case 0x10: push(3, D, 8, last_hdr[0], last_hdr[1], last_hdr[2], last_hdr[3],
                    last_hdr[4], last_hdr[5], last_hdr[6], last_hdr[7]); break;
    case 0x11: {
        int t = track_at(cur_lba), in1 = cur_lba >= tracks[t].idx1;
        u32 a = cur_lba + 150, r = in1 ? cur_lba - tracks[t].idx1 : tracks[t].idx1 - cur_lba;   /* a pregap counts down */
        push(3, D, 8, bcd(t + 1), in1, bcd(r / 4500), bcd((r / 75) % 60), bcd(r % 75),
             bcd(a / 4500), bcd((a / 75) % 60), bcd(a % 75));
        break;
    }
    case 0x12: push(3, D, 1, stat); push(2, 100000, 1, stat); break;
    case 0x13: push(3, D, 3, stat, 1, bcd(ntracks)); break;
    case 0x14: {
        int t = unbcd(params[0]); u32 l;
        if (t > ntracks) { push(5, D, 2, stat | 1, 0x10); break; }
        l = (t == 0 ? bin_sectors : tracks[t - 1].idx1) + 150;
        push(3, D, 3, stat, bcd(l / 4500), bcd((l / 75) % 60));
        break;
    }
    case 0x15: case 0x16:
        if (setloc_pending) { cur_lba = setloc_lba; setloc_pending = 0; }
        playing = 0; reading = 0; t_read = ~0ull; stat = 0x42; push(3, D, 1, stat); stat = 0x02; push(2, 150000, 1, stat); break;
    case 0x19:
        if (params[0] == 0x20) push(3, D, 4, 0x94, 0x09, 0x19, 0xc0);
        else push(3, D, 1, stat);
        break;
    case 0x1a: push(3, D, 1, stat); push(2, 50000, 8, 0x02, 0x00, 0x20, 0x00, 'S', 'C', 'E', 'A'); break;
    case 0x1e: push(3, D, 1, stat); push(2, 500000, 1, stat); break;
    default:
        fprintf(stderr, "[cd] unknown command %02x\n", c);
        push(5, D, 2, stat | 1, 0x40);
    }
    nparams = 0;
    resched();
}

u8 cd_read_reg(u32 r) {
    switch (r) {
    case 0: return (u8)(idx | (nparams == 0 ? 0x08 : 0) | (nparams < 16 ? 0x10 : 0) |
                        (resp_pos < nresp ? 0x20 : 0) | (data_pos < data_len ? 0x40 : 0));
    case 1: return resp_pos < nresp ? resp[resp_pos++] : 0;
    case 2: return data_pos < data_len ? data[data_pos++] : 0;
    case 3: return (idx & 1) ? (u8)(ifl | 0xe0) : (u8)(ie | 0xe0);
    }
    return 0;
}

void cd_write_reg(u32 r, u8 v) {
    if (r == 0) { idx = v & 3; return; }
    switch (r * 4 + idx) {
    case 4 + 0: command(v); break;
    case 8 + 0: if (nparams < 16) params[nparams++] = v; break;
    case 8 + 1: ie = v & 0x1f; break;
    case 12 + 0:
        if (v & 0x80) {
            if (data_pos < data_len) break;   /* already loaded: keep position */
            if (mode & 0x20) { memcpy(data, sector + 12, 2340); data_len = 2340; }
            else { memcpy(data, sector + 24, 2048); data_len = 2048; }
            data_pos = 0;
        } else { data_len = data_pos = 0; }
        break;
    case 12 + 1:
        ifl &= ~(v & 0x1f);
        if (v & 0x40) nparams = 0;
        if (ifl == 0) { nresp = resp_pos = 0; if (qn) { t_resp = cpu.cycles + (q[0].delay ? q[0].delay : 1000); resched(); } }
        break;
    default: break;   /* volume registers */
    }
}

u32 cd_dma_read(u8 *dst, u32 bytes) {
    u32 n = 0;
    while (n < bytes) { dst[n++] = data_pos < data_len ? data[data_pos++] : 0; }
    return n;
}

static u32 file_sectors(FILE *f) { fseek(f, 0, SEEK_END); long n = ftell(f); return n > 0 ? (u32)(n / 2352) : 0; }

void cd_init(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) host_fatal("Cannot open disc image:\n%s", path);
    segs[0].f = f; segs[0].start = 0; segs[0].n = bin_sectors = file_sectors(f); nsegs = 1;
    tracks[0].idx0 = tracks[0].idx1 = 0; tracks[0].audio = 0; ntracks = 1;
}

static int ends_with(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !_stricmp(s + a - b, e); }

/* A .cue: FILE, TRACK and INDEX lines. Each FILE follows the one before it on the disc (a cue with one file per
   track, as most PS1 dumps are, or one file for the whole disc). PREGAP (silence not in the file) is not handled. */
static int load_cue(const char *cue) {
    FILE *c = fopen(cue, "r");
    if (!c) return 0;
    char dir[1024] = "", line[1024];
    const char *sl = strrchr(cue, '/'), *bs = strrchr(cue, '\\');
    if (bs > sl) sl = bs;
    if (sl) snprintf(dir, sizeof dir, "%.*s", (int)(sl - cue + 1), cue);
    Seg ns[100]; int nn = 0, file_indexed = 0; Track nt[99]; int ntr = 0, cur = -1; u32 fstart = 0, total = 0, ok = 1;
    memset(nt, 0, sizeof nt);
    for (int t = 0; t < 99; t++) nt[t].idx0 = nt[t].idx1 = ~0u;   /* a track the sheet skips stays unset, and fails below */
    while (fgets(line, sizeof line, c)) {
        char *p = line; while (*p == ' ' || *p == '\t') p++;
        if (!strncmp(p, "FILE", 4)) {
            char *q1 = strchr(p, '"'), *q2 = q1 ? strchr(q1 + 1, '"') : NULL, path[2048];
            if (!q1 || !q2 || nn >= 100) { ok = 0; break; }
            *q2 = 0; snprintf(path, sizeof path, "%s%s", dir, q1 + 1);
            { void fix_case(char *path, size_t cap); fix_case(path, sizeof path); }   /* main.c: the name in another letter case */
            FILE *f = fopen(path, "rb");
            if (!f) { fprintf(stderr, "[cd] %s: cannot open %s\n", log_path(cue), log_path(path)); ok = 0; break; }
            fstart = total; ns[nn].f = f; ns[nn].start = total; ns[nn].n = file_sectors(f); total += ns[nn].n; nn++;
            file_indexed = 0;
        } else if (!strncmp(p, "TRACK", 5)) {
            int n = atoi(p + 5);
            if (n < 1 || n > 99) { ok = 0; break; }
            cur = n - 1; if (n > ntr) ntr = n;
            nt[cur].audio = strstr(p, "AUDIO") != NULL; nt[cur].idx0 = nt[cur].idx1 = ~0u;
        } else if (!strncmp(p, "PREGAP", 6) && cur >= 0 && nn) {
            /* silence that is not in the file: the disc has it before this track. Handled where it is in practice, at
               the start of a file (one file per track): that file, and all after it, move on by the gap. */
            int m, s2, f2;
            if (sscanf(p + 6, "%d:%d:%d", &m, &s2, &f2) != 3) continue;
            u32 gap = (u32)((m * 60 + s2) * 75 + f2);
            if (file_indexed) { fprintf(stderr, "[cd] %s: PREGAP inside a file is not handled\n", log_path(cue)); continue; }
            ns[nn - 1].start += gap; fstart += gap; total += gap;
            nt[cur].idx0 = fstart - gap;   /* the gap belongs to this track (its pregap) */
        } else if (!strncmp(p, "INDEX", 5) && cur >= 0) {
            int i, m, s2, f2;
            if (sscanf(p + 5, "%d %d:%d:%d", &i, &m, &s2, &f2) != 4) continue;
            u32 l = fstart + (u32)((m * 60 + s2) * 75 + f2);
            file_indexed = 1;
            if (i == 0) nt[cur].idx0 = l;
            else if (i == 1) { nt[cur].idx1 = l; if (nt[cur].idx0 == ~0u) nt[cur].idx0 = l; }
        }
    }
    fclose(c);
    for (int t = 0; ok && t < ntr; t++) if (nt[t].idx1 == ~0u) ok = 0;
    if (!ok || !nn || !ntr) { for (int i = 0; i < nn; i++) fclose(ns[i].f); return 0; }
    for (int i = 0; i < nsegs; i++) fclose(segs[i].f);
    memcpy(segs, ns, sizeof ns); nsegs = nn; bin_sectors = total;
    memcpy(tracks, nt, sizeof nt); ntracks = ntr;
    return 1;
}

/* A CloneCD .ccd beside a single .img: [TRACK n] sections with MODE=0 for audio and INDEX 0= / INDEX 1= sector numbers. */
static int load_ccd(const char *ccd) {
    FILE *c = fopen(ccd, "r");
    if (!c) return 0;
    char line[256]; Track nt[99]; int ntr = 0, cur = -1;
    memset(nt, 0, sizeof nt);
    for (int t = 0; t < 99; t++) nt[t].idx0 = nt[t].idx1 = ~0u;   /* a track the file skips stays unset, and fails below */
    while (fgets(line, sizeof line, c)) {
        int n; u32 v;
        if (line[0] == '[') {   /* a new section: only [TRACK n] with n in range is one whose fields are read */
            cur = -1;
            if (sscanf(line, "[TRACK %d]", &n) == 1 && n >= 1 && n <= 99) { cur = n - 1; if (n > ntr) ntr = n; nt[cur].audio = 0; }
        }
        else if (cur < 0) continue;
        else if (sscanf(line, "MODE=%u", &v) == 1) nt[cur].audio = v == 0;
        else if (sscanf(line, "INDEX 0=%u", &v) == 1) nt[cur].idx0 = v;
        else if (sscanf(line, "INDEX 1=%u", &v) == 1) { nt[cur].idx1 = v; if (nt[cur].idx0 == ~0u) nt[cur].idx0 = v; }
    }
    fclose(c);
    for (int t = 0; t < ntr; t++) if (nt[t].idx1 == ~0u) return 0;
    if (!ntr) return 0;
    /* CloneCD lists INDEX 0 only where it pleases (N2O: track 2 has one, tracks 3 to 11 not), yet the disc has a 2-second
       pregap before each of them. The subchannel file (.sub, 96 bytes a sector, Q at byte 12) has it: the sectors before
       INDEX 1 whose Q gives the track's own number. A game that seeks a little before a track (GetTD gives whole seconds)
       is then in that track already, as on a real drive, and autopause does not end the play at once. */
    char subp[1024]; snprintf(subp, sizeof subp, "%.*s.sub", (int)(strlen(ccd) - 4), ccd);
    FILE *sf = fopen(subp, "rb");
    for (int t = 1; sf && t < ntr; t++) {
        if (nt[t].idx0 != nt[t].idx1) continue;
        u32 lo = nt[t].idx1 > 300 ? nt[t].idx1 - 300 : 0, prev = nt[t - 1].idx1;
        if (lo <= prev) lo = prev + 1;
        for (u32 k = lo; k < nt[t].idx1; k++) {
            u8 q[12];
            if (fseek(sf, (long)k * 96 + 12, SEEK_SET) || fread(q, 1, 12, sf) != 12) break;
            if ((q[0] & 15) == 1 && q[1] == bcd(t + 1) && q[2] == 0) { nt[t].idx0 = k; break; }
        }
        /* The other way round, also in N2O: the table of contents puts track 11 at 43:00:00, but the subchannel still says
           track 10 until 43:30:08 (sector 195608). A drive pauses where the subchannel changes track, so that is where
           the track starts for autopause and GetlocP; GetTD still gives the table's time, as a drive does. */
        if (nt[t].idx0 == nt[t].idx1) {
            u8 q[12];
            if (!fseek(sf, (long)nt[t].idx1 * 96 + 12, SEEK_SET) && fread(q, 1, 12, sf) == 12 && (q[0] & 15) == 1 && q[1] == bcd(t))
                for (u32 k = nt[t].idx1 + 1; k < nt[t].idx1 + 75 * 120; k++) {   /* up to 2 minutes on */
                    if (fseek(sf, (long)k * 96 + 12, SEEK_SET) || fread(q, 1, 12, sf) != 12) break;
                    if ((q[0] & 15) == 1 && q[1] == bcd(t + 1)) { nt[t].idx0 = k; break; }
                }
        }
    }
    if (sf) fclose(sf);
    memcpy(tracks, nt, sizeof nt); ntracks = ntr;
    return 1;
}

/* the track list for the image the player named: its .cue, or the .ccd with the same name as the .img or .bin */
void cd_load_toc(const char *arg) {
    int ok = 0;
    if (ends_with(arg, ".cue")) ok = load_cue(arg);
    else if (ends_with(arg, ".img") || ends_with(arg, ".bin")) {
        char ccd[1024]; snprintf(ccd, sizeof ccd, "%.*s.ccd", (int)(strlen(arg) - 4), arg);
        ok = load_ccd(ccd);
    }
    fprintf(stderr, "[cd] %d track%s, %u sectors in %d file%s%s\n", ntracks, ntracks == 1 ? "" : "s", bin_sectors,
            nsegs, nsegs == 1 ? "" : "s", ok ? "" : " (no track list found: one data track)");
}
