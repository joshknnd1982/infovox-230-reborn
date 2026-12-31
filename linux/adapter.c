/* SPDX-License-Identifier: MIT
 * adapter.c: Infovox 230 for the shared Speech Dispatcher module (sd_engine.c).
 * This licence covers the files in linux/ only, not the engine. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ivxdrv.h"
#include "sd_engine.h"

const char *const sdm_name = "infovox230";
const int sdm_charset = SDM_UTF8;
const int sdm_max_chunk = 0;             /* it streams, and makes its own pauses */
const int sdm_gap_ms = 0;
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
int sdm_rate(void) { return ivd_sample_rate(h); }
static int load(int lang)
{
    char path[1200];
    int rc;
    if (lang == loaded) return 0;
    snprintf(path, sizeof path, "%s/%s.ivx", folder, ivd_language_file(lang));
    rc = ivd_load_file(h, path);
    loaded = rc ? -1 : lang;
    return rc;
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
    int preset = ivd_preset(lang, who, IVD_PITCH);
    if ((rc = load(lang)) != 0) return rc;
    ivd_set_volume(h, p->volume);
    if ((rc = ivd_begin(h, sdm_out, NULL)) != 0) return rc;
    ivd_set_preset(h, lang, who);
    if (p->pitch != 50)
        ivd_set(h, IVD_PITCH, p->pitch < 50 ? preset * p->pitch / 50 : preset + (100 - preset) * (p->pitch - 50) / 50);
    ivd_set(h, IVD_SPEED, (int)(100 * pow(p->rate > 50 ? 4 : 2, (p->rate - 50) / 50.0) + 0.5));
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
