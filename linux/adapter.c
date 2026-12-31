/* SPDX-License-Identifier: MIT
 * adapter.c: Infovox 230 for the shared Speech Dispatcher module (sd_engine.c).
 * This licence covers the files in linux/ only, not the engine. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ivxdrv.h"
#include "sd_engine.h"

const char *const sdm_name = "infovox230";
const int sdm_charset = SDM_UTF8;
const int sdm_max_chunk = 0;             /* it streams, and makes its own pauses */
const int sdm_gap_ms = 0;
const int sdm_cut_at_marks = 0;
const char *const sdm_names = "*_~^|\\";
const int sdm_has_pitch = 1;
const int sdm_has_range = 1;
static void *h;
static char folder[1024];
static int loaded = -1;

const SdmVoice *sdm_voices(int *n)       /* 12 languages, 5 speakers each */
{
    static SdmVoice v[100];
    static char names[100][64];
    static int count;
    if (!count) {
        int l, s;
        for (l = 0; l < ivd_num_languages(); l++)
            for (s = 0; s < ivd_num_speakers() && count < 100; s++, count++) {
                snprintf(names[count], sizeof names[count], "%s %s", ivd_language_name(l), ivd_speaker_name(s));
                v[count].name = names[count];
                v[count].lang = ivd_language_code(l);
                v[count].variant = "none";
                v[count].kind = s == 1 ? 'f' : s == 3 ? 'c' : 'm';
            }
    }
    *n = count;
    return v;
}
static const char *const rules[] = { "2.2", "1.12" };
static const char *const modes[] = { "sentences", "words", "spell" };
enum { O_BREATH, O_BOOST, O_PAUSE, O_MODE, O_USEDICT, O_RATE, O_RULES };
SdmOption sdm_options[] = {
    SDM_NUMBER("Aspiration", "breath added to the voice; near 100 it whispers", 0, 100, 0),
    SDM_YES_NO("RateBoost", "whether every rate is twice as fast", 0),
    SDM_NUMBER("LongestPause", "the longest pause between sentences, in milliseconds; 0 leaves them as they are, about 900", 0, 5000, 400),
    SDM_WORDS("TextMode", "how text is read", modes, 2, 0),
    SDM_YES_NO("Dictionaries", "whether the files infovox230-dictionary.txt and, for one language, infovox230-dictionary-en-US.txt, beside this voice's settings, are used", 1),
    SDM_NUMBER("SampleRate", "samples a second", 8000, 48000, 22050),
    SDM_WORDS("Rules", "which version of the language rules is used", rules, 1, 0),
    SDM_END };
#define OPT(o) (sdm_options[o].value)
int sdm_rate(void) { return ivd_sample_rate(h); }
static int load(int lang)
{
    char path[1200];
    int rc;
    if (lang == loaded) return 0;
    snprintf(path, sizeof path, "%s/%s/%s.ivx", folder, OPT(O_RULES) ? "ivx112" : "ivx22", ivd_language_file(lang));
    rc = ivd_load_file(h, path);
    loaded = rc ? -1 : lang;
    return rc;
}
/* The person's own pronunciations, and everybody's: read again when a file or the language changes. */
static void dictionaries(int lang, int on)
{
    static long long seen;
    long long now = lang * 4 + OPT(O_RULES) * 2 + on + 1;
    char path[4][SDM_FILE + 80];
    struct stat st;
    int i;
    for (i = 0; i < 4; i++) {
        snprintf(path[i], sizeof path[i], i & 1 ? "%s/infovox230-dictionary-%s.txt" : "%s/infovox230-dictionary.txt",
                 sdm_folder(i < 2), ivd_language_code(lang));
        now = now * 1000003 + (stat(path[i], &st) ? 0 : (long long)st.st_mtim.tv_sec * 1000 + st.st_mtim.tv_nsec / 1000000 + st.st_size);
    }
    if (now == seen) return;
    seen = now;
    ivd_dict_clear(h);
    for (i = 0; on && i < 4; i++) {
        long n;
        char *b = sdm_read_file(path[i], &n);
        if (b) ivd_dict_load(h, b, (int)n);
        free(b);
    }
}
void sdm_configure(void)
{
    static const int flags[] = { 8, 4, 1 };
    static int now;
    if (now != OPT(O_RULES)) { now = OPT(O_RULES); loaded = -1; }
    ivd_config(h, IVD_CFG_SAMPLE_RATE, OPT(O_RATE));
    ivd_config(h, IVD_CFG_MAX_PAUSE_MS, OPT(O_PAUSE) ? OPT(O_PAUSE) : -1);
    ivd_config(h, IVD_CFG_TEXT_MODE, flags[OPT(O_MODE)]);
}
int sdm_open(const char *dir, char *err, int size)
{
    int l;
    snprintf(folder, sizeof folder, "%s", dir);
    h = ivd_open();
    for (l = 0; h && l < ivd_num_languages(); l++)
        if (!strcmp(ivd_language_code(l), "en-US")) break;
    if (!h || load(l)) { snprintf(err, (size_t)size, "Infovox 230 did not start (languages in %s)", dir); return -1; }
    return 0;
}
int sdm_speak(const char *text, const SdmParams *p, const int *offs, const int *ids, int n)
{
    int lang = p->voice / ivd_num_speakers(), who = p->voice % ivd_num_speakers(), a = 0, i, rc;
    int preset = ivd_preset(lang, who, IVD_PITCH), lively = ivd_preset(lang, who, IVD_INTONATION);
    int breath = ivd_preset(lang, who, IVD_ASPIRATION);
    if ((rc = load(lang)) != 0) return rc;
    dictionaries(lang, OPT(O_USEDICT));
    ivd_set_volume(h, p->volume);
    if ((rc = ivd_begin(h, sdm_out, NULL)) != 0) return rc;
    ivd_set_preset(h, lang, who);
    if (p->pitch != 50)
        ivd_set(h, IVD_PITCH, p->pitch < 50 ? preset * p->pitch / 50 : preset + (100 - preset) * (p->pitch - 50) / 50);
    if (p->range != 50)
        ivd_set(h, IVD_INTONATION, p->range < 50 ? lively * p->range / 50 : lively + (100 - lively) * (p->range - 50) / 50);
    if (OPT(O_BREATH)) ivd_set(h, IVD_ASPIRATION, breath + (100 - breath) * OPT(O_BREATH) / 100);
    ivd_set(h, IVD_SPEED, (int)((OPT(O_BOOST) ? 200 : 100) * pow(p->rate > 50 ? 4 : 2, (p->rate - 50) / 50.0) + 0.5));
    for (i = 0; i < n && !rc; i++) {
        if (offs[i] > a) rc = ivd_text(h, text + a, offs[i] - a);
        a = offs[i];
        if (!rc) rc = ivd_mark(h, ids[i]);
    }
    if (!rc && text[a]) rc = ivd_text(h, text + a, -1);
    i = ivd_end(h);
    return rc < 0 ? rc : i;
}
void sdm_abort(void) { if (h) ivd_abort(h); }
