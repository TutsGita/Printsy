// Editor: abre a cada captura e fecha no fim, devolvendo toda a memória ao Windows.
// Também atende /atalho (trocar a tecla) e /pasta (abrir a pasta dos prints).
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <math.h>
#include <wchar.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "comum.h"
#include "arte.h"
#include "ler.h"
using std::vector;
using std::wstring;
namespace G = Gdiplus;

// a ordem destes números é a ordem dos ícones em design/gerar_arte.py
enum {
    F_TEXTO,
    F_SETA,
    F_LINHA,
    F_CAIXA,
    F_CANETA,
    F_MARCAR,
    F_NUM,
    F_TARJA,
    F_BLUR,
    F_MOVER,
    F_CIRC,
    F_NOTA,
    B_COR,
    B_DESF,
    B_REF,
    B_LER,
    B_FIXAR,
    B_OBS,
    B_MOLD,
    B_ESP,
    B_GOTA,
    B_SALVAR,
    B_COPIAR,
    B_PASTA,
    B_ALCA,
    NBOT
};

static const wchar_t *DICAS[] = {L"Texto (T). Clique de novo para pôr fundo",
                                 L"Seta (A). Clique de novo para linha",
                                 L"Linha (L). Clique de novo para seta",
                                 L"Caixa (R). Clique de novo para círculo",
                                 L"Caneta (P)",
                                 L"Marca-texto (M)",
                                 L"Numerar passos (N)",
                                 L"Esconder com tarja (X). Clique de novo para blur",
                                 L"Esconder com blur (B). Clique de novo para tarja",
                                 L"Mover (V). Arraste no vazio para selecionar várias; Alt duplica",
                                 L"Círculo (C). Clique de novo para caixa",
                                 L"Nota adesiva (S)",
                                 L"Cor e tamanho (roda do mouse)",
                                 L"Desfazer (Ctrl+Z)",
                                 L"Refazer (Ctrl+Y)",
                                 L"Copiar o texto da imagem (E)",
                                 L"Fixar na tela (F)",
                                 L"Enviar para o Obsidian (O)",
                                 L"Moldura (G)",
                                 L"Espaço em branco em volta (W)",
                                 L"Conta-gotas (I)",
                                 L"Salvar (Ctrl+S)",
                                 L"Copiar imagem (Enter ou Ctrl+C)",
                                 L"Salvar em outra pasta (Ctrl+D)",
                                 L"Arraste para mover a barra"};
static const COLORREF CORES[] = {RGB(0xe0, 0x44, 0x3e), RGB(0xe8, 0x89, 0x3a), RGB(0xe0, 0xb0, 0x3a),
                                 RGB(0x3f, 0xb2, 0x7f), RGB(0x4a, 0x8d, 0xf6), RGB(0x8a, 0x5c, 0xf5),
                                 RGB(0x1e, 0x1e, 0x1e), RGB(255, 255, 255)};
static const COLORREF COR_TARJA = RGB(0x1e, 0x1e, 0x1e), COR_MOLD = RGB(0xe9, 0xe7, 0xef),
                      COR_MARCA = RGB(0xff, 0xd8, 0x4d);

struct Item {
    int id;
    float x, w;
};

static const Item ITENS[] = {{B_ALCA, 2, 18},    {F_MOVER, 22, 34},  {F_TEXTO, 59, 34},   {F_NOTA, 96, 34},
                             {F_SETA, 133, 34},  {F_CAIXA, 170, 34}, {F_CANETA, 207, 34}, {F_MARCAR, 244, 34},
                             {F_NUM, 281, 34},   {F_TARJA, 318, 34}, {B_COR, 368, 74},    {B_DESF, 457, 34},
                             {B_REF, 494, 34},   {B_LER, 544, 34},   {B_FIXAR, 581, 34},  {B_OBS, 618, 34},
                             {B_MOLD, 655, 34},  {B_ESP, 692, 34},   {B_SALVAR, 743, 70}, {B_PASTA, 813, 22},
                             {B_COPIAR, 841, 78}};
static const float SEPS[] = {360, 449, 536, 734};
static const float BARW = 927, BARH = 46, PW = 488, PH = 48;
// cores do visual: cinzas e roxo do tema padrão do Obsidian
static const G::ARGB FUNDO = 0xff1e1e1e, PAINEL = 0xff262626, BOTAO = 0xff363636, LINHA = 0xff3f3f3f,
                     TEXTO = 0xffdadada, APAGADO = 0xffa3a3a3, MORTO = 0xff5c5c5c, ROXO = 0xff8a5cf5,
                     ROXO_CLARO = 0xffb99cff, ROXO_BOTAO = 0xff7040dd, ROXO_SOBRE = 0xff7c4ee4, ALCA = 0xff7a7a7a;

// ---------- imagem em memória ----------
struct Dib {
    HDC dc = nullptr;
    HBITMAP bm = nullptr;
    HGDIOBJ old = nullptr;
    DWORD *px = nullptr;
    int w = 0, h = 0;

    Dib(int W, int H) : w(W), h(H) {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = W;
        bi.bmiHeader.biHeight = -H;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(nullptr);
        bm = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, (void **)&px, nullptr, 0);
        if (bm)
            old = SelectObject(dc, bm);
    }

    ~Dib() {
        if (bm) {
            SelectObject(dc, old);
            DeleteObject(bm);
        }
        if (dc)
            DeleteDC(dc);
    }

    Dib(const Dib &) = delete;
    Dib &operator=(const Dib &) = delete;

    bool ok() const {
        return bm && px;
    }
};

typedef std::shared_ptr<Dib> PDib;

struct Obj {
    int t = 0;
    COLORREF c = 0;
    int tam = 3;
    float e = 1;
    POINT a = {}, b = {};
    vector<POINT> p;
    wstring s;
    PDib img;
    bool fundo = false;
    int larg = 0;
    bool nota = false;
    int altN = 0;
    unsigned id = 0, ga = 0, gb = 0;
    float ua = 0, va = 0, ub = 0, vb = 0;
};

// nota: texto num bloco de largura larg e altura mínima altN; ga/gb: anotação em que o começo/fim da seta está grudado,
// e onde (u,v)
// // larg: largura da linha do texto, fixada ao escrever ou mover

static HWND H;
static HINSTANCE hInst;
static int vx, vy; // canto da área que junta todos os monitores
static PDib foto, fundo, preto;
static vector<Obj> objs;
static vector<vector<Obj>> hist;
static size_t hpos;
static bool temSel;
static RECT sel, mon;
static float esc = 1, bE = 1;
static RECT barra, painel;
static bool painelAberto;
static int ferr = F_TEXTO, varSeta = F_SETA, varEsc = F_TARJA, varCx = F_CAIXA, sobre = -1;
static bool moldura;
static RECT dicaR;
static wstring aviso;
static bool escArmado, txtFundo; // aviso: recado curto embaixo da barra
static int marc = -1;            // anotação escolhida: a recém-feita ou a clicada com Mover
static vector<int> gr;           // várias escolhidas de uma vez (2 ou mais; aí marc=-1)
static vector<Obj> antes, original;
static vector<int> alvo;
static bool vaiDuplicar;
static unsigned ultId; // arraste em andamento
static COLORREF cor = CORES[0];
static int tam = 3;

enum { P_GERAL, P_NOTA, P_MARCA }; // nota e marca-texto têm cor própria

static COLORREF cores[] = {CORES[0], CORES[2], COR_MARCA};
static int paleta = P_GERAL; // dona da cor atual; o valor dela em cores[] só é atualizado na troca
static bool folha;
static PDib fotoOrig;
static RECT selOrig;
static float fK = 1;
static POINT fDe, fPara; // espaço em branco em volta do print

static int paletaDe(int ferramenta, bool nota = false) {
    return nota || ferramenta == F_NOTA ? P_NOTA : ferramenta == F_MARCAR ? P_MARCA : P_GERAL;
}

static void usaCor(int nova) {
    cores[paleta] = cor;
    paleta = nova;
    cor = cores[nova];
}

static void larga() {
    marc = -1;
    gr.clear();
    usaCor(paletaDe(ferr));
}

static void vesteDe(const Obj &o) {
    if (o.t == F_TARJA || o.t == F_BLUR)
        return;
    usaCor(paletaDe(o.t, o.nota));
    cor = o.c;
    tam = o.tam;
    if (o.t == F_TEXTO && !o.nota)
        txtFundo = o.fundo;
} // os controles mostram o estilo da anotação

static vector<int> escolhidas() {
    if (!gr.empty())
        return gr;
    return marc >= 0 ? vector<int>{marc} : vector<int>{};
}

static bool ehArea(int t) {
    return t == F_CAIXA || t == F_CIRC || t == F_BLUR || t == F_TARJA;
}

static bool barLivre, barAntes;
static POINT barP; // o usuário arrastou a barra para barP
static DWORD cliqueT;
static int cliqueI = -1; // para reconhecer dois cliques no texto
static int estiloJunto;  // último ajuste que ainda junta num só desfazer (1=estilo, 2=setas)
static COLORREF corLida = CLR_INVALID;
static int tamLido = -1;
static bool fundoLido;
static HANDLE mutexEd;
static bool fixado;
static wstring arqCofres;

enum { M_NADA, M_SEL, M_REDIM, M_DES, M_MOVOBJ, M_MOVAREA, M_SELTXT, M_ESTICA, M_BARRA, M_LACO };

static bool gota, gotaUsa, gotaCad;
static POINT gotaP;
static vector<COLORREF> pegas; // conta-gotas: usa no desenho? leva ao caderno? e as cores pegas nesta captura
static HWND cad, cadA, cadL;
static wstring cadAss, cadLeg;
static bool cadTem; // caderno: janela, assunto e legenda
static int modo = M_NADA, alca, movIdx;
static POINT p0;
static bool mexeu;
static Obj rasc;
static RECT sel0;
static int edit = -1;
static size_t caret, ancora;
static bool editMudou, piscaOn = true;
static wstring dirApp, ini;
static bool ocupado; // janela do Windows aberta por cima (pasta, aviso)
#ifdef TESTE
static bool tCtrl, tShift, tAlt;
static wstring ultimoErro;
#endif

static bool ctrl() {
#ifdef TESTE
    return tCtrl;
#else
    return GetKeyState(VK_CONTROL) < 0 && !(GetKeyState(VK_MENU) < 0); // AltGr conta como Ctrl+Alt
#endif
}

static bool shift() {
#ifdef TESTE
    return tShift;
#else
    return GetKeyState(VK_SHIFT) < 0;
#endif
}

static bool alt() {
#ifdef TESTE
    return tAlt;
#else
    return GetKeyState(VK_MENU) < 0;
#endif
}

static void erro(const wstring &m) {
#ifdef TESTE
    ultimoErro = m;
#else
    HWND dona = cad ? cad : H;
    ocupado = true;
    if (cad)
        EnableWindow(H, FALSE); // com o caderno aberto, a caixa é dele: o teclado volta para a legenda
    MessageBoxW(dona, m.c_str(), L"Printsy", MB_ICONERROR | MB_TOPMOST);
    if (cad) {
        EnableWindow(H, TRUE);
        SetForegroundWindow(cad);
        SetFocus(cadL);
    }
    ocupado = false;
#endif
}

static int px(float v) {
    return (int)lroundf(v);
}

static RECT norm(POINT a, POINT b) {
    return RECT{std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x), std::max(a.y, b.y)};
}

static bool vazio(const RECT &r) {
    return r.right <= r.left || r.bottom <= r.top;
}

static RECT infla(RECT r, int d) {
    InflateRect(&r, d, d);
    return r;
}

static POINT prende(POINT p, const RECT &r) {
    return POINT{std::clamp(p.x, r.left, r.right - 1), std::clamp(p.y, r.top, r.bottom - 1)};
}

// para áreas: o lado direito e o de baixo entram inteiros (o mouse nunca passa do penúltimo valor)
static POINT prendeArea(POINT p, const RECT &r) {
    return POINT{p.x >= r.right - 1 ? r.right : std::max(p.x, r.left),
                 p.y >= r.bottom - 1 ? r.bottom : std::max(p.y, r.top)};
}

// ---------- configuração ----------
static void garanteIni() { // arquivo em UTF-16, para aceitar pasta com acento
    HANDLE f = CreateFileW(ini.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD n;
        WORD bom = 0xfeff;
        WriteFile(f, &bom, 2, &n, nullptr);
        CloseHandle(f);
    }
}

static wstring lerIni(const wchar_t *s, const wchar_t *k) {
    wchar_t b[1024];
    GetPrivateProfileStringW(s, k, L"", b, 1024, ini.c_str());
    return b;
}

static bool gravaIni(const wchar_t *s, const wchar_t *k, const wstring &v) {
    garanteIni();
    return WritePrivateProfileStringW(s, k, v.c_str(), ini.c_str());
}

static wstring pastaPadrao() {
    wstring p = lerIni(L"pastas", L"padrao");
    if (!p.empty())
        return p;
    PWSTR q = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, 0, nullptr, &q)))
        p = q;
    CoTaskMemFree(q);
    return p + L"\\Printsy";
}

static vector<wstring> recentes() {
    vector<wstring> v;
    for (int i = 1; i <= 5; i++) {
        wstring s = lerIni(L"pastas", (L"recente" + std::to_wstring(i)).c_str());
        if (!s.empty())
            v.push_back(s);
    }
    return v;
}

static void lembraPasta(const wstring &p) {
    vector<wstring> v = recentes();
    v.erase(std::remove_if(v.begin(), v.end(), [&](const wstring &x) { return !lstrcmpiW(x.c_str(), p.c_str()); }),
            v.end());
    v.insert(v.begin(), p);
    if (v.size() > 5)
        v.resize(5);
    for (size_t i = 0; i < v.size(); i++)
        gravaIni(L"pastas", (L"recente" + std::to_wstring(i + 1)).c_str(), v[i]);
}

// ---------- texto ----------
static HFONT fonte(int h, bool forte = true) {
    return CreateFontW(-h, 0, 0, 0, forte ? FW_SEMIBOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                       ANTIALIASED_QUALITY, 0, L"Segoe UI");
}

static int altTexto(const Obj &o) {
    return px((12 + 4 * o.tam) * o.e);
}

struct Medidor { // fonte escolhida numa tela de rascunho, para medir
    HDC dc;
    HFONT f;
    HGDIOBJ old;
    int lh;

    Medidor(const Obj &o) {
        dc = CreateCompatibleDC(nullptr);
        f = fonte(altTexto(o));
        old = SelectObject(dc, f);
        TEXTMETRICW t;
        GetTextMetricsW(dc, &t);
        lh = t.tmHeight;
    }

    ~Medidor() {
        SelectObject(dc, old);
        DeleteObject(f);
        DeleteDC(dc);
    }

    int larg(const wchar_t *s, size_t n) {
        SIZE z = {};
        if (n)
            GetTextExtentPoint32W(dc, s, (int)n, &z);
        return z.cx;
    }
};

struct Linha {
    size_t i, n;
    bool suave;
}; // suave: quebrada pela borda da área, sem Enter

static bool meioPar(const wstring &s, size_t i) {
    return i > 0 && i < s.size() && IS_LOW_SURROGATE(s[i]) && IS_HIGH_SURROGATE(s[i - 1]);
}

static int folga(const Obj &o) {
    return o.nota ? px(14 * o.e) : o.fundo ? px(7 * o.e) : px(3 * o.e);
}

static int folgaV(const Obj &o) {
    return o.nota ? folga(o) : folga(o) / 2;
}

static int largMin(const Obj &o) {
    if (o.nota)
        return o.larg;
    return std::min(altTexto(o) * 6, std::max(20, (int)(sel.right - sel.left) - 2 * folga(o)));
}

static vector<Linha> linhas(const Obj &o) {
    Medidor m(o);
    const wstring &s = o.s;
    int lim = o.larg > 0 ? o.larg : largMin(o);
    vector<Linha> v;
    size_t i = 0;
    for (;;) {
        size_t j = s.find(L'\n', i), fim = j == wstring::npos ? s.size() : j;
        do {
            INT cabe = 0;
            SIZE z;
            size_t n = fim - i;
            if (n)
                GetTextExtentExPointW(m.dc, s.c_str() + i, (int)n, lim, &cabe, nullptr, &z);
            if ((size_t)cabe >= n) {
                v.push_back({i, n, false});
                i = fim;
                break;
            }
            size_t b = s.rfind(L' ', i + cabe); // volta até o último espaço; palavra maior que a linha é cortada
            n = b != wstring::npos && b >= i ? b - i + 1 : std::max(1, cabe);
            if (meioPar(s, i + n))
                n += n > 1 ? -1 : 1;
            v.push_back({i, n, true});
            i += n;
        } while (i < fim);
        if (j == wstring::npos)
            return v;
        i = j + 1;
    }
}

static size_t fimLinha(const wstring &s, const vector<Linha> &L, size_t k) {
    size_t f = L[k].i + L[k].n;
    if (L[k].suave && k + 1 < L.size()) {
        f--;
        if (meioPar(s, f))
            f--;
    }
    return f;
}

static RECT caixaTexto(const Obj &o) {
    Medidor m(o);
    int w = 0;
    auto L = linhas(o);
    for (auto &l : L) {
        size_t n = l.n;
        if (l.suave && n && o.s[l.i + n - 1] == L' ')
            n--;
        w = std::max(w, m.larg(o.s.c_str() + l.i, n));
    }
    int h = m.lh * (int)L.size();
    if (o.nota) {
        w = o.larg;
        h = std::max(h, o.altN);
    }
    return RECT{o.a.x, o.a.y, o.a.x + w, o.a.y + h};
}

static POINT posCaret(const Obj &o, size_t c, int *lh = nullptr) {
    Medidor m(o);
    if (lh)
        *lh = m.lh;
    auto L = linhas(o);
    int k = 0;
    for (size_t i = 0; i < L.size(); i++)
        if (c >= L[i].i)
            k = (int)i;
    return POINT{o.a.x + m.larg(o.s.c_str() + L[k].i, c - L[k].i), o.a.y + k * m.lh};
}

static size_t acertaCaret(const Obj &o, POINT p) {
    Medidor m(o);
    auto L = linhas(o);
    int k = std::clamp((int)floorf((float)(p.y - o.a.y) / m.lh), 0, (int)L.size() - 1);
    size_t best = 0;
    int bd = INT_MAX;
    size_t u = fimLinha(o.s, L, k) - L[k].i;
    for (size_t j = 0; j <= u; j++) {
        if (meioPar(o.s, L[k].i + j))
            continue;
        int d = abs(o.a.x + m.larg(o.s.c_str() + L[k].i, j) - (int)p.x);
        if (d < bd) {
            bd = d;
            best = j;
        }
    }
    return L[k].i + best;
}

static void ajusta(Obj &o) { // mantém o texto dentro da área enquanto couber
    if (o.t != F_TEXTO)
        return;
    int f = folga(o);
    o.a.x = std::max((LONG)sel.left + f, std::min(o.a.x, (LONG)sel.right - largMin(o) - f));
    if (!o.nota)
        o.larg = std::max(largMin(o), (int)(sel.right - o.a.x) - f);
    RECT r = caixaTexto(o);
    if (r.bottom + folgaV(o) > sel.bottom)
        o.a.y -= r.bottom + folgaV(o) - sel.bottom;
    o.a.y = std::max(o.a.y, (LONG)sel.top + folgaV(o));
}

// ---------- blur ----------
static PDib desfoca(RECT r, int raio) {
    RECT t = {0, 0, foto->w, foto->h};
    if (!IntersectRect(&r, &r, &t))
        return nullptr;
    int w = r.right - r.left, h = r.bottom - r.top;
    auto d = std::make_shared<Dib>(w, h);
    if (!d->ok())
        return nullptr;
    GdiFlush();
    for (int y = 0; y < h; y++)
        memcpy(d->px + (size_t)y * w, foto->px + (size_t)(y + r.top) * foto->w + r.left, (size_t)w * 4);
    vector<DWORD> tmp(std::max(w, h));
    auto passa = [&](DWORD *p, int n, int st) { // média móvel; repetida três vezes fica igual a um blur suave
        int R = std::min(raio, n - 1);
        if (R < 1)
            return;
        unsigned a = 0, b = 0, c = 0;
        int q = 2 * R + 1;
        auto at = [&](int i) {
            return p[(size_t)std::clamp(i, 0, n - 1) * st];
        };
        for (int i = -R; i <= R; i++) {
            DWORD v = at(i);
            a += v & 255;
            b += v >> 8 & 255;
            c += v >> 16 & 255;
        }
        for (int i = 0; i < n; i++) {
            tmp[i] = a / q | (b / q) << 8 | (c / q) << 16;
            DWORD s = at(i - R), e = at(i + R + 1);
            a += (e & 255) - (s & 255);
            b += (e >> 8 & 255) - (s >> 8 & 255);
            c += (e >> 16 & 255) - (s >> 16 & 255);
        }
        for (int i = 0; i < n; i++)
            p[(size_t)i * st] = tmp[i];
    };
    for (int k = 0; k < 3; k++) {
        for (int y = 0; y < h; y++)
            passa(d->px + (size_t)y * w, w, 1);
        for (int x = 0; x < w; x++)
            passa(d->px + x, h, w);
    }
    return d;
}

