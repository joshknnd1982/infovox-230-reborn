// sapi_probe.cpp: a small SAPI 5 client for testing a voice from the command line.
// It speaks through the real SAPI (SpVoice) into memory and reports what it measured:
// the time to the first audio, the amount of audio, the events, how fast a stop is.
// The same file for every engine.
//
//   sapi_probe list [part of a name]
//   sapi_probe speak (-v <part of a voice name> | -t <test voice> | -id <token id>)
//                    (-text "..." | -file <UTF-8 file>) [-xml] [-rate n] [-volume n]
//                    [-hz n] [-wav <file>] [-events] [-repeat n]
//                    [-cancel ms] [-skip ms n]
//   sapi_probe devreg <class id> <engine dll> <test voice> <language id> [Key=number ...]
//   sapi_probe devunreg <class id> <test voice>
//
// devreg registers an engine DLL for the current user only (no administrator rights):
// the class under HKCU\Software\Classes and one voice under HKCU\Software\SapiProbe.
// That voice is not in the system's voice list; "speak -t" reaches it by its id.
// Build a 32-bit and a 64-bit probe to test both DLLs.
//
// License: GPL-3.0-or-later.
#include <windows.h>
#include <sapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

extern "C" void __cxa_pure_virtual(void) { ExitProcess(3); }

static const wchar_t kDevTokens[] = L"Software\\SapiProbe\\Tokens";
// {C31ADBAE-527F-4FF5-A230-F62BB61FF70C}: declared by sapi.h, defined here
static const GUID kWaveFormatEx = {0xc31adbae, 0x527f, 0x4ff5, {0xa2, 0x30, 0xf6, 0x2b, 0xb6, 0x1f, 0xf7, 0x0c}};

static double now_ms()
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

// ---- the stream SAPI writes the audio into ----------------------------------------------

class MemStream final : public IStream {
public:
    BYTE *data;
    volatile LONG size;
    LONG cap;
    volatile LONG writes;
    double first_ms, last_ms;       // time of the first and the last write

    void reset() { size = 0; writes = 0; first_ms = 0; last_ms = 0; }

    STDMETHODIMP QueryInterface(REFIID riid, void **ppv)
    {
        if (IsEqualGUID(riid, IID_IUnknown) || IsEqualGUID(riid, IID_IStream) ||
            IsEqualGUID(riid, IID_ISequentialStream)) {
            *ppv = static_cast<IStream *>(this);
            return S_OK;
        }
        *ppv = NULL;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() { return 2; }
    STDMETHODIMP_(ULONG) Release() { return 1; }
    STDMETHODIMP Read(void *, ULONG, ULONG *got)
    {
        if (got) *got = 0;
        return S_FALSE;
    }
    STDMETHODIMP Write(const void *p, ULONG n, ULONG *done)
    {
        double t = now_ms();
        if (writes == 0) first_ms = t;
        last_ms = t;
        if (size + (LONG)n > cap) {
            LONG c = cap ? cap * 2 : 1 << 20;
            while (c < size + (LONG)n) c *= 2;
            BYTE *q = (BYTE *)realloc(data, (size_t)c);
            if (!q) return E_OUTOFMEMORY;
            data = q;
            cap = c;
        }
        memcpy(data + size, p, n);
        size += (LONG)n;
        InterlockedIncrement((LONG *)&writes);
        if (done) *done = n;
        return S_OK;
    }
    STDMETHODIMP Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER *pos)
    {
        if (pos) pos->QuadPart = (ULONGLONG)size;
        return S_OK;
    }
    STDMETHODIMP SetSize(ULARGE_INTEGER) { return S_OK; }
    STDMETHODIMP CopyTo(IStream *, ULARGE_INTEGER, ULARGE_INTEGER *, ULARGE_INTEGER *) { return E_NOTIMPL; }
    STDMETHODIMP Commit(DWORD) { return S_OK; }
    STDMETHODIMP Revert() { return E_NOTIMPL; }
    STDMETHODIMP LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) { return E_NOTIMPL; }
    STDMETHODIMP UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) { return E_NOTIMPL; }
    STDMETHODIMP Stat(STATSTG *st, DWORD)
    {
        if (!st) return E_POINTER;
        ZeroMemory(st, sizeof *st);
        st->type = STGTY_STREAM;
        st->cbSize.QuadPart = (ULONGLONG)size;
        return S_OK;
    }
    STDMETHODIMP Clone(IStream **) { return E_NOTIMPL; }
};

static MemStream g_mem;

// ---- helpers ---------------------------------------------------------------------------------

