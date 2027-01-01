// Leitura de texto (OCR) do próprio Windows, sem internet.
// O compilador não traz os cabeçalhos desta parte; as chamadas são feitas pela posição na tabela de cada objeto.
#pragma once
#include <hstring.h>

namespace ocr {
static const GUID IID_Motor = {0x5bffa85a, 0x3384, 0x3540, {0x99, 0x40, 0x69, 0x91, 0x20, 0xd4, 0x28, 0xa8}};
static const GUID IID_Foto = {0xdf0385db, 0x672f, 0x4a9d, {0x80, 0x6e, 0xc2, 0x44, 0x2f, 0x34, 0x3e, 0x86}};
static const GUID IID_FabBuf = {0x71af914d, 0xc10f, 0x484b, {0xbc, 0x50, 0x14, 0xbc, 0x62, 0x3b, 0x3a, 0x27}};
static const GUID IID_Bytes = {0x905a0fef, 0xbc53, 0x11df, {0x8c, 0x49, 0x00, 0x1e, 0x4f, 0xc6, 0x86, 0xda}};
static const GUID IID_Info = {0x00000036, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};

template <class... A> static HRESULT ch(IUnknown *o, int i, A... a) {
    return (*(HRESULT(WINAPI ***)(IUnknown *, A...))o)[i](o, a...);
}

struct P {
    IUnknown *p = nullptr;

    ~P() {
        if (p)
            p->Release();
    }

    P() = default;
    P(const P &) = delete;
    P &operator=(const P &) = delete;

    IUnknown **operator&() {
        return &p;
    }

    operator IUnknown *() const {
        return p;
    }
};

struct Rt { // funções carregadas só quando alguém pede para ler texto
    HMODULE m = LoadLibraryW(L"combase.dll");
    HRESULT(WINAPI *fab)(HSTRING, REFIID, void **) = (decltype(fab))(void *)GetProcAddress(m, "RoGetActivationFactory");
    HRESULT(WINAPI *cria)(LPCWSTR, UINT32, HSTRING *) = (decltype(cria))(void *)GetProcAddress(m,
                                                                                               "WindowsCreateString");
    HRESULT(WINAPI *apaga)(HSTRING) = (decltype(apaga))(void *)GetProcAddress(m, "WindowsDeleteString");
    PCWSTR(WINAPI *cru)(HSTRING, UINT32 *) = (decltype(cru))(void *)GetProcAddress(m, "WindowsGetStringRawBuffer");

    bool ok() const {
        return fab && cria && apaga && cru;
    }

    bool pega(const wchar_t *n, REFIID id, P &o) {
        HSTRING h = nullptr;
        if (FAILED(cria(n, (UINT32)wcslen(n), &h)))
            return false;
        HRESULT r = fab(h, id, (void **)&o);
        apaga(h);
        return SUCCEEDED(r) && o;
    }
};

struct Palavra {
    float x, y, w, h;
    std::wstring s;
};

// px: imagem BGRA. Devolve 1 leu, 0 não há texto, -2 imagem maior que o limite, -1 o Windows não tem leitor disponível.
static int le(const DWORD *px, int w, int h, std::wstring &saida, int *limite) {
    Rt rt;
    if (!rt.ok())
        return -1;
    P fm, ff, fb, motor, buf, by, foto, op, inf, res, lin;
    UINT32 mx = 0;
    if (!rt.pega(L"Windows.Media.Ocr.OcrEngine", IID_Motor, fm) ||
        !rt.pega(L"Windows.Graphics.Imaging.SoftwareBitmap", IID_Foto, ff) ||
        !rt.pega(L"Windows.Storage.Streams.Buffer", IID_FabBuf, fb))
        return -1;
    if (FAILED(ch(fm, 10, &motor)) || !motor)
        return -1;
    ch(fm, 6, &mx);
    if (!mx)
        mx = 2600;
    *limite = (int)mx;
    if ((UINT32)std::max(w, h) > mx)
        return -2;
    UINT32 n = (UINT32)w * h * 4;
    BYTE *b = nullptr;
    if (FAILED(ch(fb, 6, n, &buf)) || !buf || FAILED(buf.p->QueryInterface(IID_Bytes, (void **)&by)) ||
        FAILED(ch(by, 3, &b)) || !b)
        return -1;
    memcpy(b, px, n);
    if (FAILED(ch(buf, 8, n)) || FAILED(ch(ff, 9, (IUnknown *)buf, (INT32)87, (INT32)w, (INT32)h, &foto)) || !foto)
        return -1;
    if (FAILED(ch(motor, 6, (IUnknown *)foto, &op)) || !op || FAILED(op.p->QueryInterface(IID_Info, (void **)&inf)))
        return -1;
    INT32 st = 0;
    for (int i = 0; i < 2000 && SUCCEEDED(ch(inf, 7, &st)) && st == 0; i++)
        Sleep(5);
    if (st != 1 || FAILED(ch(op, 8, &res)) || !res || FAILED(ch(res, 6, &lin)) || !lin)
        return -1;
    // o Windows devolve as linhas fora de ordem: junta as palavras por altura e ordena da esquerda para a direita
    std::vector<Palavra> v;
    UINT32 nl = 0;
    ch(lin, 7, &nl);
    for (UINT32 i = 0; i < nl; i++) {
        P l, pal;
        UINT32 np = 0;
        if (FAILED(ch(lin, 6, i, &l)) || !l || FAILED(ch(l, 6, &pal)) || !pal)
            continue;
        ch(pal, 7, &np);
        for (UINT32 k = 0; k < np; k++) {
            P q;
            float r[4] = {};
            HSTRING t = nullptr;
            if (FAILED(ch(pal, 6, k, &q)) || !q)
                continue;
            ch(q, 6, (float *)r);
            if (FAILED(ch(q, 7, &t)))
                continue;
            UINT32 c = 0;
            PCWSTR z = rt.cru(t, &c);
            v.push_back({r[0], r[1], r[2], r[3], std::wstring(z, c)});
            rt.apaga(t);
        }
    }
    if (v.empty())
        return 0;
    std::stable_sort(v.begin(), v.end(),
                     [](const Palavra &a, const Palavra &b) { return a.y + a.h / 2 < b.y + b.h / 2; });
    for (size_t i = 0; i < v.size();) {
        size_t j = i + 1;
        float cy = v[i].y + v[i].h / 2, al = v[i].h;
        while (j < v.size() && v[j].y + v[j].h / 2 - cy < std::max(al, v[j].h) * .5f) {
            al = std::max(al, v[j].h);
            j++;
        }
        std::stable_sort(v.begin() + i, v.begin() + j, [](const Palavra &a, const Palavra &b) { return a.x < b.x; });
        if (i)
            saida += L"\r\n";
        for (size_t k = i; k < j; k++) {
            if (k > i && v[k].x - (v[k - 1].x + v[k - 1].w) > al * .12f)
                saida += L' ';
            saida += v[k].s;
        }
        i = j;
    }
    return 1;
}
} // namespace ocr