static int raioBlur(const Obj &o) {
    return std::clamp((int)std::min(labs(o.b.x - o.a.x), labs(o.b.y - o.a.y)) / 4, px(16 * o.e), px(40 * o.e));
} // sempre forte; cresce com a área, para cobrir letra grande

// ---------- desenho das anotações ----------
static G::Color argb(COLORREF c, BYTE a = 255) {
    return G::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

static float traco(const Obj &o) {
    return o.t == F_MARCAR ? (10 + 4 * o.tam) * o.e : (1 + o.tam) * o.e;
}

static int brilho(int r, int g, int b) { // de 0 a 255
    return (r * 299 + g * 587 + b * 114) / 1000;
}

static bool claro(COLORREF c, int limite = 128) { // a partir daqui a letra escura tem mais contraste que a branca
    return brilho(GetRValue(c), GetGValue(c), GetBValue(c)) >= limite;
}

static void escreve(G::Graphics &g, const wchar_t *s, float x, float y, float sz, G::ARGB c, bool centro = true,
                    int estilo = G::FontStyleRegular);
static void prepara(G::Graphics &g);
static void bloco(G::Graphics &g, float x, float y, float w, float h, float r, G::ARGB c, G::ARGB borda = 0);

static COLORREF corLetra(const Obj &o) {
    return !o.fundo ? o.c : claro(o.c) ? RGB(0x1e, 0x1e, 0x1e) : RGB(255, 255, 255);
}

static void sombra(G::Graphics &g, float x, float y, float w, float h, float r, int n);
static void arredonda(G::GraphicsPath &p, float x, float y, float w, float h, float r);

// seta cheia: nasce fina, engrossa até o pescoço e termina numa ponta fechada
static void caminhoSeta(G::GraphicsPath &p, G::PointF a, G::PointF b, float w) {
    float dx = b.X - a.X, dy = b.Y - a.Y, comp = std::max(1.f, hypotf(dx, dy));
    float ponta = std::min(w * 5.2f, comp * .8f), k = ponta / 5.2f, ux = dx / comp, uy = dy / comp;
    auto em = [&](float recuo, float lado) { // distância até a ponta e afastamento do eixo
        return G::PointF(b.X - ux * recuo - uy * lado, b.Y - uy * recuo + ux * lado);
    };
    float gola = ponta * .82f;
    G::PointF q[] = {em(comp, k * .28f),   em(gola, k * .72f),  em(ponta, k * 2.5f), b,
                     em(ponta, -k * 2.5f), em(gola, -k * .72f), em(comp, -k * .28f)};
    p.AddPolygon(q, 7);
}

// risco à mão livre em curva, sem o serrilhado de cada ponto do mouse
static void caminhoRisco(G::GraphicsPath &p, const Obj &o, int ox, int oy) {
    vector<G::PointF> q;
    for (size_t i = 0; i < o.p.size(); i++) {
        G::PointF v((float)(o.p[i].x - ox), (float)(o.p[i].y - oy));
        bool fim = i + 1 == o.p.size();
        if (fim && q.size() > 1 && hypotf(v.X - q.back().X, v.Y - q.back().Y) < 3 * o.e)
            q.pop_back();
        if (fim || q.empty() || hypotf(v.X - q.back().X, v.Y - q.back().Y) >= 3 * o.e)
            q.push_back(v);
    }
    if (q.size() == 1)
        q.push_back({q[0].X + .1f, q[0].Y});
    p.AddCurve(q.data(), (int)q.size());
}

static void arredondaPontas(G::Pen &p) {
    p.SetLineJoin(G::LineJoinRound);
    p.SetStartCap(G::LineCapRound);
    p.SetEndCap(G::LineCapRound);
}

// sombra leve: três contornos fracos, um pouco abaixo da forma
static void sombraDe(G::Graphics &g, const G::GraphicsPath &p, float w, float e) {
    G::GraphicsState st = g.Save();
    g.TranslateTransform(0, 1.5f * e);
    for (float a : {1.5f, 3.f, 5.f}) {
        G::Pen c(G::Color(20, 0, 0, 0), w + a * e);
        arredondaPontas(c);
        g.DrawPath(&c, &p);
    }
    g.Restore(st);
}

static float contorno(const Obj &o) {
    return std::max(3.f, altTexto(o) * .2f);
}

static int sombraTexto(const Obj &o) { // alcance da sombra da nota e do texto com fundo
    return px((o.nota ? 9 : 4) * o.e);
}

static RECT limites(const Obj &o) { // onde se clica; contorno e sombra passam um pouco disso
    if (o.t == F_TEXTO)
        return infla(caixaTexto(o), folga(o) + (o.nota ? 0 : 2));
    if (o.t == F_NUM) {
        int r = px((12 + 2 * o.tam) * o.e) + 3;
        return RECT{o.b.x - r, o.b.y - r, o.b.x + r, o.b.y + r};
    }
    RECT r = norm(o.a, o.b);
    for (auto &q : o.p) {
        r.left = std::min(r.left, q.x);
        r.right = std::max(r.right, q.x);
        r.top = std::min(r.top, q.y);
        r.bottom = std::max(r.bottom, q.y);
    }
    if (o.t == F_TARJA || o.t == F_BLUR)
        return infla(r, 2);
    if (o.t == F_SETA) { // justa na ponta e na cauda: folga igual dos dois lados atrapalha o laço perto da borda
        G::GraphicsPath p;
        G::Rect c;
        caminhoSeta(p, G::PointF((float)o.a.x, (float)o.a.y), G::PointF((float)o.b.x, (float)o.b.y), traco(o));
        p.GetBounds(&c);
        return infla(RECT{c.X, c.Y, c.GetRight(), c.GetBottom()}, 3);
    }
    return infla(r, px(traco(o) * .5f) + 3);
}

// marca-texto de verdade: no claro, tinge o papel e preserva a letra; no escuro, acende o fundo
static void realca(HDC dc, int ox, int oy, const Obj &o) {
    DIBSECTION ds;
    if (!GetObjectW(GetCurrentObject(dc, OBJ_BITMAP), sizeof ds, &ds) || !ds.dsBm.bmBits)
        return;
    float w = traco(o);
    G::GraphicsPath p;
    G::Pen caneta(G::Color(255, 255, 255), w);
    caneta.SetLineJoin(G::LineJoinRound);
    RECT caixa = {o.p[0].x, o.p[0].y, o.p[0].x, o.p[0].y};
    for (auto &q : o.p)
        caixa = {std::min(caixa.left, q.x), std::min(caixa.top, q.y), std::max(caixa.right, q.x),
                 std::max(caixa.bottom, q.y)};
    bool toque = std::max(caixa.right - caixa.left, caixa.bottom - caixa.top) < w / 2; // vira marca quadrada
    if (toque)
        p.AddRectangle(G::RectF((caixa.left + caixa.right - w) / 2, (caixa.top + caixa.bottom - w) / 2, w, w));
    else
        caminhoRisco(p, o, 0, 0);
    G::Rect alcance; // a curva pode passar além dos pontos do mouse
    p.GetBounds(&alcance, nullptr, &caneta);
    RECT r = infla(RECT{alcance.X, alcance.Y, alcance.GetRight(), alcance.GetBottom()}, 1),
         tela = {ox, oy, ox + ds.dsBm.bmWidth, oy + ds.dsBm.bmHeight};
    RECT corte; // respeita a borda da área, como o resto do desenho
    GetClipBox(dc, &corte);
    OffsetRect(&corte, ox, oy);
    if (!IntersectRect(&r, &r, &tela) || !IntersectRect(&r, &r, &corte))
        return;
    Dib m(r.right - r.left, r.bottom - r.top);
    if (!m.ok())
        return;
    {
        G::Graphics g(m.dc);
        g.SetSmoothingMode(G::SmoothingModeAntiAlias);
        g.TranslateTransform((float)-r.left, (float)-r.top);
        G::SolidBrush b(G::Color(255, 255, 255));
        if (toque)
            g.FillPath(&b, &p);
        else
            g.DrawPath(&caneta, &p);
    }
    GdiFlush();
    // claro ou escuro? decide pela foto ao longo do risco inteiro, para não mudar conforme o pedaço redesenhado
    int soma = 0, n = 0;
    for (auto &q : o.p)
        for (int d : {-1, 0, 1}) {
            POINT v = prende({q.x, q.y + px(d * w / 3)}, RECT{0, 0, foto->w, foto->h});
            DWORD cor1 = foto->px[(size_t)v.y * foto->w + v.x];
            soma += brilho(cor1 >> 16 & 255, cor1 >> 8 & 255, cor1 & 255);
            n++;
        }
    bool noEscuro = soma < n * 110;
    int c[] = {GetBValue(o.c), GetGValue(o.c), GetRValue(o.c)};
    int maior = std::max({c[0], c[1], c[2], 1}), menor = std::min({c[0], c[1], c[2]});
    if (maior - menor > 24)
        for (int &v : c)
            v = v * 255 / maior; // tinta viva
    int luz = brilho(c[2], c[1], c[0]);
    for (int &v : c) // clareia até a letra continuar legível
        v = noEscuro ? v * 45 / 100 : luz < 200 ? v + (255 - v) * (200 - luz) / (255 - luz) : v;
    DWORD *fundoPx = (DWORD *)ds.dsBm.bmBits;
    for (int y = 0; y < m.h; y++)
        for (int x = 0; x < m.w; x++) {
            int a = m.px[(size_t)y * m.w + x] & 255;
            if (!a)
                continue;
            BYTE *v = (BYTE *)&fundoPx[(size_t)(y + r.top - oy) * ds.dsBm.bmWidth + x + r.left - ox];
            for (int k = 0; k < 3; k++) {
                int alvo = noEscuro ? 255 - (255 - v[k]) * (255 - c[k]) / 255 : v[k] * c[k] / 255;
                v[k] = (BYTE)(v[k] + (alvo - v[k]) * a / 255);
            }
        }
}

// contorno das letras, para o texto não sumir em cima de outra coisa
static void contornaTexto(HDC dc, int ox, int oy, const Obj &o, int altLinha) {
    BeginPath(dc);
    int y = o.a.y - oy;
    for (auto &l : linhas(o)) {
        TextOutW(dc, o.a.x - ox, y, o.s.c_str() + l.i, (int)l.n);
        y += altLinha;
    }
    EndPath(dc);
    int n = GetPath(dc, nullptr, nullptr, 0);
    if (n > 0) {
        vector<POINT> q(n);
        vector<BYTE> tipo(n);
        GetPath(dc, q.data(), tipo.data(), n);
        vector<G::Point> v;
        for (int i = 0; i < n; i++) {
            v.push_back({q[i].x, q[i].y});
            int t = tipo[i] & ~PT_CLOSEFIGURE;
            tipo[i] = (BYTE)((t == PT_MOVETO   ? G::PathPointTypeStart
                              : t == PT_LINETO ? G::PathPointTypeLine
                                               : G::PathPointTypeBezier) |
                             (tipo[i] & PT_CLOSEFIGURE ? G::PathPointTypeCloseSubpath : 0));
        }
        G::GraphicsPath p(v.data(), tipo.data(), n);
        G::Graphics g(dc);
        g.SetSmoothingMode(G::SmoothingModeAntiAlias);
        float w = contorno(o);
        G::Pen c(G::Color(claro(o.c, 171) ? 0xff1e1e1e : 0xffffffff), w);
        arredondaPontas(c);
        G::Pen s(G::Color(45, 0, 0, 0), w + 2 * o.e); // uma camada só: letra tem muita curva
        arredondaPontas(s);
        g.TranslateTransform(0, o.e);
        g.DrawPath(&s, &p);
        g.ResetTransform();
        g.DrawPath(&c, &p);
    }
    AbortPath(dc);
}

static void desenhaTexto(HDC dc, int ox, int oy, const Obj &o) {
    HFONT f = fonte(altTexto(o));
    HGDIOBJ old = SelectObject(dc, f);
    TEXTMETRICW t;
    GetTextMetricsW(dc, &t);
    SetBkMode(dc, TRANSPARENT);
    if (o.nota || (o.fundo && !o.s.empty())) {
        RECT r = caixaTexto(o);
        float fh = (float)folga(o), fv = o.nota ? fh : fh / 2;
        float x = r.left - ox - fh, y = r.top - oy - fv, w = r.right - r.left + 2 * fh, h = r.bottom - r.top + 2 * fv;
        G::Graphics g(dc);
        prepara(g);
        sombra(g, x, y, w, h, 5 * o.e, sombraTexto(o));
        bloco(g, x, y, w, h, 5 * o.e, argb(o.c).GetValue());
    } else if (!o.s.empty())
        contornaTexto(dc, ox, oy, o, t.tmHeight);
    SetTextColor(dc, corLetra(o));
    int y = o.a.y - oy;
    for (auto &l : linhas(o)) {
        TextOutW(dc, o.a.x - ox, y, o.s.c_str() + l.i, (int)l.n);
        y += t.tmHeight;
    }
    SelectObject(dc, old);
    DeleteObject(f);
}

static void desenhaNumero(G::Graphics &g, int ox, int oy, const Obj &o, int num) {
    float r = (12 + 2 * o.tam) * o.e, cx = (float)(o.b.x - ox), cy = (float)(o.b.y - oy);
    G::ARGB letra = claro(o.c) ? 0xff1e1e1e : 0xffffffff;
    G::GraphicsPath p;
    p.AddEllipse(cx - r, cy - r, 2 * r, 2 * r);
    G::SolidBrush b(argb(o.c));
    G::Pen borda(G::Color(letra), std::max(1.5f, r * .1f));
    sombraDe(g, p, borda.GetWidth(), o.e);
    g.FillPath(&b, &p);
    g.DrawPath(&borda, &p);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);
    wchar_t s[8];
    wsprintfW(s, L"%d", num);
    bool tres = num > 99;
    escreve(g, s, cx, cy - r * (tres ? .6f : .78f), r * (tres ? .85f : 1.15f), letra, true, G::FontStyleBold);
}

static void desenhaObj(HDC dc, int ox, int oy, const Obj &o, int num) {
    if (o.t == F_BLUR)
        return;
    if (o.t == F_TEXTO)
        return desenhaTexto(dc, ox, oy, o);
    if (o.t == F_MARCAR)
        return realca(dc, ox, oy, o);
    RECT r = norm(o.a, o.b);
    OffsetRect(&r, -ox, -oy);
    if (o.t == F_TARJA) { // canto reto de propósito: arredondar deixaria pontos da imagem à mostra
        HBRUSH b = CreateSolidBrush(COR_TARJA);
        FillRect(dc, &r, b);
        DeleteObject(b);
        return;
    }
    G::Graphics g(dc);
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    if (o.t == F_NUM)
        return desenhaNumero(g, ox, oy, o, num);
    float w = traco(o), x = (float)r.left, y = (float)r.top, lw = (float)(r.right - r.left),
          lh = (float)(r.bottom - r.top);
    G::PointF a((float)(o.a.x - ox), (float)(o.a.y - oy)), b((float)(o.b.x - ox), (float)(o.b.y - oy));
    G::GraphicsPath p;
    if (o.t == F_LINHA)
        p.AddLine(a, b);
    else if (o.t == F_SETA)
        caminhoSeta(p, a, b, w * 1.15f);
    else if (o.t == F_CIRC)
        p.AddEllipse(x, y, lw, lh);
    else if (o.t == F_CAIXA)
        arredonda(p, x, y, lw, lh, std::max(.5f, std::min({5 * o.e, lw / 2, lh / 2})));
    else
        caminhoRisco(p, o, ox, oy);
    bool cheia = o.t == F_SETA;
    if (cheia)
        w = 2 * o.e; // só para suavizar as quinas
    sombraDe(g, p, w, o.e);
    G::Pen c(argb(o.c), w);
    arredondaPontas(c);
    if (cheia) {
        G::SolidBrush tinta(argb(o.c));
        g.FillPath(&tinta, &p);
    }
    g.DrawPath(&c, &p);
}

static void desenhaTudo(HDC dc, int ox, int oy, const Obj *extra) {
    auto blur = [&](const Obj &o) {
        if (o.t == F_BLUR && o.img) {
            RECT r = norm(o.a, o.b);
            BitBlt(dc, std::max(0L, r.left) - ox, std::max(0L, r.top) - oy, o.img->w, o.img->h, o.img->dc, 0, 0,
                   SRCCOPY);
        }
    };
    for (auto &o : objs)
        blur(o);
    if (extra)
        blur(*extra); // o blur é da foto; as anotações ficam por cima
    int n = 0;        // o número vem da ordem, então desfazer nunca deixa buraco
    for (auto &o : objs)
        desenhaObj(dc, ox, oy, o, o.t == F_NUM ? ++n : 0);
    if (extra)
        desenhaObj(dc, ox, oy, *extra, n + 1);
}

// ---------- visual ----------
template <class F> static LRESULT pintaJanela(HWND h, F desenha) { // monta fora da tela e mostra de uma vez, sem piscar
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT r;
    GetClientRect(h, &r);
    Dib d(r.right, r.bottom);
    if (d.ok()) {
        desenha(d.dc, r);
        BitBlt(dc, 0, 0, r.right, r.bottom, d.dc, 0, 0, SRCCOPY);
    }
    EndPaint(h, &ps);
    return 0;
}

static void tracejado(HDC dc, int ox, int oy, const RECT &r) { // contorno de anotação escolhida
    G::Graphics g(dc);
    G::Pen a(G::Color(0xffffffff), 1), b(G::Color(ROXO), 1);
    b.SetDashStyle(G::DashStyleDash);
    G::Rect q(r.left - ox, r.top - oy, r.right - r.left, r.bottom - r.top);
    g.DrawRectangle(&a, q);
    g.DrawRectangle(&b, q);
}

static wstring paraMenu(const wstring &s) { // no menu do Windows, & sozinho vira sublinhado
    wstring r;
    for (wchar_t c : s)
        r += c == L'&' ? L"&&" : wstring(1, c);
    return r;
}

static void poli(G::Graphics &g, const float *p, int n, G::Brush *b, G::Pen *pen, bool fecha = true) {
    vector<G::PointF> q;
    for (int i = 0; i < n; i++)
        q.push_back({p[2 * i], p[2 * i + 1]});
    if (b)
        g.FillPolygon(b, q.data(), n);
    if (pen) {
        if (fecha)
            g.DrawPolygon(pen, q.data(), n);
        else
            g.DrawLines(pen, q.data(), n);
    }
}

static void icone(G::Graphics &g, int k, float x, float y, G::Color c) {
    G::Pen p(c, 1.9f);
    p.SetLineJoin(G::LineJoinRound);
    p.SetStartCap(G::LineCapRound);
    p.SetEndCap(G::LineCapRound);
    G::SolidBrush b(c);
    auto st = g.Save();
    g.TranslateTransform(x - 10, y - 10);
    g.ScaleTransform(.83f, .83f);
    for (auto &t : ICONES)
        if (t.icone == k)
            poli(g, ICP + 2 * t.ini, t.n, t.fecha == 2 ? &b : nullptr, &p, t.fecha != 0);
    g.Restore(st);
}

static void escreve(G::Graphics &g, const wchar_t *s, float x, float y, float sz, G::ARGB c, bool centro, int estilo) {
    G::FontFamily ff(L"Segoe UI");
    G::Font f(&ff, sz, estilo, G::UnitPixel);
    G::StringFormat sf(G::StringFormat::GenericTypographic());
    sf.SetAlignment(centro ? G::StringAlignmentCenter : G::StringAlignmentNear);
    G::SolidBrush b{G::Color(c)};
    g.DrawString(s, -1, &f, G::PointF(x, y), &sf, &b);
}

static float largura(G::Graphics &g, const wchar_t *s, float sz) {
    G::FontFamily ff(L"Segoe UI");
    G::Font f(&ff, sz, G::FontStyleRegular, G::UnitPixel);
    G::RectF r;
    g.MeasureString(s, -1, &f, G::PointF(0, 0), G::StringFormat::GenericTypographic(), &r);
    return r.Width;
}

static void prepara(G::Graphics &g) {
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(G::TextRenderingHintAntiAlias);
    g.SetPixelOffsetMode(G::PixelOffsetModeHalf);
}