static const wchar_t *arg_after(int argc, wchar_t **argv, const wchar_t *name, int offset = 1)
{
    for (int i = 2; i + offset < argc; i++)
        if (_wcsicmp(argv[i], name) == 0) return argv[i + offset];
    return NULL;
}

static bool has_arg(int argc, wchar_t **argv, const wchar_t *name)
{
    for (int i = 2; i < argc; i++)
        if (_wcsicmp(argv[i], name) == 0) return true;
    return false;
}

static void print_w(const wchar_t *s)
{
    char buf[2048];
    WideCharToMultiByte(CP_UTF8, 0, s ? s : L"", -1, buf, sizeof buf, NULL, NULL);
    buf[sizeof buf - 1] = 0;
    fputs(buf, stdout);
}

static bool contains(const wchar_t *hay, const wchar_t *needle)
{
    size_t n = wcslen(needle);
    for (; *hay; hay++)
        if (_wcsnicmp(hay, needle, n) == 0) return true;
    return n == 0;
}

static wchar_t *read_utf8_file(const wchar_t *path)
{
    FILE *f = _wfopen(path, L"rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *raw = (char *)malloc((size_t)n + 1);
    wchar_t *out = (wchar_t *)malloc(((size_t)n + 1) * sizeof(wchar_t));
    if (!raw || !out || fread(raw, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        return NULL;
    }
    fclose(f);
    raw[n] = 0;
    const char *p = n >= 3 && memcmp(raw, "\xef\xbb\xbf", 3) == 0 ? raw + 3 : raw;
    MultiByteToWideChar(CP_UTF8, 0, p, -1, out, (int)n + 1);
    free(raw);
    return out;
}

static HRESULT token_from_id(const wchar_t *id, ISpObjectToken **out)
{
    HRESULT hr = CoCreateInstance(__uuidof(SpObjectToken), NULL, CLSCTX_ALL, __uuidof(ISpObjectToken), (void **)out);
    if (SUCCEEDED(hr)) hr = (*out)->SetId(NULL, id, FALSE);
    return hr;
}

static HRESULT enum_voices(IEnumSpObjectTokens **out)
{
    ISpObjectTokenCategory *cat = NULL;
    HRESULT hr = CoCreateInstance(__uuidof(SpObjectTokenCategory), NULL, CLSCTX_ALL,
                                  __uuidof(ISpObjectTokenCategory), (void **)&cat);
    if (SUCCEEDED(hr)) hr = cat->SetId(SPCAT_VOICES, FALSE);
    if (SUCCEEDED(hr)) hr = cat->EnumTokens(NULL, NULL, out);
    if (cat) cat->Release();
    return hr;
}

// ---- list ----------------------------------------------------------------------------------------

static int cmd_list(int argc, wchar_t **argv)
{
    const wchar_t *part = argc > 2 ? argv[2] : L"";
    IEnumSpObjectTokens *en = NULL;
    HRESULT hr = enum_voices(&en);
    if (FAILED(hr)) {
        printf("cannot list the voices: 0x%08lx\n", (unsigned long)hr);
        return 1;
    }
    ISpObjectToken *tok;
    int n = 0;
    while (en->Next(1, &tok, NULL) == S_OK) {
        wchar_t *name = NULL, *id = NULL;
        tok->GetStringValue(NULL, &name);
        tok->GetId(&id);
        if (name && contains(name, part)) {
            const wchar_t *leaf = id ? wcsrchr(id, L'\\') : NULL;
            print_w(name);
            fputs("  [", stdout);
            print_w(leaf ? leaf + 1 : L"?");
            fputs("]\n", stdout);
            n++;
        }
        CoTaskMemFree(name);
        CoTaskMemFree(id);
        tok->Release();
    }
    en->Release();
    printf("%d voices (%d-bit view)\n", n, (int)sizeof(void *) * 8);
    return 0;
}

// ---- devreg / devunreg --------------------------------------------------------------------------------

static LONG set_sz(HKEY k, const wchar_t *name, const wchar_t *value)
{
    return RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)value, (DWORD)((wcslen(value) + 1) * sizeof(wchar_t)));
}