static void arredonda(G::GraphicsPath &p, float x, float y, float w, float h, float r) {
    float d = 2 * r;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

static void bloco(G::Graphics &g, float x, float y, float w, float h, float r, G::ARGB c, G::ARGB borda) {
    G::GraphicsPath p;
    arredonda(p, x, y, w, h, r);
    G::SolidBrush b{G::Color(c)};
    g.FillPath(&b, &p);
    if (borda) {
        G::Pen q(G::Color(borda), 1);
        g.DrawPath(&q, &p);
    }
}

static void botaoTexto(G::Graphics &g, const RECT &r, const wchar_t *t, G::ARGB c, G::ARGB letra) {
    bloco(g, (float)r.left, (float)r.top, (float)(r.right - r.left), (float)(r.bottom - r.top), 5, c);
    escreve(g, t, (r.left + r.right) / 2.f, r.top + 8.f, 13, letra);
}

static void sombra(G::Graphics &g, float x, float y, float w, float h, float r, int n) {
    for (int i = n; i > 0; i--)
        bloco(g, x - i, y - i + n * .4f, w + 2 * i, h + 2 * i, r + i, (G::ARGB)(70 / n) << 24);
}

static int varia(int id) {
    return id == F_SETA ? varSeta : id == F_CAIXA ? varCx : id == F_TARJA ? varEsc : id;
}

static bool semEstilo() {
    auto cega = [](int t) {
        return t == F_TARJA || t == F_BLUR;
    };
    if (edit >= 0)
        return false;
    auto v = escolhidas();
    if (v.empty())
        return cega(ferr);
    for (int i : v)
        if (i < (int)objs.size() && !cega(objs[i].t))
            return false;
    return true;
} // tarja e blur não usam cor nem tamanho

static bool desligado(int i) {
    return (i == B_COR && semEstilo()) || (i == B_DESF && hpos == 0 && edit < 0) ||
           (i == B_REF && hpos + 1 >= hist.size());
}

static void desenhaBarra(HDC dc, int ox, int oy) {
    G::Graphics g(dc);
    prepara(g);
    g.TranslateTransform((float)barra.left - ox, (float)barra.top - oy);
    g.ScaleTransform(bE, bE);
    sombra(g, 0, 0, BARW, BARH, 8, 8);
    bloco(g, .5f, .5f, BARW - 1, BARH - 1, 8, PAINEL, LINHA);
    G::Pen sep{G::Color(LINHA), 1};
    for (float x : SEPS)
        g.DrawLine(&sep, x, 10.f, x, BARH - 10);
    for (auto &it : ITENS) {
        int i = varia(it.id);
        bool on = i == ferr || (i == B_MOLD && moldura) || (i == B_ESP && folha) || (i == B_COR && painelAberto),
             morto = desligado(i), em = i == sobre && !morto;
        float cx = it.x + it.w / 2;
        if (i == B_ALCA) {
            G::SolidBrush b(G::Color(em || modo == M_BARRA ? TEXTO : ALCA));
            for (int k = 0; k < 6; k++)
                g.FillEllipse(&b, 9 + k % 2 * 5.f, 15.5f + k / 2 * 6.f, 2.6f, 2.6f);
            continue;
        }
        if (i == B_COPIAR) {
            bloco(g, it.x, 7, it.w, 32, 5, em ? ROXO_SOBRE : ROXO_BOTAO);
            escreve(g, L"Copiar", cx, 14, 13, 0xffffffff, true, G::FontStyleBold);
            continue;
        }
        if (i == B_SALVAR || i == B_PASTA) { // um botão só, com duas partes
            auto st = g.Save();
            g.SetClip(G::RectF(it.x, 0, it.w, BARH));
            bool sv = i == B_SALVAR;
            bloco(g, sv ? it.x : it.x - 20, 7, it.w + 20, 32, 5, em ? 0xff454545 : BOTAO);
            g.Restore(st);
            if (sv)
                escreve(g, L"Salvar", cx + 1, 14, 13, TEXTO);
            else {
                G::Pen q(G::Color(TEXTO), 1.5f), l(G::Color(0xff4c4c4c), 1);
                g.DrawLine(&l, it.x, 13.f, it.x, 33.f);
                float v[] = {cx - 4, 21, cx, 25, cx + 4, 21};
                poli(g, v, 3, nullptr, &q, false);
            }
            continue;
        }
        if (on)
            bloco(g, it.x, 6, it.w, 34, 5, 0x388a5cf5);
        else if (em)
            bloco(g, it.x, 6, it.w, 34, 5, BOTAO);
        G::ARGB c = morto ? MORTO : on ? ROXO_CLARO : em ? TEXTO : APAGADO;
        if (i == B_COR) {
            G::SolidBrush b(morto ? G::Color(BOTAO) : argb(cor));
            G::Pen p(G::Color(morto ? MORTO : 0xff6a6a6a), 1), q(G::Color(morto ? MORTO : APAGADO), 1.5f);
            g.FillEllipse(&b, it.x + 9, 15.5f, 15.f, 15.f);
            g.DrawEllipse(&p, it.x + 9, 15.5f, 15.f, 15.f);
            wchar_t n[8];
            wsprintfW(n, L"%d", 12 + 4 * tam);
            escreve(g, n, it.x + 42, 14, 13, morto ? MORTO : TEXTO);
            float v[] = {it.x + 57, 21, it.x + 61, 25, it.x + 65, 21};
            poli(g, v, 3, nullptr, &q, false);
        } else {
            if (i == F_TEXTO && txtFundo) {
                bloco(g, cx - 10, 13, 20, 20, 4, c);
                auto st = g.Save();
                g.TranslateTransform(cx, 23);
                g.ScaleTransform(.68f, .68f);
                icone(g, i, 0, 0, G::Color(PAINEL));
                g.Restore(st);
            } else
                icone(g, i, cx, 23, G::Color(c));
            if (it.id == F_TEXTO || it.id == F_SETA || it.id == F_CAIXA || it.id == F_TARJA) {
                float v[] = {it.x + 31, 33, it.x + 31, 37, it.x + 27, 37};
                G::SolidBrush b{G::Color(c)};
                poli(g, v, 3, &b, nullptr);
            } // canto marcado: tem segunda opção
        }
    }
}

static void desenhaPainel(HDC dc, int ox, int oy) {
    G::Graphics g(dc);
    prepara(g);
    g.TranslateTransform((float)painel.left - ox, (float)painel.top - oy);
    g.ScaleTransform(bE, bE);
    bloco(g, .5f, .5f, PW - 1, PH - 1, 8, PAINEL, LINHA);
    for (int i = 0; i < 8; i++) {
        float x = 26 + i * 32.f;
        G::SolidBrush b(argb(CORES[i]));
        G::Pen p(G::Color(0xff6a6a6a), 1);
        g.FillEllipse(&b, x - 9, 15.f, 18.f, 18.f);
        g.DrawEllipse(&p, x - 9, 15.f, 18.f, 18.f);
        if (CORES[i] == cor) {
            G::Pen q(G::Color(ROXO_CLARO), 1.5f);
            g.DrawEllipse(&q, x - 12.5f, 11.5f, 25.f, 25.f);
        }
    }
    wchar_t n[8];
    wsprintfW(n, L"%d", 12 + 4 * tam);
    escreve(g, L"Tamanho", 280, 16, 12.5f, APAGADO, false);
    escreve(g, n, 391, 14, 14, TEXTO);
    G::Pen p(G::Color(TEXTO), 1.7f);
    g.DrawLine(&p, 351.f, 24.f, 363.f, 24.f);
    g.DrawLine(&p, 418.f, 24.f, 430.f, 24.f);
    g.DrawLine(&p, 424.f, 18.f, 424.f, 30.f);
    bool propria = std::find(CORES, CORES + 8, cor) == CORES + 8;
    icone(g, B_GOTA, 466, 24, G::Color(propria ? ROXO_CLARO : TEXTO));
    if (propria) {
        G::SolidBrush b(argb(cor));
        G::Pen q(G::Color(0xff6a6a6a), 1);
        g.FillEllipse(&b, 470.f, 29.f, 10.f, 10.f);
        g.DrawEllipse(&q, 470.f, 29.f, 10.f, 10.f);
    }
}

static void etiqueta(HDC dc, int ox, int oy, const wchar_t *s, float cx, float cy, float e, float sz) {
    G::Graphics g(dc);
    prepara(g);
    float w = largura(g, s, sz) + 24, h = sz + 13,
          x = std::clamp(cx, mon.left + w * e / 2 + 4, std::max(mon.left + w * e / 2 + 4, mon.right - w * e / 2 - 4));
    g.TranslateTransform(x - ox - w * e / 2, cy - oy - h * e / 2);
    g.ScaleTransform(e, e);
    bloco(g, .5f, .5f, w - 1, h - 1, 5, FUNDO, LINHA);
    escreve(g, s, w / 2, 5, sz, TEXTO);
}

static int margem() {
    return moldura ? px(40 * esc) : 0;
}

// ---------- escolher e mover anotações ----------
static float distSeg(POINT p, POINT a, POINT b) {
    float dx = (float)(b.x - a.x), dy = (float)(b.y - a.y), q = dx * dx + dy * dy,
          u = q > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / q, 0.f, 1.f) : 0;
    return hypotf(p.x - a.x - u * dx, p.y - a.y - u * dy);
}

static float aneis(const Obj &o, POINT p) { // distância até a linha do círculo; negativa por dentro
    float rx = std::max(1.f, labs(o.b.x - o.a.x) / 2.f), ry = std::max(1.f, labs(o.b.y - o.a.y) / 2.f);
    return (hypotf((p.x - (o.a.x + o.b.x) / 2.f) / rx, (p.y - (o.a.y + o.b.y) / 2.f) / ry) - 1) * std::min(rx, ry);
}

static bool atinge(const Obj &o, POINT p, bool dentro) { // dentro: aceita também o miolo da caixa
    RECT r = limites(o);
    if (o.t == F_TEXTO || o.t == F_TARJA || o.t == F_BLUR || o.t == F_NUM)
        return PtInRect(&r, p);
    float d = traco(o) / 2 + 6 * o.e;
    if (o.t == F_LINHA || o.t == F_SETA)
        return distSeg(p, o.a, o.b) <= d;
    if (o.t == F_CIRC) {
        float r = aneis(o, p);
        return dentro ? r <= d : fabsf(r) <= d;
    }
    if (o.t == F_CAIXA) {
        RECT q = norm(o.a, o.b);
        if (dentro)
            return PtInRect(&r, p);
        RECT f = infla(q, px(d)), i = infla(q, -px(d));
        return PtInRect(&f, p) && !(i.right > i.left && i.bottom > i.top && PtInRect(&i, p));
    }
    if (o.p.size() == 1)
        return distSeg(p, o.p[0], o.p[0]) <= d;
    for (size_t k = 1; k < o.p.size(); k++)
        if (distSeg(p, o.p[k - 1], o.p[k]) <= d)
            return true;
    return false;
}

static int objEm(POINT p) {
    for (int passo = 0; passo < 3; passo++)
        for (int i = (int)objs.size() - 1; i >= 0; i--)
            if ((passo == 2) == (objs[i].t == F_BLUR) && atinge(objs[i], p, passo > 0))
                return i; // o blur fica embaixo, então é o último
    return -1;
}

static bool temAlcas(const Obj &o) {
    return o.t == F_SETA || o.t == F_LINHA || ehArea(o.t) || o.nota;
}

static POINT pontoAlca(const Obj &o,
                       int k) { // seta e linha: 1 começo, 2 fim; caixas: 1 esquerda, 2 direita, 4 cima, 8 baixo
    if (o.t == F_SETA || o.t == F_LINHA)
        return k == 1 ? o.a : o.b;
    RECT r = o.nota ? limites(o) : norm(o.a, o.b);
    return POINT{k & 1   ? r.left
                 : k & 2 ? r.right
                         : (r.left + r.right) / 2,
                 k & 4   ? r.top
                 : k & 8 ? r.bottom
                         : (r.top + r.bottom) / 2};
}

static vector<int> alcasDe(const Obj &o) {
    if (!temAlcas(o))
        return {};
    if (o.t == F_SETA || o.t == F_LINHA)
        return {1, 2};
    int mn = px(44 * esc);
    vector<int> v = {5, 6, 9, 10};
    RECT r = o.nota ? limites(o) : norm(o.a, o.b);
    if (r.right - r.left >= mn)
        v.insert(v.end(), {4, 8});
    if (r.bottom - r.top >= mn)
        v.insert(v.end(), {1, 2});
    return v; // pequena demais: só os cantos
}

static int alcaObj(POINT p) {
    if (marc < 0 || marc >= (int)objs.size() || edit >= 0 || !PtInRect(&sel, p))
        return 0;
    int d = px(7 * esc);
    for (int k : alcasDe(objs[marc])) {
        POINT q = pontoAlca(objs[marc], k);
        if (abs(p.x - q.x) <= d && abs(p.y - q.y) <= d)
            return k;
    }
    return 0;
}

static RECT base(const Obj &o) {
    return o.t == F_TEXTO ? limites(o) : norm(o.a, o.b);
}

static int comId(unsigned id) {
    if (id)
        for (size_t i = 0; i < objs.size(); i++)
            if (objs[i].id == id)
                return (int)i;
    return -1;
}

static int alvoDaSeta(POINT p, unsigned eu) { // perto da borda de caixa e círculo, ou em qualquer ponto de texto e nota
    int d = px(12 * esc);
    for (int i = (int)objs.size() - 1; i >= 0; i--) {
        const Obj &o = objs[i];
        if (o.id == eu)
            continue;
        bool sim = false;
        RECT r = base(o);
        if (o.t == F_TEXTO) {
            r = infla(r, d / 2);
            sim = PtInRect(&r, p);
        } else if (o.t == F_CIRC)
            sim = fabsf(aneis(o, p)) <= d;
        else if (o.t == F_CAIXA) {
            RECT f = infla(r, d), q = infla(r, -d);
            sim = PtInRect(&f, p) && !(q.right > q.left && q.bottom > q.top && PtInRect(&q, p));
        }
        if (sim)
            return i;
    }
    return -1;
}

static void gruda(Obj &s, bool fim) {
    POINT p = fim ? s.b : s.a;
    int i = alvoDaSeta(p, s.id);
    unsigned g = 0;
    float u = 0, v = 0;
    if (i >= 0) {
        RECT r = base(objs[i]);
        g = objs[i].id;
        u = (p.x - r.left) / (float)std::max(1L, r.right - r.left);
        v = (p.y - r.top) / (float)std::max(1L, r.bottom - r.top);
    }
    if (fim) {
        s.gb = g;
        s.ub = u;
        s.vb = v;
    } else {
        s.ga = g;
        s.ua = u;
        s.va = v;
    }
}

static void regruda(
    const vector<int> &mov,
    bool moveu = true) { // leva as pontas junto; seta movida sozinha se solta, mas só mudar estilo ou esticar não solta
    auto tem = [&](int i) {
        return std::find(mov.begin(), mov.end(), i) != mov.end();
    };
    for (size_t k = 0; k < objs.size(); k++) {
        Obj &s = objs[k];
        if (s.t != F_SETA)
            continue;
        auto ponta = [&](unsigned &g, float u, float v, POINT &p) {
            if (!g)
                return;
            int i = comId(g);
            if (i < 0 || (moveu && tem((int)k) && !tem(i))) {
                g = 0;
                return;
            }
            if (!tem(i))
                return;
            RECT r = base(objs[i]);
            p = {lroundf(r.left + u * (r.right - r.left)), lroundf(r.top + v * (r.bottom - r.top))};
        };
        ponta(s.ga, s.ua, s.va, s.a);
        ponta(s.gb, s.ub, s.vb, s.b);
    }
}

static void duplica() { // troca alvo pelas cópias
    vector<int> novos;
    vector<std::pair<unsigned, unsigned>> par;
    for (int i : alvo) {
        Obj c = objs[i];
        par.push_back({c.id, ++ultId});
        c.id = ultId;
        objs.push_back(c);
        novos.push_back((int)objs.size() - 1);
    }
    auto troca = [&](unsigned &g) {
        if (!g)
            return;
        for (auto &q : par)
            if (q.first == g) {
                g = q.second;
                return;
            }
        g = 0;
    };
    for (int i : novos) {
        troca(objs[i].ga);
        troca(objs[i].gb);
    }
    alvo = novos;
    if (alvo.size() == 1) {
        gr.clear();
        marc = alvo[0];
    } else {
        marc = -1;
        gr = alvo;
    }
}

static void pega(int i, const vector<int> &quais) {
    movIdx = i;
    alvo = quais;
    original = antes = objs;
    vaiDuplicar = alt();
    modo = M_MOVOBJ;
    SetCapture(H);
}

static bool pegaRecente(POINT p) { // sem trocar de ferramenta
    if (marc < 0 || marc >= (int)objs.size() || edit >= 0 || ferr == F_MOVER || !PtInRect(&sel, p) ||
        !atinge(objs[marc], p, false))
        return false;
    if (objs[marc].t != F_TARJA && objs[marc].t != F_BLUR)
        return true;
    RECT i = infla(norm(objs[marc].a, objs[marc].b), -px(6 * esc));
    return !(
        i.right > i.left && i.bottom > i.top &&
        PtInRect(&i, p)); // só pela borda: um arraste por dentro é outra tarja, e a primeira não pode sair do lugar
}

static POINT alinha(POINT o, POINT p, bool quadrado) { // Shift: linha em passos de 45 graus; caixa quadrada
    int dx = p.x - o.x, dy = p.y - o.y, ax = abs(dx), ay = abs(dy), sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1,
        b = quadrado ? 0 : 1, n;
    if (!quadrado) {
        if (ay * 1000 < ax * 414)
            return POINT{p.x, o.y};
        if (ax * 1000 < ay * 414)
            return POINT{o.x, p.y};
    }
    n = quadrado ? std::max(ax, ay) : (ax + ay) / 2;
    n = std::min(n, (int)(sx > 0 ? sel.right - b - o.x : o.x - sel.left));
    n = std::min(n, (int)(sy > 0 ? sel.bottom - b - o.y : o.y - sel.top));
    return POINT{o.x + sx * n, o.y + sy * n};
}

static void refazBlur(Obj &o) {
    if (o.t == F_BLUR)
        o.img = desfoca(norm(o.a, o.b), raioBlur(o));
}

static void desloca(Obj &o, const Obj &de, int dx, int dy) {
    o.a = {de.a.x + dx, de.a.y + dy};
    o.b = {de.b.x + dx, de.b.y + dy};
    for (size_t k = 0; k < o.p.size(); k++)
        o.p[k] = {de.p[k].x + dx, de.p[k].y + dy};
    refazBlur(o);
}

// ---------- tela inteira ----------
static float centroX(int id) {
    for (auto &it : ITENS)
        if (varia(it.id) == varia(id == F_LINHA ? F_SETA : id == F_BLUR ? F_TARJA : id == F_CIRC ? F_CAIXA : id))
            return it.x + it.w / 2;
    return 0;
}

static wstring codigo(COLORREF c) {
    wchar_t b[10];
    wsprintfW(b, L"#%02X%02X%02X", GetRValue(c), GetGValue(c), GetBValue(c));
    return b;
}

static const PDib &vista() {
    return folha ? fotoOrig : foto;
} // o conta-gotas olha sempre a tela original, mesmo com o espaço em branco ligado

static COLORREF corEm(POINT p) {
    const PDib &f = vista();
    p = prende(p, RECT{0, 0, f->w, f->h});
    DWORD v = f->px[(size_t)p.y * f->w + p.x];
    return RGB((v >> 16) & 255, (v >> 8) & 255, v & 255);
}

static RECT zonaLupa(POINT p) { // ao lado do ponto, sem cobrir, dentro do monitor
    RECT m = mon;
#ifndef TESTE
    MONITORINFO mi = {sizeof mi};
    if (GetMonitorInfoW(MonitorFromPoint(POINT{p.x + vx, p.y + vy}, MONITOR_DEFAULTTONEAREST), &mi)) {
        m = mi.rcMonitor;
        OffsetRect(&m, -vx, -vy);
    }
#endif
    int w = px(292 * esc), h = px(136 * esc), o = px(22 * esc), x = p.x + o, y = p.y + o;
    if (x + w > m.right)
        x = p.x - o - w;
    if (y + h > m.bottom)
        y = p.y - o - h;
    return RECT{x, y, x + w, y + h};
}

static void desenhaLupa(HDC dc, int ox, int oy) {
    RECT z = zonaLupa(gotaP);
    G::Graphics g(dc);
    prepara(g);
    g.TranslateTransform((float)z.left - ox, (float)z.top - oy);
    g.ScaleTransform(esc, esc);
    bloco(g, .5f, .5f, 291, 135, 8, PAINEL, LINHA);
    g.SetSmoothingMode(G::SmoothingModeNone);
    for (int j = 0; j < 13; j++)
        for (int i = 0; i < 13; i++) {
            POINT q = {gotaP.x + i - 6, gotaP.y + j - 6};
            bool dentro = q.x >= 0 && q.y >= 0 && q.x < foto->w && q.y < foto->h;
            G::SolidBrush b(dentro ? argb(corEm(q)) : G::Color(FUNDO));
            g.FillRectangle(&b, 9.5f + i * 9, 9.5f + j * 9, 9.f, 9.f);
        }
    G::Pen a(G::Color(0xff000000), 1), b(G::Color(0xffffffff), 1);
    g.DrawRectangle(&a, 62.5f, 62.5f, 11.f, 11.f);
    g.DrawRectangle(&b, 63.5f, 63.5f, 9.f, 9.f);
    g.SetSmoothingMode(G::SmoothingModeAntiAlias);
    COLORREF c = corEm(gotaP);
    G::SolidBrush f(argb(c));
    G::Pen l(G::Color(0xff6a6a6a), 1);
    g.FillEllipse(&f, 140.f, 14.f, 22.f, 22.f);
    g.DrawEllipse(&l, 140.f, 14.f, 22.f, 22.f);
    escreve(g, codigo(c).c_str(), 170, 14, 16, TEXTO, false, G::FontStyleBold);
    float y = 54;
    for (const wchar_t *d :
         {gotaCad   ? L"Clique leva ao caderno"
          : gotaUsa ? L"Clique usa no desenho"
                    : L"Clique copia o código",
          gotaUsa || gotaCad ? L"Esc volta" : L"Shift usa no desenho", gotaUsa || gotaCad ? L"" : L"Esc volta"}) {
        escreve(g, d, 140, y, 12.5f, APAGADO, false);
        y += 21;
    }
}

static void pinta(HDC dc, int ox, int oy, RECT rc) {
    BitBlt(dc, rc.left - ox, rc.top - oy, rc.right - rc.left, rc.bottom - rc.top, foto->dc, rc.left, rc.top, SRCCOPY);
    if (gota) {
        if (folha)
            BitBlt(dc, rc.left - ox, rc.top - oy, rc.right - rc.left, rc.bottom - rc.top, vista()->dc, rc.left, rc.top,
                   SRCCOPY);
        desenhaLupa(dc, ox, oy);
        return;
    } // a tela limpa, para a cor vista ser a cor pega
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 135, 0};
    auto escuro = [&](LONG l, LONG t, LONG r, LONG b) {
        RECT q = {l, t, r, b};
        if (IntersectRect(&q, &q, &rc))
            AlphaBlend(dc, q.left - ox, q.top - oy, q.right - q.left, q.bottom - q.top, preto->dc, 0, 0, 1, 1, bf);
    };
    int W = foto->w, Al = foto->h;
    if (!temSel && modo != M_SEL) {
        escuro(0, 0, W, Al);
        etiqueta(dc, ox, oy, L"Arraste para escolher a área. Um clique pega a tela inteira. Esc cancela.",
                 (mon.left + mon.right) / 2.f, mon.top + 60 * esc, esc, 15);
        return;
    }
    escuro(0, 0, W, sel.top);
    escuro(0, sel.bottom, W, Al);
    escuro(0, sel.top, sel.left, sel.bottom);
    escuro(sel.right, sel.top, W, sel.bottom);
    if (moldura) {
        RECT m = infla(sel, margem());
        HBRUSH b = CreateSolidBrush(COR_MOLD);
        auto f = [&](LONG l, LONG a, LONG r, LONG c) {
            RECT q = {l - ox, a - oy, r - ox, c - oy};
            FillRect(dc, &q, b);
        };
        f(m.left, m.top, m.right, sel.top);
        f(m.left, sel.bottom, m.right, m.bottom);
        f(m.left, sel.top, sel.left, sel.bottom);
        f(sel.right, sel.top, m.right, sel.bottom);
        DeleteObject(b);
    }
    int st = SaveDC(dc);
    IntersectClipRect(dc, sel.left - ox, sel.top - oy, sel.right - ox, sel.bottom - oy);
    desenhaTudo(dc, ox, oy, modo == M_DES ? &rasc : nullptr);
    if (edit >= 0) {
        Obj &o = objs[edit];
        int lh;
        POINT c = posCaret(o, caret, &lh);
        RECT r = infla(caixaTexto(o), px(5 * esc));
        OffsetRect(&r, -ox, -oy);
        if (caret != ancora) {
            size_t i = std::min(caret, ancora), f = std::max(caret, ancora);
            Medidor m(o);
            int y = o.a.y;
            BLENDFUNCTION az = {AC_SRC_OVER, 0, 90, 0};
            Dib azul(1, 1);
            azul.px[0] = 0x2f7df6;
            for (auto &l : linhas(o)) {
                size_t x1 = std::clamp(i, l.i, l.i + l.n), x2 = std::clamp(f, l.i, l.i + l.n);
                if (x2 > x1) {
                    int a = m.larg(o.s.c_str() + l.i, x1 - l.i), b = m.larg(o.s.c_str() + l.i, x2 - l.i);
                    AlphaBlend(dc, o.a.x + a - ox, y - oy, b - a, m.lh, azul.dc, 0, 0, 1, 1, az);
                }
                y += m.lh;
            }
        }
        tracejado(dc, 0, 0, r);
        if (piscaOn) {
            RECT k = {c.x - ox, c.y - oy, c.x - ox + std::max(2, px(2 * esc)), c.y - oy + lh};
            HBRUSH b = CreateSolidBrush(o.s.empty() && !o.nota ? o.c : corLetra(o));
            FillRect(dc, &k, b);
            DeleteObject(b);
        }
    }
    if (marc >= 0 && marc < (int)objs.size() && (!temAlcas(objs[marc]) || objs[marc].t == F_BLUR)) {
        tracejado(dc, ox, oy, limites(objs[marc]));
    }
    if (!gr.empty() || modo == M_LACO) {
        G::Graphics g(dc);
        for (int i : gr)
            if (i < (int)objs.size())
                tracejado(dc, ox, oy, limites(objs[i]));
        if (modo == M_LACO) {
            RECT r = norm(p0, rasc.b);
            G::Rect q(r.left - ox, r.top - oy, r.right - r.left, r.bottom - r.top);
            G::SolidBrush f{G::Color(0x228a5cf5)};
            G::Pen l(G::Color(ROXO), 1);
            g.FillRectangle(&f, q);
            g.DrawRectangle(&l, q);
        }
    }
    if (modo == M_DES && rasc.t == F_SETA) {
        int i = alvoDaSeta(rasc.b, 0);
        if (i >= 0) {
            RECT r = limites(objs[i]);
            G::Graphics g(dc);
            G::Pen b(G::Color(ROXO), 2 * esc);
            g.DrawRectangle(&b, G::Rect(r.left - ox, r.top - oy, r.right - r.left, r.bottom - r.top));
        }
    } // a ponta vai grudar aqui
    if (marc >= 0 && marc < (int)objs.size()) {
        G::Graphics g(dc);
        g.SetSmoothingMode(G::SmoothingModeAntiAlias);
        G::Pen p(G::Color(ROXO), 1.5f * esc);
        G::SolidBrush b{G::Color(0xffffffff)};
        float d = 4.5f * esc;
        for (int k : alcasDe(objs[marc])) {
            POINT q = pontoAlca(objs[marc], k);
            g.FillEllipse(&b, q.x - ox - d, q.y - oy - d, 2 * d, 2 * d);
            g.DrawEllipse(&p, q.x - ox - d, q.y - oy - d, 2 * d, 2 * d);
        }
    } // redondas: não se confundem com as da área
    RestoreDC(dc, st);
    {
        G::Graphics g(dc);
        float w = std::max(1.f, 1.5f * esc), d = 3.5f * esc;
        G::Pen p(G::Color(ROXO), w);
        g.SetPixelOffsetMode(G::PixelOffsetModeHalf);
        G::SolidBrush b{G::Color(0xffffffff)};
        g.DrawRectangle(&p, sel.left - ox - .5f, sel.top - oy - .5f, (float)(sel.right - sel.left + 1),
                        (float)(sel.bottom - sel.top + 1));
        LONG mx = (sel.left + sel.right) / 2, my = (sel.top + sel.bottom) / 2;
        for (LONG x : {sel.left, mx, sel.right})
            for (LONG y : {sel.top, my, sel.bottom})
                if (x != mx || y != my) {
                    g.FillRectangle(&b, x - ox - d, y - oy - d, 2 * d, 2 * d);
                    g.DrawRectangle(&p, x - ox - d, y - oy - d, 2 * d, 2 * d);
                }
    }
    if ((modo == M_SEL || modo == M_REDIM) && sel.right > sel.left && sel.bottom > sel.top) {
        wchar_t n[40];
        wsprintfW(n, L"%d × %d", sel.right - sel.left, sel.bottom - sel.top);
        float y = sel.top - margem() - 20 * esc;
        if (y < mon.top + 16 * esc)
            y = sel.top + 22 * esc;
        etiqueta(dc, ox, oy, n, sel.left - margem() + 46 * esc, y, esc, 13);
    }
    if (temSel && modo != M_REDIM && modo != M_SEL && !(modo == M_MOVAREA && mexeu)) {
        desenhaBarra(dc, ox, oy);
        float dy = (dicaR.top + dicaR.bottom) / 2.f;
        if (!aviso.empty())
            etiqueta(dc, ox, oy, aviso.c_str(), (barra.left + barra.right) / 2.f, dy, esc, 13);
        else if (painelAberto)
            desenhaPainel(dc, ox, oy);
        else if (sobre >= 0)
            etiqueta(dc, ox, oy,
                     sobre == B_COR && semEstilo() ? L"Tarja e blur não usam cor nem tamanho" : DICAS[sobre],
                     barra.left + centroX(sobre) * bE, dy, esc, 12.5f);
    }
}
#ifdef TESTE
static RECT sujo; // o que foi pedido para redesenhar
#endif
static void redesenha(const RECT *r = nullptr) {
#ifdef TESTE
    RECT q = r ? *r : RECT{0, 0, 99999, 99999};
    UnionRect(&sujo, &sujo, &q);
#endif
    InvalidateRect(H, r, FALSE);
}

static void redesenhaArea() {
    RECT r = infla(sel, px(18 * esc) + margem()), q;
    redesenha(&r);
    if (!temSel)
        return;
    q = infla(barra, px(14 * esc));
    redesenha(&q);
    redesenha(&dicaR);
    q = infla(painel, 2);
    redesenha(&q);
}

static RECT zonaSel() { // a área com o contorno e a medida, que pode estar presa à borda do monitor
    RECT r = infla(sel, px(38 * esc) + margem());
    int w = px(80 * esc), c = std::clamp((int)(sel.left - margem() + 46 * esc), (int)mon.left, (int)mon.right);
    r.left = std::min((int)r.left, c - 2 * w);
    r.right = std::max((int)r.right, c + 2 * w);
    return r;
}

static void posicionaBarra() {
    UINT dx = 96;
    POINT c = {(sel.left + sel.right) / 2 + vx, (sel.top + sel.bottom) / 2 + vy};
    HMONITOR m = MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST);
#ifndef TESTE
    UINT dy;
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(m, &mi);
    mon = mi.rcMonitor;
    OffsetRect(&mon, -vx, -vy);
    GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy);
#endif
    (void)m;
    esc = dx / 96.f;
    float lm = (float)(mon.right - mon.left);
    bE = std::min(esc, (lm - 16) / BARW);
    int w = px(BARW * bE), h = px(BARH * bE), f = px(14 * esc) + margem(),
        x = std::clamp((int)(sel.left + sel.right - w) / 2, (int)mon.left + 8,
                       std::max((int)mon.left + 8, (int)mon.right - w - 8)),
        y;
    if (sel.bottom + f + h <= mon.bottom - 4)
        y = sel.bottom + f;
    else if (sel.top - f - h >= mon.top + 4)
        y = sel.top - f - h;
    else
        y = std::min(sel.bottom, mon.bottom) - h - px(14 * esc);
    if (barLivre) {
        x = std::clamp((int)barP.x, (int)mon.left + 8, std::max((int)mon.left + 8, (int)mon.right - w - 8));
        y = std::clamp((int)barP.y, (int)mon.top + 4, std::max((int)mon.top + 4, (int)mon.bottom - h - 4));
    }
    barra = RECT{x, y, x + w, y + h};
    int pw = px(PW * bE), ph = px(PH * bE),
        pX = std::clamp(px(x + centroX(B_COR) * bE) - pw / 2, (int)mon.left + 8, (int)mon.right - pw - 8),
        pY = y + h + px(6 * bE);
    if (pY + ph > mon.bottom - 4)
        pY = y - ph - px(6 * bE);
    painel = RECT{pX, pY, pX + pw, pY + ph};
    int dh = px(30 * esc), dY = y + h + px(5 * esc);
    if (dY + dh > mon.bottom)
        dY = y - dh - px(5 * esc);
    dicaR = RECT{mon.left, dY, mon.right, dY + dh};
}

static void monitorDe(POINT p) { // p em coordenadas da janela
#ifndef TESTE
    POINT s = {p.x + vx, p.y + vy};
    HMONITOR m = MonitorFromPoint(s, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(m, &mi);
    mon = mi.rcMonitor;
    OffsetRect(&mon, -vx, -vy);
    UINT dx = 96, dy;
    GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy);
    esc = dx / 96.f;
#else
    (void)p;
#endif
}

// ---------- histórico e edição de texto ----------
static void guarda() {
    hist.resize(hpos + 1);
    hist.push_back(objs);
    hpos++;
    estiloJunto = 0;
}

static void encerra() { // termina a digitação
    if (edit < 0)
        return;
    if (modo == M_SELTXT) {
        modo = M_NADA;
        ReleaseCapture();
    }
    bool some = objs[edit].s.empty();
    if (some) {
        objs.erase(objs.begin() + edit);
        regruda({});
    } else if (editMudou)
        regruda({edit}, false); // o bloco pode ter crescido: a seta vai junto
    edit = -1;
    usaCor(paletaDe(ferr));
    if (editMudou)
        guarda();
    editMudou = false;
    KillTimer(H, 1);
    redesenhaArea();
}

static void comeca(int i, size_t c) {
    edit = i;
    caret = ancora = c;
    editMudou = false;
    piscaOn = true;
    larga();
    vesteDe(objs[i]);
    estiloJunto = 0;
    SetTimer(H, 1, 530, nullptr);
    redesenhaArea();
}

static void anda(int d) {
    encerra();
    if (d < 0 ? hpos == 0 : hpos + 1 >= hist.size())
        return;
    hpos += d;
    objs = hist[hpos];
    larga();
    estiloJunto = 0;
    redesenhaArea();
}

static void apagaSel() {
    size_t i = std::min(caret, ancora), f = std::max(caret, ancora);
    if (f > i) {
        objs[edit].s.erase(i, f - i);
        editMudou = true;
    }
    caret = ancora = i;
}

static void insere(const wstring &t) {
    apagaSel();
    objs[edit].s.insert(caret, t);
    caret = ancora = caret + t.size();
    if (!t.empty())
        editMudou = true;
    ajusta(objs[edit]);
    piscaOn = true;
    redesenhaArea();
}

enum { E_COR = 1, E_TAM = 2, E_FUNDO = 4 }; // só o que a pessoa mudou vai para as escolhidas

static bool vesteEstilo(Obj &o, int que) {
    if (o.t == F_TARJA || o.t == F_BLUR)
        return false;
    bool c = (que & E_COR) && o.c != cor, m = (que & E_TAM) && o.tam != tam,
         f = (que & E_FUNDO) && o.t == F_TEXTO && !o.nota && o.fundo != txtFundo;
    if (!c && !m && !f)
        return false;
    if (c)
        o.c = cor;
    if (m)
        o.tam = tam;
    if (f)
        o.fundo = txtFundo;
    ajusta(o);
    return true;
}

static void aplicaEstilo(int que) {
    if (edit >= 0) {
        if (vesteEstilo(objs[edit], que) && !objs[edit].s.empty())
            editMudou = true;
    } else {
        bool m = false;
        auto v = escolhidas();
        for (int i : v)
            m |= vesteEstilo(objs[i], que);
        if (m) {
            regruda(v, false);
            if (estiloJunto == 1)
                hist[hpos] = objs;
            else
                guarda();
            estiloJunto = 1;
        }
    } // vários toques na roda viram um só desfazer
    redesenhaArea();
}

static bool abreClip() {
    for (int i = 0; i < 10; i++) {
        if (OpenClipboard(H))
            return true;
        Sleep(20);
    }
    return false;
}

static bool poeClip(UINT f, HGLOBAL m) {
    if (!m)
        return false;
    if (!abreClip()) {
        GlobalFree(m);
        return false;
    }
    EmptyClipboard();
    bool ok = SetClipboardData(f, m);
    if (!ok)
        GlobalFree(m);
    CloseClipboard();
    return ok;
}

static void copiaTexto() {
    size_t i = std::min(caret, ancora), n = std::max(caret, ancora) - i;
    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (n + 1) * 2);
    if (!m)
        return;
    wchar_t *p = (wchar_t *)GlobalLock(m);
    memcpy(p, objs[edit].s.c_str() + i, n * 2);
    p[n] = 0;
    GlobalUnlock(m);
    poeClip(CF_UNICODETEXT, m);
}

static void cola() {
    if (!abreClip())
        return;
    wstring t;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT))
        if (auto p = (const wchar_t *)GlobalLock(h)) {
            size_t mx = GlobalSize(h) / 2, n = 0;
            while (n < mx && n < 5000 && p[n])
                n++;
            t.assign(p, n);
            GlobalUnlock(h);
        }
    CloseClipboard();
    t.erase(std::remove(t.begin(), t.end(), L'\r'), t.end());
    std::replace(t.begin(), t.end(), L'\t', L' ');
    if (!t.empty())
        insere(t);
}

// ---------- resultado ----------
static PDib compoe() {
    encerra();
    int w = sel.right - sel.left, h = sel.bottom - sel.top;
    auto d = std::make_shared<Dib>(w, h);
    if (!d->ok())
        return nullptr;
    BitBlt(d->dc, 0, 0, w, h, foto->dc, sel.left, sel.top, SRCCOPY);
    desenhaTudo(d->dc, sel.left, sel.top, nullptr);
    GdiFlush();
    for (size_t i = 0, n = (size_t)w * h; i < n; i++)
        d->px[i] |= 0xff000000;
    return d;
}

static PDib compoeFinal() { // com a moldura, se estiver ligada
    PDib d = compoe();
    if (!d || !moldura)
        return d;
    int m = margem();
    auto q = std::make_shared<Dib>(d->w + 2 * m, d->h + 2 * m);
    if (!q->ok())
        return nullptr;
    {
        G::Graphics g(q->dc);
        g.Clear(argb(COR_MOLD));
        prepara(g);
        float r = std::min(8 * esc, std::min(d->w, d->h) / 2.f);
        sombra(g, (float)m, (float)m, (float)d->w, (float)d->h, r, px(14 * esc));
        G::Bitmap b(d->w, d->h, d->w * 4, PixelFormat32bppRGB, (BYTE *)d->px);
        G::TextureBrush tb(&b);
        tb.TranslateTransform((float)m, (float)m);
        G::GraphicsPath p;
        arredonda(p, (float)m, (float)m, (float)d->w, (float)d->h, r);
        g.FillPath(&tb, &p);
    }
    GdiFlush();
    for (size_t i = 0, n = (size_t)q->w * q->h; i < n; i++)
        q->px[i] |= 0xff000000;
    return q;
}

static bool poeImagem(const PDib &d) {
    if (!d) {
        erro(L"Faltou memória para copiar a imagem.");
        return false;
    }
    size_t n = (size_t)d->w * d->h * 4;
    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, sizeof(BITMAPINFOHEADER) + n);
    if (!m) {
        erro(L"Faltou memória para copiar a imagem.");
        return false;
    }
    auto b = (BITMAPINFOHEADER *)GlobalLock(m);
    *b = {sizeof(BITMAPINFOHEADER), d->w, d->h, 1, 32, BI_RGB, (DWORD)n, 0, 0, 0, 0};
    auto o = (DWORD *)(b + 1);
    for (int y = 0; y < d->h; y++)
        memcpy(o + (size_t)y * d->w, d->px + (size_t)(d->h - 1 - y) * d->w, (size_t)d->w * 4);
    GlobalUnlock(m);
    if (!poeClip(CF_DIB, m)) {
        erro(L"Outro programa está usando a área de transferência. Tente copiar de novo.");
        return false;
    }
    return true;
}