static int cmd_devreg(int argc, wchar_t **argv)
{
    if (argc < 6) return 2;
    wchar_t path[600], full[MAX_PATH];
    HKEY k, sub;
    if (!GetFullPathNameW(argv[3], MAX_PATH, full, NULL)) return 1;
    _snwprintf(path, 600, L"Software\\Classes\\CLSID\\%ls\\InprocServer32", argv[2]);
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) return 1;
    set_sz(k, NULL, full);
    set_sz(k, L"ThreadingModel", L"Both");
    RegCloseKey(k);
    _snwprintf(path, 600, L"%ls\\%ls", kDevTokens, argv[4]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);     // fails if it has subkeys; they are rewritten below
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) return 1;
    set_sz(k, NULL, argv[4]);
    set_sz(k, L"CLSID", argv[2]);
    if (RegCreateKeyExW(k, L"Attributes", 0, NULL, 0, KEY_WRITE, NULL, &sub, NULL) == ERROR_SUCCESS) {
        set_sz(sub, L"Name", argv[4]);
        set_sz(sub, L"Language", argv[5]);
        set_sz(sub, L"Gender", L"Male");
        set_sz(sub, L"Age", L"Adult");
        set_sz(sub, L"Vendor", L"sapi_probe");
        RegCloseKey(sub);
    }
    RegDeleteKeyW(k, L"Params");
    if (RegCreateKeyExW(k, L"Params", 0, NULL, 0, KEY_WRITE, NULL, &sub, NULL) == ERROR_SUCCESS) {
        for (int i = 6; i < argc; i++) {
            wchar_t *eq = wcschr(argv[i], L'=');
            if (!eq) continue;
            *eq = 0;
            DWORD d = (DWORD)_wtoi(eq + 1);
            RegSetValueExW(sub, argv[i], 0, REG_DWORD, (const BYTE *)&d, sizeof d);
        }
        RegCloseKey(sub);
    }
    RegCloseKey(k);
    printf("registered for this user (%d-bit view)\n", (int)sizeof(void *) * 8);
    return 0;
}

static int cmd_devunreg(int argc, wchar_t **argv)
{
    if (argc < 4) return 2;
    wchar_t path[600];
    _snwprintf(path, 600, L"%ls\\%ls\\Attributes", kDevTokens, argv[3]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);
    _snwprintf(path, 600, L"%ls\\%ls\\Params", kDevTokens, argv[3]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);
    _snwprintf(path, 600, L"%ls\\%ls", kDevTokens, argv[3]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);
    RegDeleteKeyW(HKEY_CURRENT_USER, kDevTokens);                   // only if empty
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\SapiProbe");       // only if empty
    _snwprintf(path, 600, L"Software\\Classes\\CLSID\\%ls\\InprocServer32", argv[2]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);
    _snwprintf(path, 600, L"Software\\Classes\\CLSID\\%ls", argv[2]);
    RegDeleteKeyW(HKEY_CURRENT_USER, path);
    printf("removed (%d-bit view)\n", (int)sizeof(void *) * 8);
    return 0;
}

// ---- speak -----------------------------------------------------------------------------------------------

static void write_wav(const wchar_t *path, const BYTE *data, LONG size, int hz)
{
    FILE *f = _wfopen(path, L"wb");
    if (!f) return;
    DWORD d;
    WORD w;
    fwrite("RIFF", 1, 4, f); d = 36 + (DWORD)size; fwrite(&d, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f); d = 16; fwrite(&d, 4, 1, f);
    w = 1; fwrite(&w, 2, 1, f); w = 1; fwrite(&w, 2, 1, f);
    d = (DWORD)hz; fwrite(&d, 4, 1, f); d = (DWORD)hz * 2; fwrite(&d, 4, 1, f);
    w = 2; fwrite(&w, 2, 1, f); w = 16; fwrite(&w, 2, 1, f);
    fwrite("data", 1, 4, f); d = (DWORD)size; fwrite(&d, 4, 1, f);
    fwrite(data, 1, (size_t)size, f);
    fclose(f);
}

static void print_events(ISpVoice *voice, int hz)
{
    SPEVENT ev;
    ULONG got;
    int n = 0;
    while (voice->GetEvents(1, &ev, &got) == S_OK && got == 1) {
        double ms = (double)ev.ullAudioStreamOffset / 2.0 * 1000.0 / hz;
        switch (ev.eEventId) {
        case SPEI_WORD_BOUNDARY:
            printf("  word      at %8.1f ms  text %lu..+%lu\n", ms, (unsigned long)ev.lParam, (unsigned long)ev.wParam);
            break;
        case SPEI_SENTENCE_BOUNDARY:
            printf("  sentence  at %8.1f ms  text %lu..+%lu\n", ms, (unsigned long)ev.lParam, (unsigned long)ev.wParam);
            break;
        case SPEI_TTS_BOOKMARK:
            printf("  bookmark  at %8.1f ms  name ", ms);
            print_w((const wchar_t *)ev.lParam);
            printf("  number %ld\n", (long)ev.wParam);
            break;
        case SPEI_START_INPUT_STREAM: printf("  start     at %8.1f ms\n", ms); break;
        case SPEI_END_INPUT_STREAM: printf("  end       at %8.1f ms\n", ms); break;
        default: printf("  event %d   at %8.1f ms\n", (int)ev.eEventId, ms); break;
        }
        if (ev.elParamType == SPET_LPARAM_IS_STRING || ev.elParamType == SPET_LPARAM_IS_POINTER)
            CoTaskMemFree((void *)ev.lParam);
        else if (ev.elParamType == SPET_LPARAM_IS_TOKEN || ev.elParamType == SPET_LPARAM_IS_OBJECT)
            ((IUnknown *)ev.lParam)->Release();
        n++;
    }
    printf("  %d events\n", n);
}