static bool copia() {
    return poeImagem(compoeFinal());
}

static bool gravaPng(const PDib &d, const wstring &pasta, wstring *feito = nullptr) {
    if (!d) {
        erro(L"Faltou memória para salvar a imagem.");
        return false;
    }
    int r = SHCreateDirectoryExW(nullptr, pasta.c_str(), nullptr);
    if (r != ERROR_SUCCESS && r != ERROR_ALREADY_EXISTS && r != ERROR_FILE_EXISTS) {
        erro(L"Não consegui abrir a pasta:\n" + pasta + L"\n\nEscolha outra na setinha ao lado de Salvar.");
        return false;
    }
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t n[80];
    wsprintfW(n, L"\\Printsy_%04d-%02d-%02d_%02d-%02d-%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    wstring arq = pasta + n + L".png";
    for (int i = 2; GetFileAttributesW(arq.c_str()) != INVALID_FILE_ATTRIBUTES; i++)
        arq = pasta + n + L"_" + std::to_wstring(i) + L".png";
    static const CLSID PNG = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    G::Bitmap b(d->w, d->h, d->w * 4, PixelFormat32bppRGB, (BYTE *)d->px);
    if (b.Save(arq.c_str(), &PNG, nullptr) != G::Ok) {
        DeleteFileW(arq.c_str());
        erro(L"Não consegui salvar em:\n" + pasta + L"\n\nConfira se há espaço e permissão nessa pasta.");
        return false;
    }
    if (feito)
        *feito = arq;
    return true;
}

static bool salvaEm(const wstring &pasta, wstring *feito = nullptr) {
    return gravaPng(compoeFinal(), pasta, feito);
}

static void avisa(const wstring &t) {
    aviso = t;
    escArmado = false;
    painelAberto = false;
    SetTimer(H, 2, 2600, nullptr);
    redesenhaArea();
}

static void leEstilo() {
    wstring c = lerIni(L"editor", L"cor"), t = lerIni(L"editor", L"tamanho");
    int i = c.empty() ? 0 : _wtoi(c.c_str()), k = t.empty() ? 3 : _wtoi(t.c_str());
    if (c.size() == 7 && c[0] == L'#') {
        DWORD v = wcstoul(c.c_str() + 1, nullptr, 16);
        corLida = RGB((v >> 16) & 255, (v >> 8) & 255, v & 255);
    } else
        corLida = CORES[i >= 0 && i < 8 ? i : 0]; // cor do conta-gotas: guarda o código
    tamLido = k >= 1 && k <= 15 ? k : 3;
    fundoLido = lerIni(L"editor", L"fundo") == L"1";
    cor = corLida;
    tam = tamLido;
    txtFundo = fundoLido;
}

static void guardaEstilo() { // só escreve quando mudou
    int i = 0;
    COLORREF c = paleta == P_GERAL ? cor : cores[P_GERAL];
    while (i < 8 && CORES[i] != c)
        i++;
    if (c != corLida)
        gravaIni(L"editor", L"cor", i < 8 ? std::to_wstring(i) : codigo(c));
    if (tam != tamLido)
        gravaIni(L"editor", L"tamanho", std::to_wstring(tam));
    if (txtFundo != fundoLido)
        gravaIni(L"editor", L"fundo", txtFundo ? L"1" : L"0");
    corLida = c;
    tamLido = tam;
    fundoLido = txtFundo;
}

static void registra(LPCWSTR n, WNDPROC p);
static void laco();

static void
largaCaptura(HWND nova) { // fecha a tela de captura e solta a foto grande; o processo segue só com a janelinha nova
    guardaEstilo();
    fixado = true;
    DestroyWindow(H);
    H = nova;
    if (mutexEd) {
        CloseHandle(mutexEd);
        mutexEd = nullptr;
    } // libera a próxima captura
    foto.reset();
    fundo.reset();
    objs.clear();
    objs.shrink_to_fit();
    hist.clear();
    hist.shrink_to_fit();
    rasc = Obj();
    larga();
    edit = -1;
    antes.clear();
    original.clear();
    fotoOrig.reset();
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

// ---------- cartão de aviso, no canto da tela ----------
static wstring cTit, cTxt, cArq;
static float cEsc = 1;

static void pintaCartao(HDC dc, int w, int h) {
    G::Graphics g(dc);
    prepara(g);
    g.Clear(G::Color(PAINEL));
    g.ScaleTransform(cEsc, cEsc);
    G::Pen b{G::Color(LINHA), 1};
    g.DrawRectangle(&b, .5f, .5f, w / cEsc - 1, h / cEsc - 1);
    escreve(g, cTit.c_str(), 16, 11, 14, TEXTO, false, G::FontStyleBold);
    G::FontFamily ff(L"Segoe UI");
    G::Font f(&ff, 12.5f, G::FontStyleRegular, G::UnitPixel);
    G::StringFormat sf;
    sf.SetTrimming(cArq.empty() ? G::StringTrimmingEllipsisCharacter : G::StringTrimmingEllipsisPath);
    sf.SetFormatFlags(G::StringFormatFlagsNoWrap);
    G::SolidBrush t{G::Color(APAGADO)};
    g.DrawString(cTxt.c_str(), -1, &f, G::RectF(13, 33, w / cEsc - 26, 20), &sf, &t);
    if (!cArq.empty())
        escreve(g, L"Clique para mostrar na pasta", 16, 56, 12.5f, ROXO_CLARO, false);
}

static LRESULT CALLBACK procCartao(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        return pintaJanela(h, [&](HDC dc, RECT r) { pintaCartao(dc, r.right, r.bottom); });
    case WM_LBUTTONUP:
        if (!cArq.empty())
            ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"/select,\"" + cArq + L"\"").c_str(), nullptr, SW_SHOW);
        DestroyWindow(h);
        return 0;
    case WM_RBUTTONUP:
    case WM_TIMER:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static HWND criaCartao(RECT a, DWORD ms) { // no canto de baixo da área a
    registra(L"PrintsyCartao", procCartao);
    int w = px(330 * cEsc), h = px((cArq.empty() ? 66 : 86) * cEsc), f = px(16 * cEsc);
    HWND j = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"PrintsyCartao", L"Printsy",
                             WS_POPUP, a.right - w - f, a.bottom - h - f, w, h, nullptr, nullptr, hInst, nullptr);
    if (!j)
        return j;
    int canto = 2;
    DwmSetWindowAttribute(j, 33, &canto, sizeof canto);
    SetWindowDisplayAffinity(j, 0x11); // cantos arredondados; e o cartão não sai no próximo print
    ShowWindow(j, SW_SHOWNOACTIVATE);
    SetTimer(j, 1, ms, nullptr);
    return j;
}

static void telaAviso() { // o vigia chama ao abrir: sem isso, abrir o programa parece não fazer nada
    if (HWND a = FindWindowW(L"PrintsyCartao", nullptr))
        PostMessageW(a, WM_RBUTTONUP, 0, 0);
    wstring n = lerIni(L"atalho", L"nome");
    cTit = L"Printsy está ativo";
    cTxt = L"Aperte " + (n.empty() ? L"Print Screen" : n) + L" para capturar";
    cArq.clear();
    HMONITOR m = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(m, &mi);
    UINT dx = 96, dy;
    GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy);
    cEsc = dx / 96.f;
    if (criaCartao(mi.rcWork, 4000))
        laco();
}

static void terminaCom(const wstring &titulo, const wstring &texto, const wstring &arq = L"") {
    cTit = titulo;
    cTxt = texto;
    cArq = arq;
    cEsc = esc;
    RECT a = mon;
    OffsetRect(&a, vx, vy);
#ifndef TESTE
    POINT c = {(a.left + a.right) / 2, (a.top + a.bottom) / 2};
    MONITORINFO mi = {sizeof mi};
    if (GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi))
        a = mi.rcWork; // sem cobrir a barra de tarefas
#endif
    HWND j = criaCartao(a, arq.empty() ? 2400 : 3200);
    if (!j) {
        DestroyWindow(H);
        return;
    }
    SetCursor(LoadCursorW(nullptr, IDC_ARROW));
    largaCaptura(j);
}

// ---------- ler texto ----------
static void leTexto() {
    PDib d = compoe();
    if (!d)
        return; // já com as tarjas, para não copiar o que foi escondido
    auto escala = [&](int w, int h) {
        auto g = std::make_shared<Dib>(w, h);
        if (!g->ok())
            return PDib();
        SetStretchBltMode(g->dc, HALFTONE);
        SetBrushOrgEx(g->dc, 0, 0, nullptr);
        StretchBlt(g->dc, 0, 0, w, h, d->dc, 0, 0, d->w, d->h, SRCCOPY);
        GdiFlush();
        for (size_t i = 0, n = (size_t)w * h; i < n; i++)
            g->px[i] |= 0xff000000;
        return g;
    };
    PDib g;
    if (std::max(d->w, d->h) <= 1200)
        g = escala(d->w * 2, d->h * 2);
    if (!g)
        g = d; // letra pequena é lida melhor ampliada
    HCURSOR c = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
    wstring s;
    int lim = 0, r = ocr::le(g->px, g->w, g->h, s, &lim);
    if (r == -2) {
        double f = (double)lim / std::max(d->w, d->h);
        if (f < 1)
            g = escala(std::max(1, (int)(d->w * f)), std::max(1, (int)(d->h * f)));
        else
            g = d;
        r = g ? ocr::le(g->px, g->w, g->h, s, &lim) : -1;
    }
    SetCursor(c);
    if (r < 0) {
        avisa(L"O leitor de texto do Windows não está disponível. Instale o idioma em Configurações, Idioma.");
        return;
    }
    if (!r) {
        avisa(L"Não encontrei texto nesta área.");
        return;
    }
    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2);
    if (m) {
        memcpy(GlobalLock(m), s.c_str(), (s.size() + 1) * 2);
        GlobalUnlock(m);
    }
    if (!poeClip(CF_UNICODETEXT, m)) {
        erro(L"Outro programa está usando a área de transferência. Tente de novo.");
        return;
    }
    wstring v = s.substr(0, 48);
    for (auto &x : v)
        if (x == L'\r' || x == L'\n')
            x = L' ';
    if (objs.empty())
        terminaCom(L"Texto copiado", v);
    else
        avisa(L"Texto copiado: " + v + (s.size() > 48 ? L"..." : L"")); // com anotações, continua aberto
}

// ---------- enviar para o Obsidian ----------
static vector<wstring> cofres() { // lista que o próprio Obsidian mantém; o cofre aberto vem primeiro
    vector<wstring> v;
    HANDLE f = CreateFileW(arqCofres.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return v;
    DWORD n = GetFileSize(f, nullptr), l = 0;
    if (n == INVALID_FILE_SIZE || n > 1 << 20)
        n = 0;
    std::string u(n, 0);
    if (n)
        ReadFile(f, &u[0], n, &l, nullptr);
    CloseHandle(f);
    int c = MultiByteToWideChar(CP_UTF8, 0, u.data(), (int)l, nullptr, 0);
    wstring s(c, 0);
    if (c)
        MultiByteToWideChar(CP_UTF8, 0, u.data(), (int)l, &s[0], c);
    for (size_t i = 0; (i = s.find(L"\"path\"", i)) != wstring::npos;) {
        i += 6;
        while (i < s.size() && (iswspace(s[i]) || s[i] == L':'))
            i++;
        if (i >= s.size() || s[i] != L'"')
            continue;
        i++;
        wstring p;
        for (; i < s.size() && s[i] != L'"'; i++) {
            if (s[i] == L'\\' && i + 1 < s.size()) {
                wchar_t e = s[++i];
                if (e == L'u' && i + 4 < s.size()) {
                    p += (wchar_t)wcstoul(s.substr(i + 1, 4).c_str(), nullptr, 16);
                    i += 4;
                } else
                    p += e;
            } else
                p += s[i];
        }
        size_t fim = s.find(L'}', i);
        wstring resto = s.substr(i, fim == wstring::npos ? fim : fim - i);
        resto.erase(std::remove_if(resto.begin(), resto.end(), iswspace), resto.end());
        DWORD a = GetFileAttributesW(p.c_str());
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY))
            continue;
        if (resto.find(L"\"open\":true") != wstring::npos)
            v.insert(v.begin(), p);
        else
            v.push_back(p);
    }
    return v;
}

static wstring escolheCofre(const vector<wstring> &v) {
    menusEscuros();
    HMENU m = CreatePopupMenu();
    wstring at = lerIni(L"obsidian", L"cofre");
    AppendMenuW(m, MF_STRING | MF_GRAYED, 99, L"Enviar para qual cofre?");
    for (size_t i = 0; i < v.size(); i++) {
        AppendMenuW(m, MF_STRING | (v[i] == at ? MF_CHECKED : 0), 1 + i, paraMenu(v[i]).c_str());
    }
    ocupado = true;
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_CENTERALIGN, px(barra.left + centroX(B_OBS) * bE) + vx,
                           barra.bottom + vy, 0, H, nullptr);
    ocupado = false;
    DestroyMenu(m);
    if (r < 1 || r > (int)v.size())
        return L"";
    gravaIni(L"obsidian", L"cofre", v[r - 1]);
    return v[r - 1];
}

static std::string u8(const wstring &s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string r(n, 0);
    if (n)
        WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &r[0], n, nullptr, nullptr);
    return r;
}

static wstring
limpaNome(const wstring &s) { // vira nome de arquivo: sem o que o Windows recusa nem o que quebra link no Obsidian
    wstring r;
    for (wchar_t c : s) {
        if (c < 32 || wcschr(L"\\/:*?\"<>|#^[]", c))
            c = L' ';
        if (c == L' ' && (r.empty() || r.back() == L' '))
            continue;
        if (c == L'.' && (r.empty() || r == L" "))
            continue;
        r += c;
    }
    if (r.size() > 80) {
        r.resize(80);
        if (IS_HIGH_SURROGATE(r.back()))
            r.pop_back();
    }
    while (!r.empty() && (r.back() == L' ' || r.back() == L'.'))
        r.pop_back();
    wstring b = r.substr(0, r.find(L'.'));
    static const wchar_t *RES[] = {L"CON", L"PRN", L"AUX", L"NUL"};
    bool res = false;
    for (auto q : RES)
        res |= !_wcsicmp(b.c_str(), q);
    if (b.size() == 4 && (!_wcsnicmp(b.c_str(), L"COM", 3) || !_wcsnicmp(b.c_str(), L"LPT", 3)) && iswdigit(b[3]))
        res = true;
    return res ? r + L"_" : r;
}

static bool naRaiz(const wstring &a) {
    return a.empty() || !_wcsicmp(a.c_str(), L"Prints");
} // sem assunto: a nota Prints, na raiz do cofre

static vector<wstring> assuntos(const wstring &cofre) { // notas da pasta Prints, a mexida por último primeiro
    vector<std::pair<ULONGLONG, wstring>> v;
    WIN32_FIND_DATAW d;
    HANDLE h = FindFirstFileW((cofre + L"\\Prints\\*.md").c_str(), &d);
    if (h != INVALID_HANDLE_VALUE) {
        do
            if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                wstring n = d.cFileName;
                if (n.size() > 3) {
                    n.resize(n.size() - 3);
                    v.push_back(
                        {((ULONGLONG)d.ftLastWriteTime.dwHighDateTime << 32) | d.ftLastWriteTime.dwLowDateTime, n});
                }
            }
        while (FindNextFileW(h, &d));
        FindClose(h);
    }
    std::sort(v.begin(), v.end(), [](auto &a, auto &b) { return a.first > b.first; });
    vector<wstring> r;
    for (auto &q : v)
        if (r.size() < 20)
            r.push_back(q.second);
    return r;
}

static bool anexaLinha(const wstring &nota, const std::string &linha) { // só acrescenta no fim, nunca reescreve a nota
    HANDLE f = CreateFileW(nota.c_str(), GENERIC_READ | FILE_APPEND_DATA,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER z = {}, de = {};
    GetFileSizeEx(f, &z);
    de.QuadPart = std::max(0LL, z.QuadPart - 65536);
    std::string t((size_t)(z.QuadPart - de.QuadPart), 0);
    DWORD l = 0;
    bool ok = SetFilePointerEx(f, de, nullptr, FILE_BEGIN) &&
              (t.empty() || (ReadFile(f, &t[0], (DWORD)t.size(), &l, nullptr) && l == t.size()));
    if (ok) {
        size_t fim = t.find_last_not_of(" \t\r\n");
        fim = fim == std::string::npos ? 0 : fim + 1;
        int quebras = (int)std::count(t.begin() + fim, t.end(), '\n');
        std::string s;
        bool tabela = false;
        if (fim) { // só continua numa tabela nossa: a última linha é um print, ou o cabeçalho ainda sem prints
            auto ini = [&](size_t f) {
                size_t q = f ? t.rfind('\n', f - 1) : std::string::npos;
                return q == std::string::npos ? 0 : q + 1;
            };
            size_t i = ini(fim);
            std::string u = t.substr(i, fim - i);
            int barras = 0;
            for (size_t k = 0; k < u.size(); k++)
                barras += u[k] == '|' && (!k || u[k - 1] != '\\');
            bool print = u.find("![[Prints/Imagens/") != std::string::npos, cab = false;
            if (i && u.find_first_not_of("|-: ") == std::string::npos) {
                size_t a = ini(i - 1);
                std::string c = t.substr(a, i - a);
                cab = c.find("Print") != std::string::npos && c.find("Legenda") != std::string::npos;
            }
            tabela = u[0] == '|' && barras == 4 && quebras < 2 && (print || cab);
        }
        if (tabela)
            s = quebras ? "" : "\n";
        else {
            if (fim)
                s = quebras > 1 ? "" : quebras ? "\n" : "\n\n";
            s += "| Print | Cor | Legenda |\n| --- | --- | --- |\n";
        }
        s += linha;
        ok = WriteFile(f, s.data(), (DWORD)s.size(), &l, nullptr) && l == s.size();
    }
    CloseHandle(f);
    return ok;
}

static bool enviaObsidian(const wstring &cofre, const wstring &assunto, const wstring &legenda) {
    PDib d = compoeFinal();
    wstring arq;
    if (!d || !gravaPng(d, cofre + L"\\Prints\\Imagens", &arq))
        return false;
    std::string s = "| ![[Prints/Imagens/" + u8(arq.substr(arq.rfind(L'\\') + 1)) + "\\|" +
                    std::to_string(std::min(d->w, 260)) + "]] | ";
    for (size_t i = 0; i < pegas.size(); i++) {
        std::string c = u8(codigo(pegas[i]));
        s += (i ? "<br>" : "") + ("<span style=\"color:" + c + "\">███</span> `" + c + "`");
    }
    s += " | ";
    wstring l;
    for (wchar_t c : legenda) {
        if (wcschr(L"|<\\%", c))
            l += L'\\';
        l += c < 32 ? L' ' : c;
    }
    s += u8(l) + " |\n"; // | quebra a coluna, < abre HTML e %% esconde o resto da nota
    if (anexaLinha(naRaiz(assunto) ? cofre + L"\\Prints.md" : cofre + L"\\Prints\\" + assunto + L".md", s))
        return true;
    DeleteFileW(arq.c_str());
    erro(L"Não consegui escrever na nota " + (naRaiz(assunto) ? wstring(L"Prints") : assunto) +
         L".\n\nO print continua aberto. Confira se a nota não está bloqueada.");
    return false;
}

// ---------- caderno: assunto, legenda e cores antes de enviar ----------
static const float CW = 420, CH = 276;
static wstring cadCofre;
static float cadE = 1;
static int cadSobre = -1;
static WNDPROC cadProc;
static const RECT C_LISTA = {370, 64, 404, 96}, C_ENV = {316, 226, 404, 260}, C_CAN = {220, 226, 308, 260};

static RECT chip(int i) {
    return RECT{16 + i * 96, 184, 104 + i * 96, 212};
} // as cores e, depois da última, o botão de pegar

static wstring textoDe(HWND h) {
    wchar_t b[512] = {};
    GetWindowTextW(h, b, 512);
    return b;
}

static void guardaCaderno() {
    if (cad) {
        cadAss = textoDe(cadA);
        cadLeg = textoDe(cadL);
        cadTem = true;
    }
}

static void fechaCaderno() {
    if (!cad)
        return;
    guardaCaderno();
    DestroyWindow(cad);
    SetFocus(H);
    redesenhaArea();
}

static void ligaGota(bool usa, bool cadn) {
    if (modo != M_NADA)
        return;
    gota = true;
    gotaUsa = usa;
    gotaCad = cadn;
    painelAberto = false;
    sobre = -1;
    aviso.clear();
    escArmado = false;
#ifndef TESTE
    GetCursorPos(&gotaP);
    ScreenToClient(H, &gotaP);
    SetCursor(LoadCursorW(nullptr, IDC_CROSS));
#endif
    redesenha();
}

static void saiGota() {
    gota = gotaUsa = gotaCad = false;
    redesenha();
}

static void pegaCorCad() {
    if (pegas.size() >= 4)
        return;
    fechaCaderno();
    ligaGota(false, true);
}

static void enviaCaderno() {
    guardaCaderno();
    wstring a = limpaNome(cadAss);
    if (!enviaObsidian(cadCofre, a, cadLeg))
        return;
    gravaIni(L"obsidian", L"assunto", a);
    terminaCom(L"Enviado ao Obsidian", L"Na nota " + (naRaiz(a) ? wstring(L"Prints") : a));
}

static void menuAssuntos() {
    auto v = assuntos(cadCofre);
    v.push_back(L"Prints");
    menusEscuros();
    HMENU m = CreatePopupMenu();
    for (size_t i = 0; i < v.size(); i++) {
        AppendMenuW(m, MF_STRING, 1 + i, paraMenu(v[i]).c_str());
    }
    POINT p = {px(C_LISTA.right * cadE), px(C_LISTA.bottom * cadE)};
    ClientToScreen(cad, &p);
    ocupado = true;
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTALIGN, p.x, p.y, 0, cad, nullptr);
    ocupado = false;
    DestroyMenu(m);
    if (r >= 1 && r <= (int)v.size()) {
        SetWindowTextW(cadA, v[r - 1].c_str());
        SetFocus(cadL);
    }
}

static void pintaCaderno(HDC dc) {
    G::Graphics g(dc);
    prepara(g);
    g.Clear(G::Color(PAINEL));
    g.ScaleTransform(cadE, cadE);
    G::Pen b{G::Color(LINHA), 1};
    g.DrawRectangle(&b, .5f, .5f, CW - 1, CH - 1);
    escreve(g, L"Enviar ao Obsidian", 16, 13, 15, TEXTO, false, G::FontStyleBold);
    HWND f = GetFocus();
    escreve(g, L"Assunto (vira o nome da nota)", 16, 44, 12.5f, APAGADO, false);
    bloco(g, 16.5f, 64.5f, 387, 31, 5, FUNDO, f == cadA ? ROXO : LINHA);
    {
        G::Pen p(G::Color(cadSobre == 0 ? TEXTO : APAGADO), 1.6f);
        g.DrawLine(&p, 382.f, 78.f, 387.f, 83.f);
        g.DrawLine(&p, 387.f, 83.f, 392.f, 78.f);
    }
    escreve(g, L"Legenda", 16, 104, 12.5f, APAGADO, false);
    bloco(g, 16.5f, 124.5f, 387, 31, 5, FUNDO, f == cadL ? ROXO : LINHA);
    escreve(g, L"Cores", 16, 164, 12.5f, APAGADO, false);
    int n = (int)pegas.size();
    for (int i = 0; i < n; i++) {
        RECT r = chip(i);
        bloco(g, (float)r.left, (float)r.top, 88, 28, 5, cadSobre == 10 + i ? 0xff454545 : BOTAO);
        G::SolidBrush c(argb(pegas[i]));
        G::Pen l(G::Color(0xff6a6a6a), 1);
        g.FillEllipse(&c, r.left + 7.f, r.top + 7.f, 14.f, 14.f);
        g.DrawEllipse(&l, r.left + 7.f, r.top + 7.f, 14.f, 14.f);
        escreve(g, codigo(pegas[i]).c_str() + 1, r.left + 26.f, r.top + 6.f, 12, TEXTO, false);
        G::Pen x(G::Color(cadSobre == 10 + i ? TEXTO : APAGADO), 1.4f);
        g.DrawLine(&x, r.left + 75.f, r.top + 11.f, r.left + 81.f, r.top + 17.f);
        g.DrawLine(&x, r.left + 81.f, r.top + 11.f, r.left + 75.f, r.top + 17.f);
    }
    if (n < 4) {
        RECT r = chip(n);
        bloco(g, (float)r.left, (float)r.top, 88, 28, 5, cadSobre == 3 ? 0xff454545 : BOTAO);
        G::GraphicsState e = g.Save();
        g.TranslateTransform(r.left + 15.f, r.top + 14.f);
        g.ScaleTransform(.8f, .8f);
        icone(g, B_GOTA, 0, 0, G::Color(TEXTO));
        g.Restore(e);
        escreve(g, L"Pegar cor", r.left + 26.f, r.top + 6.f, 12, TEXTO, false);
    }
    botaoTexto(g, C_ENV, L"Enviar", cadSobre == 1 ? ROXO_SOBRE : ROXO_BOTAO, 0xffffffff);
    botaoTexto(g, C_CAN, L"Cancelar", cadSobre == 2 ? 0xff454545 : BOTAO, TEXTO);
}

static int cadEm(POINT p) {
    if (PtInRect(&C_LISTA, p))
        return 0;
    if (PtInRect(&C_ENV, p))
        return 1;
    if (PtInRect(&C_CAN, p))
        return 2;
    int n = (int)pegas.size();
    for (int i = 0; i < std::min(n + 1, 4); i++) {
        RECT r = chip(i);
        if (PtInRect(&r, p))
            return i < n ? 10 + i : 3;
    }
    return -1;
}

static LRESULT CALLBACK procCampo(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_KEYDOWN) {
        if (w == VK_RETURN) {
            enviaCaderno();
            return 0;
        }
        if (w == VK_ESCAPE) {
            fechaCaderno();
            return 0;
        }
        if (w == VK_TAB) {
            SetFocus(h == cadA ? cadL : cadA);
            return 0;
        }
        if (w == VK_DOWN && h == cadA) {
            menuAssuntos();
            return 0;
        }
        if (ctrl() && w == 'A') {
            SendMessageW(h, EM_SETSEL, 0, -1);
            return 0;
        }
        if (ctrl() && w == 'I') {
            pegaCorCad();
            return 0;
        }
    }
    if (m == WM_CHAR && (w == 13 || w == 27 || w == 9 || w == 1))
        return 0; // já tratadas; sem isso o Windows apita
    LRESULT r = CallWindowProcW(cadProc, h, m, w, l);
    if ((m == WM_SETFOCUS || m == WM_KILLFOCUS) && cad)
        InvalidateRect(cad, nullptr, FALSE);
    return r;
}

static LRESULT CALLBACK procCaderno(HWND h, UINT m, WPARAM w, LPARAM l) {
    static HBRUSH br;
    POINT p = {(LONG)(GET_X_LPARAM(l) / cadE), (LONG)(GET_Y_LPARAM(l) / cadE)};
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PRINTCLIENT:
        pintaCaderno((HDC)w);
        return 0;
    case WM_PAINT:
        return pintaJanela(h, [&](HDC dc, RECT) { pintaCaderno(dc); });
    case WM_CTLCOLOREDIT:
        if (!br)
            br = CreateSolidBrush(RGB(0x1e, 0x1e, 0x1e));
        SetTextColor((HDC)w, RGB(0xda, 0xda, 0xda));
        SetBkColor((HDC)w, RGB(0x1e, 0x1e, 0x1e));
        return (LRESULT)br;
    case WM_MOUSEMOVE: {
        int s = cadEm(p);
        if (s != cadSobre) {
            cadSobre = s;
            InvalidateRect(h, nullptr, FALSE);
        }
        TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0};
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        cadSobre = -1;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_SETCURSOR:
        if ((HWND)w == h) {
            POINT c;
            GetCursorPos(&c);
            ScreenToClient(h, &c);
            c.x = (LONG)(c.x / cadE);
            c.y = (LONG)(c.y / cadE);
            SetCursor(LoadCursorW(nullptr, cadEm(c) >= 0 ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONUP: {
        int s = cadEm(p);
        if (s == 0)
            menuAssuntos();
        else if (s == 1)
            enviaCaderno();
        else if (s == 2)
            fechaCaderno();
        else if (s == 3)
            pegaCorCad();
        else if (s >= 10) {
            pegas.erase(pegas.begin() + (s - 10));
            cadSobre = -1;
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(w) != WA_INACTIVE && cadL) {
            SetFocus(cadL);
            return 0;
        }
        break;
    case WM_DESTROY:
        cad = cadA = cadL = nullptr;
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void abreCaderno() {
    encerra();
    if (cad)
        return;
    painelAberto = false;
    if (!cadTem) {
        cadAss = lerIni(L"obsidian", L"assunto");
        cadLeg.clear();
        cadTem = true;
    }
    registra(L"PrintsyCaderno", procCaderno);
    cadE = esc;
    cadSobre = -1;
    int w = px(CW * cadE), h = px(CH * cadE), f = px(6 * cadE),
        x = std::clamp(px(barra.left + centroX(B_OBS) * bE) - w / 2, (int)mon.left + 8,
                       std::max((int)mon.left + 8, (int)mon.right - w - 8)),
        y = barra.bottom + f;
    if (y + h > mon.bottom - 4)
        y = std::max((int)mon.top + 4, (int)barra.top - f - h);
    HWND j = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"PrintsyCaderno", L"Enviar ao Obsidian",
                             WS_POPUP | WS_CLIPCHILDREN, x + vx, y + vy, w, h, H, nullptr, hInst, nullptr);
    if (!j) {
        erro(L"Não consegui abrir o caderno.");
        return;
    }
    static HFONT fo;
    static float foE;
    if (!fo || foE != cadE) {
        if (fo)
            DeleteObject(fo);
        fo = fonte(px(15 * cadE), false);
        foE = cadE;
    }
    auto campo = [&](float yy, float larg, const wstring &s, int lim) {
        HWND c =
            CreateWindowExW(0, L"EDIT", s.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, px(26 * cadE),
                            px(yy * cadE), px(larg * cadE), px(21 * cadE), j, nullptr, hInst, nullptr);
        SendMessageW(c, WM_SETFONT, (WPARAM)fo, TRUE);
        SendMessageW(c, EM_LIMITTEXT, lim, 0);
        cadProc = (WNDPROC)SetWindowLongPtrW(c, GWLP_WNDPROC, (LONG_PTR)procCampo);
        return c;
    };
    cadA = campo(70, 340, cadAss, 80);
    cadL = campo(130, 368, cadLeg, 400);
    cad = j;
    int canto = 2;
    DwmSetWindowAttribute(j, 33, &canto, sizeof canto);
    ShowWindow(j, SW_SHOW);
    SetForegroundWindow(j);
    SetFocus(cadL);
    SendMessageW(cadL, EM_SETSEL, cadLeg.size(), cadLeg.size());
    redesenhaArea();
}

// ---------- conta-gotas ----------
static void pegaPonto(POINT p) {
    COLORREF c = corEm(p);
    wstring n = codigo(c);
    bool usa = gotaUsa || (!gotaCad && shift()), volta = gotaCad;
    saiGota();
    pegas.erase(std::remove(pegas.begin(), pegas.end(), c), pegas.end());
    pegas.push_back(c);
    if (pegas.size() > 4)
        pegas.erase(pegas.begin());
    if (volta) {
        abreCaderno();
        return;
    }
    HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (n.size() + 1) * 2);
    if (m) {
        memcpy(GlobalLock(m), n.c_str(), (n.size() + 1) * 2);
        GlobalUnlock(m);
    }
    bool ok = poeClip(CF_UNICODETEXT, m);
    if (usa) {
        cor = c;
        aplicaEstilo(E_COR);
    }
    if (!ok) {
        erro(L"Outro programa está usando a área de transferência. Tente de novo.");
        return;
    }
    if (temSel)
        avisa(n + L" copiada");
    else if (!usa)
        terminaCom(L"Cor copiada", n);
}

static void obsidian(bool trocar) {
    auto v = cofres();
    if (v.empty()) {
        avisa(L"Não encontrei um cofre do Obsidian neste computador.");
        return;
    }
    wstring c = lerIni(L"obsidian", L"cofre");
    if (std::find(v.begin(), v.end(), c) == v.end())
        c.clear();
    if (v.size() == 1)
        c = v[0];
    else if (trocar || c.empty())
        c = escolheCofre(v);
    if (!c.empty()) {
        cadCofre = c;
        abreCaderno();
    }
}

// ---------- fixar na tela ----------
static PDib pino;
static int zoom = 100;

static LRESULT CALLBACK procFixo(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r;
        GetClientRect(h, &r);
        if (zoom == 100)
            BitBlt(dc, 0, 0, r.right, r.bottom, pino->dc, 0, 0, SRCCOPY);
        else {
            SetStretchBltMode(dc, HALFTONE);
            SetBrushOrgEx(dc, 0, 0, nullptr);
            StretchBlt(dc, 0, 0, r.right, r.bottom, pino->dc, 0, 0, pino->w, pino->h, SRCCOPY);
        }
        HBRUSH b = CreateSolidBrush(RGB(0x8a, 0x5c, 0xf5));
        FrameRect(dc, &r, b);
        DeleteObject(b);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_NCHITTEST:
        return HTCAPTION; // arrasta por qualquer ponto
    case WM_NCLBUTTONDBLCLK:
        DestroyWindow(h);
        return 0;
    case WM_KEYDOWN:
        if (w == VK_ESCAPE)
            DestroyWindow(h);
        else if (w == 'C' && ctrl())
            poeImagem(pino);
        return 0;
    case WM_MOUSEWHEEL: {
        int z = std::clamp(zoom + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 10 : -10), 20, 300);
        if (z != zoom) {
            zoom = z;
            SetWindowPos(h, nullptr, 0, 0, std::max(24, pino->w * z / 100), std::max(24, pino->h * z / 100),
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    case WM_NCRBUTTONUP: {
        HMENU q = CreatePopupMenu();
        menusEscuros();
        AppendMenuW(q, MF_STRING, 1, L"Copiar\tCtrl+C");
        AppendMenuW(q, MF_STRING, 2, L"Salvar");
        AppendMenuW(q, MF_STRING, 3, L"Tamanho original");
        AppendMenuW(q, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(q, MF_STRING, 4, L"Fechar\tEsc");
        SetForegroundWindow(h);
        int r = TrackPopupMenu(q, TPM_RETURNCMD, GET_X_LPARAM(l), GET_Y_LPARAM(l), 0, h, nullptr);
        DestroyMenu(q);
        if (r == 1)
            poeImagem(pino);
        else if (r == 2)
            gravaPng(pino, pastaPadrao());
        else if (r == 3) {
            zoom = 100;
            SetWindowPos(h, nullptr, 0, 0, pino->w, pino->h, SWP_NOMOVE | SWP_NOZORDER);
            InvalidateRect(h, nullptr, FALSE);
        } else if (r == 4)
            DestroyWindow(h);
        return 0;
    }
    case WM_DPICHANGED:
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static bool fixa() {
    pino = compoeFinal();
    if (!pino) {
        erro(L"Faltou memória para fixar a imagem.");
        return false;
    }
    int m = margem();
    zoom = 100;
    registra(L"PrintsyFixo", procFixo);
    HWND j = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"PrintsyFixo", L"Printsy", WS_POPUP, sel.left + vx - m,
                             sel.top + vy - m, pino->w, pino->h, nullptr, nullptr, hInst, nullptr);
    if (!j) {
        pino.reset();
        erro(L"Não consegui fixar a imagem.");
        return false;
    }
    ShowWindow(j, SW_SHOWNOACTIVATE);
    largaCaptura(j);
    return true;
}

static void fecha() {
    guardaEstilo();
    DestroyWindow(H);
}

static wstring escolhePasta() {
    wstring s;
    IFileOpenDialog *d = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IFileOpenDialog),
                                (void **)&d)))
        return s;
    DWORD f;
    d->GetOptions(&f);
    d->SetOptions(f | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    d->SetTitle(L"Escolha a pasta");
    ocupado = true;
    if (SUCCEEDED(d->Show(H))) {
        IShellItem *i = nullptr;
        if (SUCCEEDED(d->GetResult(&i))) {
            PWSTR p = nullptr;
            if (SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p)))
                s = p;
            CoTaskMemFree(p);
            i->Release();
        }
    }
    ocupado = false;
    d->Release();
    return s;
}

static void menuPasta() {
    encerra();
    menusEscuros();
    HMENU m = CreatePopupMenu();
    auto v = recentes();
    wstring pad = pastaPadrao();
    for (size_t i = 0; i < v.size(); i++)
        AppendMenuW(m, MF_STRING, 10 + i, paraMenu(v[i]).c_str());
    if (!v.empty())
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 1, L"Escolher outra pasta...");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | MF_GRAYED, 3, (L"Pasta padrão: " + paraMenu(pad)).c_str());
    AppendMenuW(m, MF_STRING, 2, L"Mudar pasta padrão...");
    ocupado = true;
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_CENTERALIGN, px(barra.left + centroX(B_PASTA) * bE) + vx,
                           barra.bottom + vy, 0, H, nullptr);
    ocupado = false;
    DestroyMenu(m);
    wstring p;
    if (r >= 10)
        p = v[r - 10];
    else if (r == 1)
        p = escolhePasta();
    else if (r == 2) {
        p = escolhePasta();
        if (!p.empty() && !gravaIni(L"pastas", L"padrao", p))
            erro(L"Não consegui guardar a pasta padrão. O Printsy precisa ficar numa pasta em que você possa gravar.");
        return;
    }
    wstring q;
    if (!p.empty() && salvaEm(p, &q)) {
        lembraPasta(p);
        terminaCom(L"Print salvo", q, q);
    }
}

// ---------- botões, teclado e mouse ----------
static void abrePainel(bool v) {
    if (v) {
        aviso.clear();
        escArmado = false;
    }
    painelAberto = v;
    redesenhaArea();
}

// ---------- espaço em branco em volta do print ----------
static void leva(float k, POINT de, POINT para) { // anotações e histórico acompanham o print
    auto ponto = [&](POINT p) {
        return POINT{lroundf((p.x - de.x) * k) + para.x, lroundf((p.y - de.y) * k) + para.y};
    };
    auto um = [&](Obj &o) {
        o.a = ponto(o.a);
        o.b = ponto(o.b);
        for (auto &q : o.p)
            q = ponto(q);
        o.e *= k;
        o.larg = px(o.larg * k);
        o.altN = px(o.altN * k);
    };
    const vector<Obj> *ant = nullptr;
    for (auto &h : hist) {
        for (size_t i = 0; i < h.size(); i++) {
            um(h[i]);
            if (h[i].t != F_BLUR)
                continue; // o mesmo blur aparece em vários passos: calcula uma vez
            const Obj *igual = nullptr;
            if (ant)
                for (auto &q : *ant)
                    if (q.id == h[i].id && !memcmp(&q.a, &h[i].a, sizeof q.a) && !memcmp(&q.b, &h[i].b, sizeof q.b))
                        igual = &q;
            if (igual)
                h[i].img = igual->img;
            else
                refazBlur(h[i]);
        }
        ant = &h;
    }
    objs = hist[hpos];
}

static void trocaFolha() {
    encerra();
    larga();
    if (folha) {
        foto = fotoOrig;
        fotoOrig.reset();
        sel = selOrig;
        folha = false;
        leva(1 / fK, fPara, fDe);
    } else {
        int w = sel.right - sel.left, h = sel.bottom - sel.top, mg = margem(), m = px(140 * esc), mn = px(70 * esc),
            pe = px((BARH + 14 + 8) * esc) + mg, lw = mon.right - mon.left - 2 * (8 + mg),
            lh = mon.bottom - mon.top - 8 - mg - pe;
        float k = 1;
        if (w + 2 * mn > lw || h + 2 * mn > lh)
            k = std::max(
                .2f, std::min({1.f, (lw - 2 * mn) / (float)w, (lh - 2 * mn) / (float)h})); // não cabe: reduz o print
        int w1 = std::max(1, px(w * k)), h1 = std::max(1, px(h * k)), mx = std::clamp((lw - w1) / 2, 0, m),
            my = std::clamp((lh - h1) / 2, 0, m);
        auto f = std::make_shared<Dib>(foto->w, foto->h);
        if (!f->ok()) {
            erro(L"Faltou memória para abrir o espaço em branco.");
            return;
        }
        int W = w1 + 2 * mx, A = h1 + 2 * my, x0 = mon.left + 8 + mg, y0 = mon.top + 8 + mg,
            x = std::clamp((int)(sel.left + sel.right - W) / 2, x0, std::max(x0, x0 + lw - W)),
            y = std::clamp((int)(sel.top + sel.bottom - A) / 2, y0, std::max(y0, y0 + lh - A));
        for (size_t i = 0, n = (size_t)f->w * f->h; i < n; i++)
            f->px[i] = 0xffffffff;
        if (w1 == w && h1 == h)
            BitBlt(f->dc, x + mx, y + my, w, h, foto->dc, sel.left, sel.top, SRCCOPY);
        else {
            SetStretchBltMode(f->dc, HALFTONE);
            SetBrushOrgEx(f->dc, 0, 0, nullptr);
            StretchBlt(f->dc, x + mx, y + my, w1, h1, foto->dc, sel.left, sel.top, w, h, SRCCOPY);
        }
        GdiFlush();
        fK = k;
        fDe = {sel.left, sel.top};
        fPara = {x + mx, y + my};
        selOrig = sel;
        fotoOrig = foto;
        foto = f;
        folha = true;
        sel = RECT{x, y, x + W, y + A};
        leva(k, fDe, fPara);
    }
    estiloJunto = 0;
    posicionaBarra();
    redesenha();
}