static int cmd_speak(int argc, wchar_t **argv)
{
    const wchar_t *vname = arg_after(argc, argv, L"-v"), *dev = arg_after(argc, argv, L"-t");
    const wchar_t *id = arg_after(argc, argv, L"-id"), *text = arg_after(argc, argv, L"-text");
    const wchar_t *file = arg_after(argc, argv, L"-file"), *wav = arg_after(argc, argv, L"-wav");
    const wchar_t *a;
    int hz = (a = arg_after(argc, argv, L"-hz")) ? _wtoi(a) : 22050;
    int repeat = (a = arg_after(argc, argv, L"-repeat")) ? _wtoi(a) : 1;
    int cancel_ms = (a = arg_after(argc, argv, L"-cancel")) ? _wtoi(a) : -1;
    int skip_ms = (a = arg_after(argc, argv, L"-skip")) ? _wtoi(a) : -1;
    int skip_n = (a = arg_after(argc, argv, L"-skip", 2)) ? _wtoi(a) : 0;
    bool events = has_arg(argc, argv, L"-events");
    DWORD flags = has_arg(argc, argv, L"-xml") ? SPF_IS_XML : SPF_IS_NOT_XML;
    wchar_t idbuf[600];

    if (file) text = read_utf8_file(file);
    if (!text || (!vname && !dev && !id)) return 2;

    ISpObjectToken *token = NULL;
    HRESULT hr = E_FAIL;
    if (dev) {
        _snwprintf(idbuf, 600, L"HKEY_CURRENT_USER\\%ls\\%ls", kDevTokens, dev);
        id = idbuf;
    }
    if (id) hr = token_from_id(id, &token);
    else {
        IEnumSpObjectTokens *en = NULL;
        hr = enum_voices(&en);
        ISpObjectToken *tok;
        while (SUCCEEDED(hr) && !token && en->Next(1, &tok, NULL) == S_OK) {
            wchar_t *name = NULL;
            tok->GetStringValue(NULL, &name);
            if (name && contains(name, vname)) token = tok;
            else tok->Release();
            CoTaskMemFree(name);
        }
        if (en) en->Release();
        if (SUCCEEDED(hr) && !token) hr = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
    }
    if (FAILED(hr)) {
        printf("voice not found: 0x%08lx\n", (unsigned long)hr);
        return 1;
    }

    ISpVoice *voice = NULL;
    ISpStream *stream = NULL;
    WAVEFORMATEX wf;
    ZeroMemory(&wf, sizeof wf);
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 1;
    wf.nSamplesPerSec = (DWORD)hz;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 2;
    wf.nAvgBytesPerSec = (DWORD)hz * 2;

    hr = CoCreateInstance(__uuidof(SpVoice), NULL, CLSCTX_ALL, __uuidof(ISpVoice), (void **)&voice);
    if (SUCCEEDED(hr)) hr = CoCreateInstance(__uuidof(SpStream), NULL, CLSCTX_ALL, __uuidof(ISpStream), (void **)&stream);
    if (SUCCEEDED(hr)) hr = stream->SetBaseStream(&g_mem, kWaveFormatEx, &wf);
    if (SUCCEEDED(hr)) hr = voice->SetOutput(stream, FALSE);
    double t0 = now_ms();
    if (SUCCEEDED(hr)) hr = voice->SetVoice(token);
    double t_voice = now_ms() - t0;
    if (FAILED(hr)) {
        printf("cannot set the voice up: 0x%08lx\n", (unsigned long)hr);
        return 1;
    }
    if ((a = arg_after(argc, argv, L"-rate"))) voice->SetRate(_wtoi(a));
    if ((a = arg_after(argc, argv, L"-volume"))) voice->SetVolume((USHORT)_wtoi(a));
    if (events)
        voice->SetInterest(SPFEI(SPEI_WORD_BOUNDARY) | SPFEI(SPEI_SENTENCE_BOUNDARY) | SPFEI(SPEI_TTS_BOOKMARK) |
                               SPFEI(SPEI_START_INPUT_STREAM) | SPFEI(SPEI_END_INPUT_STREAM),
                           SPFEI(SPEI_WORD_BOUNDARY) | SPFEI(SPEI_SENTENCE_BOUNDARY) | SPFEI(SPEI_TTS_BOOKMARK) |
                               SPFEI(SPEI_START_INPUT_STREAM) | SPFEI(SPEI_END_INPUT_STREAM));
    else
        voice->SetInterest(0, 0);
    printf("voice set in %.1f ms\n", t_voice);

    int result = 0;
    for (int i = 0; i < repeat; i++) {
        g_mem.reset();
        double start = now_ms();
        if (cancel_ms >= 0 || skip_ms >= 0) {
            hr = voice->Speak(text, flags | SPF_ASYNC, NULL);
            while (SUCCEEDED(hr) && g_mem.writes == 0 && now_ms() - start < 5000) Sleep(0);
            double first = g_mem.first_ms - start;
            Sleep((DWORD)(cancel_ms >= 0 ? cancel_ms : skip_ms));
            if (cancel_ms >= 0) {
                LONG before = g_mem.size;
                double c0 = now_ms();
                hr = voice->Speak(NULL, SPF_PURGEBEFORESPEAK, NULL);
                double c1 = now_ms();
                voice->WaitUntilDone(5000);
                printf("first audio %.2f ms; stop asked after %.1f ms of audio; stop took %.2f ms; "
                       "%.1f ms of audio came after the stop was asked\n",
                       first, before / 2.0 * 1000.0 / hz, c1 - c0, (g_mem.size - before) / 2.0 * 1000.0 / hz);
            } else {
                ULONG skipped = 0;
                wchar_t type[] = L"SENTENCE";
                LONG before = g_mem.size;
                double c0 = now_ms();
                hr = voice->Skip(type, skip_n, &skipped);
                double c1 = now_ms();
                voice->WaitUntilDone(60000);
                printf("first audio %.2f ms; skip of %d asked after %.1f ms of audio: result 0x%08lx, skipped %lu, "
                       "took %.2f ms; %.1f ms of audio in all\n",
                       first, skip_n, before / 2.0 * 1000.0 / hz, (unsigned long)hr, (unsigned long)skipped,
                       c1 - c0, g_mem.size / 2.0 * 1000.0 / hz);
            }
        } else {
            hr = voice->Speak(text, flags, NULL);
            double done = now_ms();
            printf("result 0x%08lx; first audio after %.2f ms; all %.1f ms of audio after %.1f ms; %ld writes\n",
                   (unsigned long)hr, g_mem.writes ? g_mem.first_ms - start : -1.0, g_mem.size / 2.0 * 1000.0 / hz,
                   done - start, (long)g_mem.writes);
        }
        if (FAILED(hr)) result = 1;
        if (events) print_events(voice, hz);
    }
    if (wav) write_wav(wav, g_mem.data, g_mem.size, hz);
    voice->Release();
    stream->Release();
    token->Release();
    return result;
}

int wmain(int argc, wchar_t **argv)
{
    int r = 2;
    if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) return 1;
    if (argc >= 2) {
        if (_wcsicmp(argv[1], L"list") == 0) r = cmd_list(argc, argv);
        else if (_wcsicmp(argv[1], L"speak") == 0) r = cmd_speak(argc, argv);
        else if (_wcsicmp(argv[1], L"devreg") == 0) r = cmd_devreg(argc, argv);
        else if (_wcsicmp(argv[1], L"devunreg") == 0) r = cmd_devunreg(argc, argv);
    }
    if (r == 2)
        puts("usage: sapi_probe list [part of a name]\n"
             "       sapi_probe speak (-v <part of a voice name> | -t <test voice> | -id <token id>)\n"
             "                  (-text \"...\" | -file <UTF-8 file>) [-xml] [-rate n] [-volume n] [-hz n]\n"
             "                  [-wav <file>] [-events] [-repeat n] [-cancel ms] [-skip ms n]\n"
             "       sapi_probe devreg <class id> <engine dll> <test voice> <language id> [Key=number ...]\n"
             "       sapi_probe devunreg <class id> <test voice>");
    CoUninitialize();
    return r;
}