static void escolhe(int f) {
    encerra();
    ferr = f;
    larga();
    if (ferr == F_CAIXA || ferr == F_CIRC)
        varCx = ferr;
    if (semEstilo())
        painelAberto = false;
    if (f == F_SETA || f == F_LINHA)
        varSeta = f;
    if (f == F_TARJA || f == F_BLUR)
        varEsc = f;
    if (sobre >= 0)
        sobre = varia(sobre == F_LINHA ? F_SETA : sobre == F_BLUR ? F_TARJA : sobre == F_CIRC ? F_CAIXA : sobre);
    redesenhaArea();
}

static void botao(int i) {
    if (i == B_COR) {
        if (!semEstilo())
            abrePainel(!painelAberto);
        return;
    }
    if (i == B_PASTA) {
        menuPasta();
        return;
    }
    if (i == F_TEXTO && ferr == F_TEXTO) {
        txtFundo = !txtFundo;
        aplicaEstilo(E_FUNDO);
        return;
    } // vale também para o texto que está sendo escrito
    if (i < B_COR) { // clicar de novo na mesma ferramenta troca para a segunda opção
        escolhe(i != ferr      ? i
                : i == F_SETA  ? F_LINHA
                : i == F_LINHA ? F_SETA
                : i == F_TARJA ? F_BLUR
                : i == F_BLUR  ? F_TARJA
                : i == F_CAIXA ? F_CIRC
                : i == F_CIRC  ? F_CAIXA
                               : i);
        return;
    }
    switch (i) {
    case B_DESF:
        anda(-1);
        break;
    case B_REF:
        anda(1);
        break;
    case B_LER:
        leTexto();
        break;
    case B_FIXAR:
        fixa();
        break;
    case B_OBS:
        obsidian(false);
        break;
    case B_ESP:
        trocaFolha();
        break;
    case B_MOLD:
        encerra();
        moldura = !moldura;
        posicionaBarra();
        redesenha();
        break;
    case B_COPIAR:
        if (copia())
            fecha();
        break;
    case B_SALVAR: {
        wstring q;
        if (salvaEm(pastaPadrao(), &q))
            terminaCom(L"Print salvo", q, q);
        break;
    }
    }
}

static int botaoEm(POINT p) {
    if (!temSel || !PtInRect(&barra, p))
        return -1;
    float x = (p.x - barra.left) / bE;
    for (auto &it : ITENS)
        if (x >= it.x - 1.5f && x < it.x + it.w + 1.5f)
            return varia(it.id);
    return NBOT;
}

static int alcaEm(POINT p) { // 1 esquerda, 2 direita, 4 cima, 8 baixo
    if (!temSel)
        return 0;
    int d = px(8 * esc);
    RECT g = infla(sel, d);
    if (!PtInRect(&g, p))
        return 0;
    int k = 0;
    if (abs(p.x - sel.left) <= d)
        k |= 1;
    else if (abs(p.x - sel.right) <= d)
        k |= 2;
    if (abs(p.y - sel.top) <= d)
        k |= 4;
    else if (abs(p.y - sel.bottom) <= d)
        k |= 8;
    return k;
}

static int textoEm(POINT p) {
    for (int i = (int)objs.size() - 1; i >= 0; i--)
        if (objs[i].t == F_TEXTO) {
            RECT r = objs[i].nota ? limites(objs[i]) : infla(caixaTexto(objs[i]), px(5 * esc));
            if (PtInRect(&r, p))
                return i;
        }
    return -1;
}

static void escolheEstas(const vector<int> &v) {
    if (v.size() != 1 || v[0] != marc)
        estiloJunto = 0;
    larga();
    if (v.size() == 1) {
        marc = v[0];
        vesteDe(objs[marc]);
    } else
        gr = v;
}

static void clicaPainel(POINT p) {
    int que = 0;
    float x = (p.x - painel.left) / bE;
    if (x >= 448) {
        ligaGota(true, false);
        return;
    }
    for (int i = 0; i < 8; i++)
        if (fabsf(x - (26 + i * 32)) <= 16) {
            cor = CORES[i];
            que |= E_COR;
        }
    if (x >= 341 && x < 374) {
        tam = std::max(1, tam - 1);
        que |= E_TAM;
    }
    if (x >= 408 && x < 441) {
        tam = std::min(15, tam + 1);
        que |= E_TAM;
    }
    aplicaEstilo(que);
}

static void aperta(POINT p) {
    if (cad) {
        fechaCaderno();
        return;
    }
    if (gota) {
        pegaPonto(p);
        return;
    }
    if (escArmado) {
        escArmado = false;
        aviso.clear();
    }
    if (painelAberto) {
        if (PtInRect(&painel, p)) {
            clicaPainel(p);
            return;
        }
        if (botaoEm(p) != B_COR)
            abrePainel(false);
    }
    int b = botaoEm(p);
    p0 = p;
    mexeu = false;
    if (b == B_ALCA || b == NBOT) {
        barP = {barra.left, barra.top};
        barAntes = barLivre;
        modo = M_BARRA;
        SetCapture(H);
        redesenha(&barra);
        return;
    }
    if (b >= 0) {
        botao(b);
        return;
    }
    if (int q = alt() ? 0 : alcaObj(p)) {
        movIdx = marc;
        alvo = {marc};
        original = antes = objs;
        rasc = objs[marc];
        if (rasc.t != F_SETA && rasc.t != F_LINHA) {
            RECT r = base(rasc);
            rasc.a = {r.left, r.top};
            rasc.b = {r.right, r.bottom};
        }
        alca = q;
        modo = M_ESTICA;
        SetCapture(H);
        return;
    }
    if (pegaRecente(p)) {
        pega(marc, {marc});
        return;
    }
    int k = alcaEm(p);
    if (ferr != F_MOVER && marc >= 0) {
        larga();
        redesenhaArea();
    }
    if (!temSel || (!k && !PtInRect(&sel, p) && objs.empty())) {
        if (temSel)
            redesenhaArea();
        if (folha)
            trocaFolha();
        temSel = barLivre = false;
        monitorDe(p);
        modo = M_SEL;
        sel = RECT{p.x, p.y, p.x, p.y};
        redesenha();
        SetCapture(H);
        return;
    }
    if (k) {
        encerra();
        larga();
        modo = M_REDIM;
        alca = k;
        sel0 = sel;
        SetCapture(H);
        redesenhaArea();
        return;
    }
    if (!PtInRect(&sel, p)) {
        encerra();
        return;
    }
    if (ferr == F_TEXTO || ferr == F_NOTA) {
        int i = textoEm(p);
        if (edit >= 0) {
            if (i == edit) {
                caret = ancora = acertaCaret(objs[edit], p);
                modo = M_SELTXT;
                piscaOn = true;
                SetCapture(H);
                redesenhaArea();
                return;
            }
            encerra();
            i = textoEm(p);
            if (i < 0)
                return;
        }
        if (i >= 0) {
            pega(i, {i});
            return;
        }
        Obj o;
        o.t = F_TEXTO;
        o.c = cor;
        o.tam = tam;
        o.e = esc;
        o.fundo = txtFundo;
        o.a = p;
        o.id = ++ultId;
        if (ferr == F_NOTA) {
            o.nota = o.fundo = true;
            o.larg = std::min(px(190 * esc), std::max(20, (int)(sel.right - sel.left) - 2 * folga(o)));
            o.altN = px(90 * esc);
        } else {
            Medidor m(o);
            o.a.y -= m.lh / 2;
        }
        ajusta(o);
        objs.push_back(o);
        comeca((int)objs.size() - 1, 0);
        return;
    }
    if (ferr == F_MOVER) {
        int i = objEm(p);
        auto v = escolhidas();
        auto onde = std::find(v.begin(), v.end(), i);
        bool ja = onde != v.end();
        if (i >= 0 && shift()) {
            if (ja)
                v.erase(onde);
            else
                v.push_back(i);
            escolheEstas(v);
            redesenhaArea();
            return;
        }
        if (i >= 0) {
            if (!ja || v.size() < 2) {
                v = {i};
                escolheEstas(v);
            }
            pega(i, v);
        } else {
            estiloJunto = 0;
            larga();
            if (ctrl() || objs.empty()) {
                modo = M_MOVAREA;
                sel0 = sel;
            } else {
                modo = M_LACO;
                rasc = Obj();
                rasc.b = p;
            }
            SetCapture(H);
        }
        if (semEstilo())
            painelAberto = false;
        redesenhaArea();
        return;
    }
    rasc = Obj();
    rasc.t = ferr;
    rasc.id = ++ultId;
    rasc.c = cor;
    rasc.tam = tam;
    rasc.e = esc;
    rasc.a = rasc.b = p;
    if (ferr == F_CANETA || ferr == F_MARCAR)
        rasc.p = {p};
    modo = M_DES;
    SetCapture(H);
    redesenhaArea();
}

static void direito(POINT p) {
    if (cad) {
        fechaCaderno();
        return;
    }
    if (gota) {
        bool c = gotaCad;
        saiGota();
        if (c)
            abreCaderno();
        return;
    }
    if (modo != M_NADA)
        return;
    int b = botaoEm(p);
    if (b == B_SALVAR || b == B_PASTA)
        menuPasta();
    else if (b == B_OBS) {
        encerra();
        auto v = cofres();
        if (v.size() > 1)
            obsidian(true);
        else
            obsidian(false);
    } else if (b < 0 && (!temSel || !PtInRect(&sel, p)) && objs.empty())
        fecha(); // com anotações, só o Esc fecha
}

static void cursor(POINT p) {
    if (gota) {
        SetCursor(LoadCursorW(nullptr, IDC_CROSS));
        return;
    }
    LPCWSTR c = IDC_CROSS;
    int k;
    int b = botaoEm(p);
    if (modo == M_BARRA || b == B_ALCA || b == NBOT)
        c = IDC_SIZEALL;
    else if (b >= 0 || (painelAberto && PtInRect(&painel, p)))
        c = IDC_HAND;
    else if ((k = alcaObj(p)) && (objs[marc].t == F_SETA || objs[marc].t == F_LINHA))
        c = IDC_SIZEALL;
    else if (!k && pegaRecente(p))
        c = IDC_SIZEALL;
    else if (k || (k = alcaEm(p)))
        c = (k == 5 || k == 10) ? IDC_SIZENWSE : (k == 6 || k == 9) ? IDC_SIZENESW : (k & 3) ? IDC_SIZEWE : IDC_SIZENS;
    else if (temSel && !PtInRect(&sel, p))
        c = objs.empty() ? IDC_CROSS : IDC_ARROW;
    else if (temSel && ferr == F_MOVER)
        c = objs.empty() || ctrl() || objEm(p) >= 0 ? IDC_SIZEALL : IDC_ARROW;
    else if (temSel && (ferr == F_TEXTO || ferr == F_NOTA)) {
        int i = textoEm(p);
        c = i >= 0 && i != edit ? IDC_SIZEALL : IDC_IBEAM;
    }
    SetCursor(LoadCursorW(nullptr, c));
}

static void move(POINT p) {
    if (gota) {
        RECT z = zonaLupa(gotaP);
        redesenha(&z);
        gotaP = p;
        z = zonaLupa(p);
        redesenha(&z);
        return;
    }
    if (abs(p.x - p0.x) + abs(p.y - p0.y) > 4)
        mexeu = true;
    RECT tela = {0, 0, foto->w, foto->h};
    switch (modo) {
    case M_NADA: {
        int b = botaoEm(p);
        if (b == NBOT)
            b = -1;
        if (b != sobre) {
            sobre = b;
            redesenha(&barra);
            redesenha(&dicaR);
        }
        if (!temSel) {
            RECT a = mon;
            monitorDe(p);
            if (!EqualRect(&a, &mon))
                redesenha();
        }
        break;
    }
    case M_SEL: {
        RECT v = zonaSel();
        redesenha(&v);
        sel = norm(p0, prendeArea(p, tela));
        v = zonaSel();
        redesenha(&v);
        break;
    }
    case M_REDIM: {
        RECT v = zonaSel();
        redesenha(&v);
        RECT r = sel0;
        p = prendeArea(p, tela);
        int dx = p.x - p0.x, dy = p.y - p0.y, mn = px(10 * esc);
        if (alca & 1)
            r.left = std::clamp(r.left + dx, 0L, r.right - mn);
        if (alca & 2)
            r.right = std::clamp(r.right + dx, r.left + mn, tela.right);
        if (alca & 4)
            r.top = std::clamp(r.top + dy, 0L, r.bottom - mn);
        if (alca & 8)
            r.bottom = std::clamp(r.bottom + dy, r.top + mn, tela.bottom);
        sel = r;
        v = zonaSel();
        redesenha(&v);
        break;
    }
    case M_DES: {
        bool area = ehArea(rasc.t);
        p = area ? prendeArea(p, sel) : prende(p, sel);
        if (shift() && (area || rasc.t == F_LINHA || rasc.t == F_SETA))
            p = alinha(rasc.a, p, area);
    }
        rasc.b = p;
        if (!rasc.p.empty()) {
            if (p.x != rasc.p.back().x || p.y != rasc.p.back().y)
                rasc.p.push_back(p);
        }
        if (rasc.t == F_BLUR) {
            RECT r = norm(rasc.a, rasc.b);
            rasc.img = vazio(r) ? nullptr : desfoca(r, raioBlur(rasc));
        }
        redesenhaArea();
        break;
    case M_BARRA: {
        auto suja = [] {
            RECT q = infla(barra, px(14 * esc));
            redesenha(&q);
            redesenha(&dicaR);
            q = infla(painel, 2);
            redesenha(&q);
        };
        suja();
        POINT de = barP;
        barP = {de.x + p.x - p0.x, de.y + p.y - p0.y};
        barLivre = true;
        posicionaBarra();
        barP = de;
        suja();
        break;
    }
    case M_LACO:
        rasc.b = prende(p, sel);
        redesenhaArea();
        break;
    case M_ESTICA:
        if (mexeu) {
            objs = antes;
            Obj &o = objs[movIdx];
            bool ln = o.t == F_SETA || o.t == F_LINHA;
            p = ln ? prende(p, sel) : prendeArea(p, sel);
            POINT a = rasc.a, b = rasc.b;
            if (ln) {
                POINT &q = alca == 1 ? o.a : o.b;
                q = shift() ? alinha(alca == 1 ? o.b : o.a, p, false) : p;
                if (o.t == F_SETA)
                    gruda(o, alca == 2);
            } else {
                int mn = o.nota ? px(90 * o.e) : 4;
                if (alca & 1)
                    a.x = std::min(p.x, b.x - mn);
                if (alca & 2)
                    b.x = std::max(p.x, a.x + mn);
                if (alca & 4)
                    a.y = std::min(p.y, b.y - mn);
                if (alca & 8)
                    b.y = std::max(p.y, a.y + mn);
                if (o.nota) {
                    int f = folga(o);
                    o.a = {a.x + f, a.y + f};
                    o.larg = b.x - a.x - 2 * f;
                    o.altN = b.y - a.y - 2 * f;
                } else {
                    o.a = a;
                    o.b = b;
                    refazBlur(o);
                }
                regruda({movIdx});
            }
            redesenhaArea();
        }
        break;
    case M_MOVOBJ:
        if (mexeu) {
            if (vaiDuplicar) {
                vaiDuplicar = false;
                duplica();
                antes = objs;
            }
            p = prende(p, sel);
            objs = antes;
            for (int i : alvo)
                desloca(objs[i], antes[i], p.x - p0.x, p.y - p0.y);
            regruda(alvo);
            redesenhaArea();
        }
        break;
    case M_MOVAREA:
        if (mexeu) {
            RECT v = zonaSel();
            redesenha(&v);
            int dx = std::clamp((int)(p.x - p0.x), -(int)sel0.left, (int)(tela.right - sel0.right)),
                dy = std::clamp((int)(p.y - p0.y), -(int)sel0.top, (int)(tela.bottom - sel0.bottom));
            sel = sel0;
            OffsetRect(&sel, dx, dy);
            v = zonaSel();
            redesenha(&v);
        }
        break;
    case M_SELTXT:
        caret = acertaCaret(objs[edit], p);
        redesenhaArea();
        break;
    }
}

static void solta(POINT p) {
    int m = modo;
    modo = M_NADA;
    if (m == M_NADA)
        return;
    ReleaseCapture();
    if (m == M_SEL) {
        int mn = px(10 * esc);
        if (sel.right - sel.left < mn || sel.bottom - sel.top < mn) {
            monitorDe(p);
            sel = mon;
        }
        temSel = true;
        posicionaBarra();
        redesenha();
    } else if (m == M_REDIM) {
        posicionaBarra();
        redesenha();
    } else if (m == M_DES) {
        RECT r = norm(rasc.a, rasc.b);
        bool area = ehArea(rasc.t);
        bool vale =
            rasc.t == F_NUM || !rasc.p.empty() || (area ? (r.right - r.left > 2 && r.bottom - r.top > 2) : mexeu);
        if (vale) {
            bool risco = !rasc.p.empty();
            if (rasc.t == F_SETA) {
                gruda(rasc, false);
                gruda(rasc, true);
            }
            objs.push_back(rasc);
            guarda();
            if (!risco)
                marc = (int)objs.size() - 1;
        }
        rasc = Obj(); // já fica escolhida; risco não, para poder continuar por cima
        redesenhaArea();
    } else if (m == M_MOVAREA) {
        if (mexeu) {
            posicionaBarra();
            redesenha();
        }
    } else if (m == M_BARRA) {
        if (barLivre)
            barP = {barra.left, barra.top};
        redesenha(&barra);
    } else if (m == M_ESTICA || (m == M_MOVOBJ && mexeu)) {
        if (mexeu) {
            for (int i : alvo)
                ajusta(objs[i]);
            regruda(alvo, m != M_ESTICA);
            guarda();
            redesenhaArea();
        }
    } else if (m == M_LACO) {
        larga();
        if (mexeu) {
            RECT r = infla(norm(p0, rasc.b), 1);
            vector<int> v;
            for (size_t i = 0; i < objs.size(); i++) {
                RECT q = limites(objs[i]), u;
                if (!IntersectRect(&q, &q, &sel)) // o laço não sai da área
                    continue;
                UnionRect(&u, &r, &q);
                if (EqualRect(&u, &r))
                    v.push_back((int)i);
            }
            escolheEstas(v);
        }
        rasc = Obj();
        redesenhaArea();
    } else if (m == M_MOVOBJ && !gr.empty()) {
        escolheEstas({movIdx});
        redesenhaArea();
    } // clique numa das várias: fica só ela
    else if (m == M_MOVOBJ && objs[movIdx].t == F_TEXTO) { // clique: com Texto edita; com Mover, só no segundo
        DWORD t = GetTickCount();
        bool dois = cliqueI == movIdx && t - cliqueT <= GetDoubleClickTime();
        cliqueT = t;
        cliqueI = movIdx;
        int i = movIdx;
        if (ferr == F_TEXTO || ferr == F_NOTA || dois) {
            cliqueI = -1;
            if (ferr == F_MOVER)
                escolhe(objs[i].nota ? F_NOTA : F_TEXTO);
            comeca(i, acertaCaret(objs[i], p));
        }
    }
}

static void teclaTexto(WPARAM k) {
    Obj &o = objs[edit];
    size_t n = o.s.size();
    bool s = shift();
    auto L = linhas(o);
    size_t li = 0;
    for (size_t i = 0; i < L.size(); i++)
        if (caret >= L[i].i)
            li = i;
    auto vai = [&](size_t c) {
        caret = c;
        if (!s)
            ancora = c;
        piscaOn = true;
        redesenhaArea();
    };
    switch (k) {
    case VK_ESCAPE: {
        int i = edit;
        bool fica = !o.s.empty();
        encerra();
        if (fica) {
            marc = i;
            vesteDe(objs[i]);
            redesenhaArea();
        }
        return;
    }
    case VK_LEFT:
        if (caret != ancora && !s)
            vai(std::min(caret, ancora));
        else if (caret)
            vai(caret - (meioPar(o.s, caret - 1) ? 2 : 1));
        return;
    case VK_RIGHT:
        if (caret != ancora && !s)
            vai(std::max(caret, ancora));
        else if (caret < n)
            vai(caret + (meioPar(o.s, caret + 1) ? 2 : 1));
        return;
    case VK_HOME:
        vai(L[li].i);
        return;
    case VK_END:
        vai(fimLinha(o.s, L, li));
        return;
    case VK_UP:
    case VK_DOWN: {
        int lh;
        POINT c = posCaret(o, caret, &lh);
        c.y += k == VK_UP ? -lh / 2 : lh * 3 / 2;
        vai(acertaCaret(o, c));
        return;
    }
    case VK_BACK:
        if (caret == ancora && caret)
            ancora = caret - (meioPar(o.s, caret - 1) ? 2 : 1);
        apagaSel();
        redesenhaArea();
        return;
    case VK_DELETE:
        if (caret == ancora && caret < n)
            ancora = caret + (meioPar(o.s, caret + 1) ? 2 : 1);
        apagaSel();
        redesenhaArea();
        return;
    }
}

static void tecla(WPARAM k) {
    if (cad) {
        SetFocus(cadL);
        return;
    }
    if (gota) {
        if (k == VK_SHIFT || k == VK_CONTROL || k == VK_MENU)
            return;
        bool c = gotaCad;
        saiGota();
        if (k == VK_ESCAPE || k == 'I') {
            if (c)
                abreCaderno();
            return;
        }
    }
    bool armado = escArmado && !aviso.empty();
    if (escArmado && k != VK_CONTROL && k != VK_SHIFT && k != VK_MENU) {
        escArmado = false;
        aviso.clear();
        redesenhaArea();
    }
    if (modo != M_NADA && modo != M_SEL) { // no meio de um arraste, só o Esc vale, e cancela o arraste
        if (k == VK_ESCAPE) {
            SendMessageW(H, WM_CAPTURECHANGED, 0, 0);
            ReleaseCapture();
        }
        return;
    }
    if (modo == M_SEL && k != VK_ESCAPE)
        return;
    if (ctrl()) {
        if (edit >= 0) {
            if (k == 'A') {
                ancora = 0;
                caret = objs[edit].s.size();
                redesenhaArea();
                return;
            }
            if (k == 'V') {
                cola();
                return;
            }
            if ((k == 'C' || k == 'X') && caret != ancora) {
                copiaTexto();
                if (k == 'X') {
                    apagaSel();
                    redesenhaArea();
                }
                return;
            }
        }
        if (!temSel)
            return;
        if (k == 'A') {
            escolhe(F_MOVER);
            vector<int> v;
            for (size_t i = 0; i < objs.size(); i++)
                v.push_back((int)i);
            escolheEstas(v);
            redesenhaArea();
            return;
        }
        switch (k) {
        case 'Z':
            botao(shift() ? B_REF : B_DESF);
            break;
        case 'Y':
            botao(B_REF);
            break;
        case 'C':
            botao(B_COPIAR);
            break;
        case 'S':
            botao(B_SALVAR);
            break;
        case 'D':
            menuPasta();
            break;
        }
        return;
    }
    if (edit >= 0) {
        teclaTexto(k);
        return;
    }
    if (k == VK_ESCAPE) {
        if (painelAberto)
            abrePainel(false);
        else if ((marc >= 0 || !gr.empty()) && ferr == F_MOVER) {
            larga();
            redesenhaArea();
        } else if (objs.empty() || armado)
            fecha();
        else {
            avisa(L"Aperte Esc de novo para descartar as anotações");
            escArmado = true;
        }
        return;
    }
    if (k == VK_RETURN && temSel) {
        botao(B_COPIAR);
        return;
    }
    if ((k == VK_DELETE || k == VK_BACK) && marc < 0 && gr.empty() && !objs.empty() && objs.back().t == ferr &&
        !objs.back().p.empty())
        marc = (int)objs.size() - 1; // o último risco da caneta
    if (k == VK_DELETE || k == VK_BACK) {
        auto v = escolhidas();
        if (v.empty())
            return;
        std::sort(v.begin(), v.end());
        for (size_t i = v.size(); i-- > 0;)
            objs.erase(objs.begin() + v[i]);
        larga();
        regruda({});
        guarda();
        redesenhaArea();
        return;
    }
    if (k == 'I') {
        ligaGota(false, false);
        return;
    }
    if (!temSel) {
        if (k == VK_RETURN) {
            sel = mon;
            temSel = true;
            posicionaBarra();
            redesenha();
        }
        return;
    }
    static const char T[] = "TALRPMNXBVCS";
    for (int i = 0; i < 12; i++)
        if (k == (WPARAM)T[i]) {
            escolhe(i);
            return;
        }
    if (k == 'E' || k == 'F' || k == 'O' || k == 'G' || k == 'W') {
        botao(k == 'E' ? B_LER : k == 'F' ? B_FIXAR : k == 'O' ? B_OBS : k == 'W' ? B_ESP : B_MOLD);
        return;
    }
    int dx = (k == VK_RIGHT) - (k == VK_LEFT), dy = (k == VK_DOWN) - (k == VK_UP);
    if (dx || dy) {
        auto v = escolhidas();
        if (!v.empty()) {
            antes = objs;
            int q = shift() ? 10 : 1;
            for (int i : v)
                desloca(objs[i], antes[i], dx * q, dy * q);
            regruda(v);
            if (estiloJunto == 2)
                hist[hpos] = objs;
            else
                guarda();
            estiloJunto = 2;
            redesenhaArea();
            return;
        }
    }
    if (dx || dy) {
        RECT r = sel;
        if (shift()) {
            r.right += dx;
            r.bottom += dy;
        } else
            OffsetRect(&r, dx, dy);
        if (r.left >= 0 && r.top >= 0 && r.right <= foto->w && r.bottom <= foto->h &&
            r.right - r.left >= px(10 * esc) && r.bottom - r.top >= px(10 * esc)) {
            sel = r;
            posicionaBarra();
            redesenha();
        }
    }
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r = ps.rcPaint;
        int w1 = r.right - r.left, h1 = r.bottom - r.top;
        if (w1 > 0 && h1 > 0) {
            if (!fundo || fundo->w < w1 || fundo->h < h1) {
                int a = std::max(w1, fundo ? fundo->w : 0), b = std::max(h1, fundo ? fundo->h : 0);
                fundo.reset();
                fundo = std::make_shared<Dib>(a, b);
            }
            if (fundo->ok()) {
                pinta(fundo->dc, r.left, r.top, r);
                BitBlt(dc, r.left, r.top, w1, h1, fundo->dc, 0, 0, SRCCOPY);
            }
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        aperta(p);
        return 0;
    case WM_MOUSEMOVE:
        move(p);
        return 0;
    case WM_LBUTTONUP:
        solta(p);
        return 0;
    case WM_CAPTURECHANGED:
        if (modo != M_NADA && (HWND)l != h) {
            if (modo == M_SEL) {
                sel = RECT{};
            }
            if (modo == M_MOVOBJ || modo == M_ESTICA) {
                if (objs.size() != original.size())
                    larga();
                objs = original;
            }
            if (modo == M_MOVAREA)
                sel = sel0;
            if (modo == M_BARRA)
                barLivre = barAntes;
            if (modo == M_REDIM || modo == M_MOVAREA || modo == M_BARRA)
                posicionaBarra();
            modo = M_NADA;
            redesenha();
        }
        return 0;
    case WM_SETCURSOR: {
        if (LOWORD(l) != HTCLIENT || ocupado)
            break;
        POINT c;
        GetCursorPos(&c);
        ScreenToClient(h, &c);
        cursor(c);
        return TRUE;
    }
    case WM_RBUTTONUP:
        direito(p);
        return 0;
    case WM_MOUSEWHEEL:
        if (!gota && !cad && temSel && modo == M_NADA && !semEstilo()) {
            tam = std::clamp(tam + (GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1), 1, 15);
            painelAberto = true;
            aplicaEstilo(E_TAM);
        }
        return 0;
    case WM_KEYDOWN:
        tecla(w);
        return 0;
    case WM_CHAR:
        if (edit >= 0 && !ctrl()) {
            if (w == '\r')
                insere(L"\n");
            else if (w >= 32 && w != 127)
                insere(wstring(1, (wchar_t)w));
        }
        return 0;
    case WM_TIMER:
        if (w == 2) {
            KillTimer(h, 2);
            escArmado = false;
            aviso.clear();
            redesenhaArea();
            return 0;
        }
        if (edit >= 0) {
            piscaOn = !piscaOn;
            int lh;
            POINT c = posCaret(objs[edit], caret, &lh);
            RECT r = {c.x - 1, c.y, c.x + px(4 * esc), c.y + lh};
            redesenha(&r);
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((w & 0xfff0) == SC_KEYMENU)
            return 0;
        break; // Alt duplica; não deve abrir menu
    case WM_DPICHANGED:
        return 0; // a janela cobre todos os monitores; não deixa o Windows redimensionar
    case WM_DISPLAYCHANGE:
        if (cad)
            fechaCaderno();
        else if (objs.empty() && !gotaCad) {
            fecha();
            return 0;
        }
        SetWindowPos(h, HWND_TOPMOST, vx, vy, foto->w, foto->h, SWP_NOACTIVATE);
        return 0; // não joga fora o que já foi anotado ou escrito
    case WM_DESTROY:
        if (!fixado)
            PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void iniciaCaptura(PDib f) {
    foto = f;
    preto = std::make_shared<Dib>(1, 1);
    preto->px[0] = 0;
    hist = {{}};
    hpos = 0;
    barLivre = folha = false;
    fotoOrig.reset();
    larga();
    pegas.clear();
    gota = cadTem = false;
}

// ---------- trocar o atalho ----------
static UINT aT, aM;
static wstring aNome, aMsg;
static bool aErro;
static int aSobre = -1;
static HWND vigia;
static const float AW = 470, AH = 206;
static const RECT A_USAR = {358, 152, 446, 186}, A_CANC = {262, 152, 350, 186};

static wstring nomeTecla(UINT t, UINT m) {
    wstring s;
    if (m & MOD_CONTROL)
        s += L"Ctrl + ";
    if (m & MOD_ALT)
        s += L"Alt + ";
    if (m & MOD_SHIFT)
        s += L"Shift + ";
    if (m & MOD_WIN)
        s += L"Win + ";
    if (t == VK_SNAPSHOT)
        return s + L"Print Screen";
    if (t == VK_PAUSE)
        return s + L"Pause";
    if (t >= VK_F1 && t <= VK_F24)
        return s + L"F" + std::to_wstring(t - VK_F1 + 1);
    UINT sc = MapVirtualKeyW(t, MAPVK_VK_TO_VSC_EX);
    LONG lp = (LONG)((sc & 0xff) << 16);
    if ((sc & 0xff00) == 0xe000 || (t >= VK_PRIOR && t <= VK_DELETE))
        lp |= 1 << 24;
    wchar_t b[64];
    return s + (GetKeyNameTextW(lp, b, 64) > 0 ? b : L"tecla " + std::to_wstring(t));
}

static bool precisaMod(UINT t) {
    return !(t == VK_SNAPSHOT || t == VK_PAUSE || t == VK_SCROLL || t == VK_INSERT || (t >= VK_F1 && t <= VK_F24));
}

static bool ehMod(UINT t) {
    return t == VK_CONTROL || t == VK_SHIFT || t == VK_MENU || t == VK_LWIN || t == VK_RWIN || t == VK_CAPITAL ||
           t == VK_NUMLOCK;
}

static void escolheTecla(HWND h, UINT t, UINT m) {
    if (!t || ehMod(t))
        return;
    if (precisaMod(t) && !(m & (MOD_CONTROL | MOD_ALT | MOD_WIN))) {
        aErro = true;
        aMsg = L"Essa tecla sozinha atrapalharia a digitação. Junte com Ctrl ou Alt.";
    } else {
        aT = t;
        aM = m;
        aNome = nomeTecla(t, m);
        aErro = false;
        aMsg = L"Clique em Usar para confirmar.";
    }
    InvalidateRect(h, nullptr, FALSE);
}

static void confirmaTecla(HWND h) {
    if (!aT) {
        aErro = true;
        aMsg = L"Aperte primeiro a tecla que você quer usar.";
        InvalidateRect(h, nullptr, FALSE);
        return;
    }
    DWORD_PTR r = 1;
    if (vigia && !SendMessageTimeoutW(vigia, WM_NOVA_TECLA, aT, aM, SMTO_ABORTIFHUNG, 3000, &r))
        r = 0;
    if (!r) {
        aErro = true;
        aMsg = aNome + L" já é usado por outro programa. Tente outra.";
        SendMessageTimeoutW(vigia, WM_PAUSA, 1, 0, SMTO_ABORTIFHUNG, 3000, &r);
        InvalidateRect(h, nullptr, FALSE);
        return;
    }
    if (!(gravaIni(L"atalho", L"tecla", std::to_wstring(aT)) && gravaIni(L"atalho", L"mods", std::to_wstring(aM)) &&
          gravaIni(L"atalho", L"nome", aNome))) {
        aErro = true;
        aMsg = L"Não consegui guardar o atalho nesta pasta.";
        InvalidateRect(h, nullptr, FALSE);
        return;
    }
    DestroyWindow(h);
}

static void pintaAtalho(HDC dc, float e) {
    G::Graphics g(dc);
    prepara(g);
    g.ScaleTransform(e, e);
    g.Clear(G::Color(FUNDO));
    escreve(g, L"Mudar atalho", 24, 16, 17, TEXTO, false, G::FontStyleBold);
    escreve(g, L"Aperte a tecla que vai tirar o print", 24, 42, 13, APAGADO, false);
    bloco(g, 24, 70, 422, 42, 5, PAINEL, ROXO);
    escreve(g, aNome.c_str(), AW / 2, 80, 16, TEXTO, true, G::FontStyleBold);
    escreve(g, aMsg.c_str(), 24, 121, 12.5f, aErro ? 0xffff8f88 : APAGADO, false);
    botaoTexto(g, A_USAR, L"Usar", aSobre == 0 ? ROXO_SOBRE : ROXO_BOTAO, 0xffffffff);
    botaoTexto(g, A_CANC, L"Cancelar", aSobre == 1 ? 0xff454545 : BOTAO, TEXTO);
}

static LRESULT CALLBACK procAtalho(HWND h, UINT m, WPARAM w, LPARAM l) {
    float e = GetDpiForWindow(h) / 96.f;
    POINT p = {(LONG)(GET_X_LPARAM(l) / e), (LONG)(GET_Y_LPARAM(l) / e)};
    auto mods = [] {
        return (UINT)((GetKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) | (GetKeyState(VK_MENU) < 0 ? MOD_ALT : 0) |
                      (GetKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0) |
                      ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) < 0 ? MOD_WIN : 0));
    };
    switch (m) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
        return pintaJanela(h, [&](HDC dc, RECT) { pintaAtalho(dc, e); });
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (!mods() && w == VK_ESCAPE)
            DestroyWindow(h);
        else if (!mods() && w == VK_RETURN)
            confirmaTecla(h);
        else if (w != VK_SNAPSHOT)
            escolheTecla(h, (UINT)w, mods());
        return 0;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (w == VK_SNAPSHOT)
            escolheTecla(h, VK_SNAPSHOT, mods());
        return 0; // Print Screen só avisa ao soltar
    case WM_PRINT_APERTADO:
        escolheTecla(h, VK_SNAPSHOT, (UINT)w);
        return 0;
    case WM_MOUSEMOVE: {
        int s = PtInRect(&A_USAR, p) ? 0 : PtInRect(&A_CANC, p) ? 1 : -1;
        if (s != aSobre) {
            aSobre = s;
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (PtInRect(&A_USAR, p))
            confirmaTecla(h);
        else if (PtInRect(&A_CANC, p))
            DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void registra(LPCWSTR n, WNDPROC p) {
    WNDCLASSEXW c = {sizeof c};
    c.lpfnWndProc = p;
    c.hInstance = hInst;
    c.lpszClassName = n;
    c.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&c);
}

static void laco() {
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
}

static void telaAtalho() {
    vigia = FindWindowW(CLASSE_VIGIA, nullptr);
    DWORD_PTR r;
    if (vigia)
        SendMessageTimeoutW(vigia, WM_PAUSA, 1, 0, SMTO_ABORTIFHUNG, 3000, &r);
    aNome = lerIni(L"atalho", L"nome");
    if (aNome.empty())
        aNome = L"Print Screen";
    aMsg = L"Esse é o atalho atual.";
    registra(CLASSE_ATALHO, procAtalho);
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    POINT c;
    GetCursorPos(&c);
    HMONITOR mo = MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfoW(mo, &mi);
    UINT d = 96, dy;
    GetDpiForMonitor(mo, MDT_EFFECTIVE_DPI, &d, &dy);
    RECT q = {0, 0, px(AW * d / 96), px(AH * d / 96)};
    AdjustWindowRectExForDpi(&q, st, FALSE, 0, d);
    int w = q.right - q.left, h = q.bottom - q.top;
    HWND j = CreateWindowExW(0, CLASSE_ATALHO, L"Printsy", st, (mi.rcWork.left + mi.rcWork.right - w) / 2,
                             (mi.rcWork.top + mi.rcWork.bottom - h) / 2, w, h, nullptr, nullptr, hInst, nullptr);
    BOOL esc1 = TRUE;
    DwmSetWindowAttribute(j, 20, &esc1, sizeof esc1); // barra de título escura
    ShowWindow(j, SW_SHOW);
    SetForegroundWindow(j);
    laco();
    if (vigia)
        SendMessageTimeoutW(vigia, WM_PAUSA, 0, 0, SMTO_ABORTIFHUNG, 3000, &r);
}

static void preparaCaminhos() {
    wchar_t b[MAX_PATH];
    GetModuleFileNameW(nullptr, b, MAX_PATH);
    dirApp = b;
    dirApp.resize(dirApp.rfind(L'\\'));
    ini = dirApp + L"\\printsy.ini";
    PWSTR q = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &q)))
        arqCofres = wstring(q) + L"\\obsidian\\obsidian.json";
    CoTaskMemFree(q);
}

#ifdef TESTE
#include "../testes/teste.inc"
#else
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, LPWSTR arg, int) {
    hInst = hi;
    if (wcsstr(arg, L"/aviso")) {
        preparaCaminhos();
        ULONG_PTR tk;
        G::GdiplusStartupInput gi;
        G::GdiplusStartup(&tk, &gi, nullptr);
        telaAviso();
        ExitProcess(0);
    } // sem mutex: o aviso não segura a captura
    mutexEd = CreateMutexW(nullptr, FALSE, L"PrintsyEditorUnico");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND a = FindWindowW(CLASSE_ATALHO, nullptr)) {
            ShowWindow(a, SW_RESTORE);
            SetForegroundWindow(a);
            return 0;
        }
        return 0;
    }
    preparaCaminhos();
    PDib f;
    bool cap = !wcschr(arg, L'/');
    if (cap) { // a foto vem antes de tudo, para pegar a tela como estava
        vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        f = std::make_shared<Dib>(GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN));
        HDC t = GetDC(nullptr);
        bool ok = f->ok() && BitBlt(f->dc, 0, 0, f->w, f->h, t, vx, vy, SRCCOPY | CAPTUREBLT);
        ReleaseDC(nullptr, t);
        if (!ok) {
            erro(L"Não consegui capturar a tela.");
            return 1;
        }
        GdiFlush();
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ULONG_PTR tk;
    G::GdiplusStartupInput gi;
    G::GdiplusStartup(&tk, &gi, nullptr);
    if (cap) {
        iniciaCaptura(f);
        leEstilo();
        registra(L"PrintsyEditor", proc);
        POINT c;
        GetCursorPos(&c);
        c.x -= vx;
        c.y -= vy;
        monitorDe(c);
        H = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"PrintsyEditor", L"Printsy", WS_POPUP, vx, vy, f->w,
                            f->h, nullptr, nullptr, hInst, nullptr);
        if (!H)
            return 1;
        ShowWindow(H, SW_SHOW);
        SetForegroundWindow(H);
        SetFocus(H);
        UpdateWindow(H);
        laco();
    } else if (wcsstr(arg, L"/atalho"))
        telaAtalho();
    else if (wcsstr(arg, L"/pasta")) {
        wstring p = pastaPadrao();
        SHCreateDirectoryExW(nullptr, p.c_str(), nullptr);
        if ((INT_PTR)ShellExecuteW(nullptr, L"open", p.c_str(), nullptr, nullptr, SW_SHOW) <= 32)
            erro(L"Não consegui abrir a pasta:\n" + p);
    }
    ExitProcess(0);
}
#endif
