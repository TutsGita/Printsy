// Teste do editor. Roda numa estação de janelas própria: não aparece na tela nem toca na área de transferência do
// usuário.
#include <stdio.h>
#include <psapi.h>
static int falhas, total;
static wstring saida, curta; // curta: o caminho da pasta de saída pode passar do limite de 260 letras
#define OK(c, n)                                                                                                       \
    do {                                                                                                               \
        bool _v = (c);                                                                                                 \
        total++;                                                                                                       \
        if (!_v)                                                                                                       \
            falhas++;                                                                                                  \
        printf("%s  %s\n", _v ? "PASS" : "FAIL", n);                                                                   \
    } while (0)

static void ev(UINT m, int x, int y) {
    SendMessageW(H, m, 0, MAKELPARAM(x, y));
}

static void clique(int x, int y) {
    ev(WM_LBUTTONDOWN, x, y);
    ev(WM_LBUTTONUP, x, y);
}

static void arrasta(int a, int b, int c, int d) {
    ev(WM_LBUTTONDOWN, a, b);
    for (int i = 1; i <= 6; i++)
        ev(WM_MOUSEMOVE, a + (c - a) * i / 6, b + (d - b) * i / 6);
    ev(WM_LBUTTONUP, c, d);
}

static void bt(WPARAM k, bool c = false, bool s = false) {
    tCtrl = c;
    tShift = s;
    SendMessageW(H, WM_KEYDOWN, k, 0);
    tCtrl = tShift = false;
}

static void digita(const wchar_t *s) {
    for (; *s; s++)
        SendMessageW(H, WM_CHAR, *s == L'\n' ? L'\r' : *s, 0);
}

static void bot(int i) {
    clique(barra.left + px(centroX(i) * bE), (barra.top + barra.bottom) / 2);
}

static DWORD px3(const PDib &d, int x, int y) {
    return d->px[(size_t)y * d->w + x] & 0xffffff;
}

static size_t difs(const PDib &a, const PDib &b) {
    size_t n = 0;
    for (size_t i = 0; i < (size_t)a->w * a->h; i++)
        n += (a->px[i] & 0xffffff) != (b->px[i] & 0xffffff);
    return n;
}

static void png(const Dib &d, const wchar_t *n) {
    static const CLSID P = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    GdiFlush();
    G::Bitmap b(d.w, d.h, d.w * 4, PixelFormat32bppRGB, (BYTE *)d.px);
    b.Save((saida + n).c_str(), &P, nullptr);
}

static void retrato(const wchar_t *n) {
    Dib d(foto->w, foto->h);
    pinta(d.dc, 0, 0, RECT{0, 0, d.w, d.h});
    png(d, n);
}

static bool aberta() {
    return IsWindow(H) && !fixado;
} // a captura continua na tela

static void nova(int w = 1600, int h = 1000, float e = 1) {
    if (fixado && IsWindow(H))
        DestroyWindow(H);
    pegas.clear();
    gota = false;
    marc = -1;
    txtFundo = escArmado = false;
    paleta = P_GERAL;
    cores[P_MARCA] = COR_MARCA;
    objs.clear();
    temSel = painelAberto = false;
    modo = M_NADA;
    edit = -1;
    sobre = -1;
    ferr = F_TEXTO;
    varSeta = F_SETA;
    varEsc = F_TARJA;
    varCx = F_CAIXA;
    gr.clear();
    moldura = fixado = false;
    aviso.clear();
    cor = CORES[0];
    tam = 3;
    fundo.reset();
    mon = RECT{0, 0, w, h};
    esc = e;
    auto f = std::make_shared<Dib>(w, h);
    RECT r = {0, 0, w, h};
    HBRUSH b = CreateSolidBrush(RGB(236, 239, 243));
    FillRect(f->dc, &r, b);
    DeleteObject(b);
    HFONT t = fonte(22, false);
    HGDIOBJ o = SelectObject(f->dc, t);
    SetBkMode(f->dc, TRANSPARENT);
    for (int y = 20; y < h - 30; y += 40)
        TextOutW(f->dc, 60, y, L"Pedido 1042 confirmado, retirada na loja das 9h às 18h. Senha: 7731-ABC", 72);
    SelectObject(f->dc, o);
    DeleteObject(t);
    GdiFlush();
    iniciaCaptura(f);
    H = CreateWindowExW(0, L"T", L"", WS_POPUP, 0, 0, w, h, nullptr, nullptr, hInst, nullptr);
}

#include "telas.inc"

int wmain() {
    SetConsoleOutputCP(CP_UTF8);
    setvbuf(stdout, nullptr, _IONBF, 0);
    hInst = GetModuleHandleW(nullptr);
    HWINSTA ws = CreateWindowStationW(nullptr, 0, WINSTA_ALL_ACCESS, nullptr);
    if (!ws || !SetProcessWindowStation(ws)) {
        printf("FAIL  isolamento %lu\n", GetLastError());
        return 2;
    }
    HDESK dk = CreateDesktopW(L"t", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (!dk || !SetThreadDesktop(dk)) {
        printf("FAIL  isolamento da mesa %lu\n", GetLastError());
        return 2;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    ULONG_PTR tk;
    G::GdiplusStartupInput gi;
    G::GdiplusStartup(&tk, &gi, nullptr);
    preparaCaminhos();
    saida = dirApp + L"\\";
    DeleteFileW(ini.c_str());
    registra(L"T", proc);
    if (wcsstr(GetCommandLineW(), L"/telas"))
        ExitProcess(geraTelas());

    auto comTecla = [&](bool &t, int a, int b, int c, int d) {
        t = true;
        arrasta(a, b, c, d);
        t = false;
    };
    nova();
    OK(H != nullptr, "janela criada");
    retrato(L"1-inicio.png");
    arrasta(200, 100, 1300, 700);
    OK(temSel && sel.left == 200 && sel.top == 100 && sel.right == 1300 && sel.bottom == 700, "seleciona arrastando");
    OK(barra.top >= sel.bottom && barra.bottom <= 1000, "barra fica embaixo da área");
    // texto
    clique(400, 200);
    OK(edit == 0, "um clique já abre o texto");
    digita(L"Ação rápida é fácil\nsegunda linha");
    OK(objs[0].s == L"Ação rápida é fácil\nsegunda linha", "acento e Enter no texto");
    bt(VK_HOME);
    bt(VK_DELETE);
    digita(L"S");
    OK(objs[0].s == L"Ação rápida é fácil\nSegunda linha", "corrige no meio do texto");
    bt(VK_UP);
    bt(VK_END);
    digita(L"!");
    OK(objs[0].s == L"Ação rápida é fácil!\nSegunda linha", "seta para cima e End");
    bt(VK_END, false, true);
    bt(VK_HOME, false, true);
    OK(caret != ancora, "seleciona trecho com Shift");
    retrato(L"2-texto.png");
    bt('C', true);
    bt(VK_END);
    bt('V', true);
    OK(objs[0].s == L"Ação rápida é fácil!Ação rápida é fácil!\nSegunda linha", "copia e cola texto");
    bt(VK_ESCAPE);
    OK(edit < 0 && objs.size() == 1 && IsWindow(H), "Esc termina o texto sem fechar");
    POINT a = objs[0].a;
    {
        RECT r = caixaTexto(objs[0]);
        arrasta(r.left + 20, r.top + 8, r.left + 120, r.top + 58);
    }
    OK(objs[0].a.x == a.x + 100 && objs[0].a.y == a.y + 50, "arrasta o texto");
    bt('Z', true);
    OK(objs[0].a.x == a.x, "desfaz o movimento");
    bt('Y', true);
    OK(objs[0].a.x == a.x + 100, "refaz o movimento");
    {
        RECT r = caixaTexto(objs[0]);
        clique(r.left + 20, r.top + 8);
    }
    OK(edit == 0, "clique no texto pronto reabre");
    bot(B_COR);
    OK(painelAberto && edit == 0, "painel de cor abre sem fechar o texto");
    clique(painel.left + px((26 + 4 * 32) * bE), painel.top + px(24 * bE));
    OK(objs[0].c == CORES[4], "troca a cor do texto");
    clique(painel.left + px(424 * bE), painel.top + px(24 * bE));
    OK(objs[0].tam == 4, "aumenta o texto pelo painel");
    retrato(L"3-painel.png");
    SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)-120), 0);
    OK(objs[0].tam == 3, "roda do mouse diminui");
    clique(1000, 650);
    OK(edit < 0 && objs.size() == 1, "clicar fora só encerra o texto");
    clique(1000, 650);
    clique(1000, 400);
    OK(objs.size() == 1, "texto vazio some");
    {
        size_t h0 = hpos;
        bt('Z', true);
        OK(hpos == h0 - 1 && objs[0].c == CORES[0], "desfaz cor e tamanho juntos");
        bt('Y', true);
    }
    // desenhos
    cor = CORES[0];
    bt('A');
    OK(ferr == F_SETA, "tecla A escolhe a seta");
    arrasta(700, 420, 520, 330);
    bot(F_CAIXA);
    OK(ferr == F_CAIXA, "botão Caixa");
    arrasta(230, 470, 560, 560);
    bt('P');
    arrasta(620, 480, 760, 560);
    bt('L');
    arrasta(800, 480, 950, 560);
    bt('M');
    arrasta(230, 392, 520, 392);
    OK(objs.size() == 6, "seta, caixa, caneta, linha e marca-texto criados");
    bt('L');
    {
        size_t n = objs.size();
        clique(900, 300);
        OK(objs.size() == n, "clique sem arrastar não cria linha solta");
    }
    // blur e tarja
    PDib antes = compoe();
    bt('B');
    arrasta(540, 570, 760, 630);
    PDib dep = compoe();
    RECT br = {540 - 200, 570 - 100, 760 - 200, 630 - 100};
    bool fora = false;
    size_t dentro = 0;
    for (int y = 0; y < dep->h; y++)
        for (int x = 0; x < dep->w; x++)
            if (px3(antes, x, y) != px3(dep, x, y)) {
                if (PtInRect(&br, POINT{x, y}))
                    dentro++;
                else {
                    if (!fora)
                        printf("      primeiro ponto fora: %d,%d (area %ld,%ld a %ld,%ld)\n", x, y, br.left, br.top,
                               br.right, br.bottom);
                    fora = true;
                }
            }
    int mn = 255, mx = 0;
    for (int x = br.left + 40; x < br.right - 40; x++) {
        int v = px3(dep, x, (br.top + br.bottom) / 2) & 255;
        mn = std::min(mn, v);
        mx = std::max(mx, v);
    }
    OK(dentro > 5000 && !fora, "blur muda só a área marcada");
    printf("      contraste no meio do blur: %d de 255\n", mx - mn);
    OK(mx - mn < 60, "blur deixa a letra ilegível");
    bt('X');
    cor = CORES[6];
    arrasta(760, 350, 1000, 400);
    PDib t = compoe();
    bool liso = true;
    for (int y = 255; y < 295; y++)
        for (int x = 565; x < 795; x++)
            liso &= px3(t, x, y) == 0x1e1e1e;
    OK(liso, "tarja cobre tudo com cor sólida");
    sobre = F_SETA;
    retrato(L"4-completo.png");
    sobre = -1;
    {
        size_t h0 = hpos;
        for (size_t i = 0; i < h0 + 3; i++)
            bt('Z', true);
        OK(objs.empty(), "desfaz tudo");
        PDib v = compoe();
        OK(px3(v, 600, 275) == px3(foto, 800, 375) && difs(v, t) > 0, "foto original intacta");
        for (size_t i = 0; i < h0 + 3; i++)
            bt('Y', true);
        OK(difs(compoe(), t) == 0, "refazer tudo volta igual");
    }
    arrasta(1300, 700, 1200, 650);
    OK(sel.right == 1200 && sel.bottom == 650, "puxa o canto da área");
    bt(VK_RIGHT);
    OK(sel.left == 201 && sel.right == 1201, "seta do teclado move a área");
    // copiar
    PDib esp = compoe();
    bot(B_COPIAR);
    OK(!IsWindow(H), "copiar fecha o editor");
    bool igual = false;
    if (OpenClipboard(nullptr)) {
        if (HANDLE h = GetClipboardData(CF_DIB)) {
            auto b = (BITMAPINFOHEADER *)GlobalLock(h);
            auto q = (DWORD *)(b + 1);
            igual = b->biWidth == esp->w && b->biHeight == esp->h;
            for (int y = 0; igual && y < esp->h; y++)
                igual = !memcmp(q + (size_t)y * esp->w, esp->px + (size_t)(esp->h - 1 - y) * esp->w, esp->w * 4);
            GlobalUnlock(h);
        }
        CloseClipboard();
    }
    OK(igual, "imagem copiada é idêntica, ponto a ponto");
    // salvar
    nova();
    arrasta(100, 100, 700, 400);
    wstring pasta = saida + L"Prints ação\\sub", f1, f2;
    PDib ref = compoe();
    OK(salvaEm(pasta, &f1) && salvaEm(pasta, &f2) && f1 != f2, "salva em pasta nova com acento, sem sobrescrever");
    {
        G::Bitmap b(f1.c_str());
        G::Color c;
        bool ig = b.GetWidth() == 600 && b.GetHeight() == 300;
        for (int y = 0; ig && y < 300; y += 3)
            for (int x = 0; x < 600; x++) {
                b.GetPixel(x, y, &c);
                ig &= (c.GetValue() & 0xffffff) == px3(ref, x, y);
            }
        OK(ig, "PNG salvo é idêntico");
    }
    DeleteFileW(f1.c_str());
    DeleteFileW(f2.c_str());
    ultimoErro.clear();
    OK(!salvaEm(L"Q:\\nao\\existe") && !ultimoErro.empty() && IsWindow(H), "pasta inválida avisa e não fecha");
    for (int i = 0; i < 7; i++)
        lembraPasta(L"C:\\Pasta ção " + std::to_wstring(i));
    lembraPasta(L"C:\\Pasta ção 4");
    {
        auto v = recentes();
        OK(v.size() == 5 && v[0] == L"C:\\Pasta ção 4" && v[1] == L"C:\\Pasta ção 6",
           "pastas recentes: 5, sem repetir, com acento");
    }
    gravaIni(L"pastas", L"padrao", pasta);
    OK(pastaPadrao() == pasta, "pasta padrão fica guardada");
    bt('S', true);
    OK(!aberta() && IsWindow(H) && cArq.find(L"Printsy_") != wstring::npos && !foto,
       "Ctrl+S salva, fecha a captura e mostra onde salvou");
    {
        Dib d(330, 86);
        pintaCartao(d.dc, 330, 86);
        png(d, L"10-cartao.png");
    }
    {
        WIN32_FIND_DATAW fd;
        HANDLE q = FindFirstFileW((pasta + L"\\Printsy_*.png").c_str(), &fd);
        OK(q != INVALID_HANDLE_VALUE, "arquivo do Ctrl+S existe");
        if (q != INVALID_HANDLE_VALUE) {
            FindClose(q);
            DeleteFileW((pasta + L"\\" + fd.cFileName).c_str());
        }
    }
    // cantos difíceis
    nova();
    clique(300, 300);
    OK(temSel && sel.right == 1600 && sel.bottom == 1000 && barra.bottom <= 1000,
       "um clique pega a tela inteira e a barra cabe");
    bt(VK_ESCAPE);
    OK(!IsWindow(H), "Esc fecha");
    nova(1080, 1920);
    arrasta(900, 1700, 1070, 1900);
    OK(barra.left >= 0 && barra.right <= 1080 && barra.bottom <= 1920, "barra cabe no monitor em pé");
    retrato(L"5-em-pe.png");
    fecha();
    nova(800, 600);
    arrasta(10, 10, 400, 300);
    OK(barra.left >= 0 && barra.right <= 800, "barra encolhe em tela pequena");
    fecha();
    OK(nomeTecla(VK_SNAPSHOT, 0) == L"Print Screen" &&
           nomeTecla(VK_F9, MOD_CONTROL | MOD_SHIFT) == L"Ctrl + Shift + F9" && nomeTecla('S', MOD_ALT) == L"Alt + S",
       "nomes das teclas");
    HWND j = CreateWindowExW(0, L"T", L"", WS_POPUP, 0, 0, 9, 9, nullptr, nullptr, hInst, nullptr);
    aT = 0;
    escolheTecla(j, 'G', 0);
    OK(!aT && aErro, "letra sozinha é recusada");
    escolheTecla(j, 'G', MOD_CONTROL | MOD_ALT);
    OK(aT == 'G' && !aErro, "Ctrl+Alt+G é aceito");
    {
        Dib d(px(AW), px(AH));
        aSobre = -1;
        pintaAtalho(d.dc, 1);
        png(d, L"6-atalho.png");
    }
    // achados da revisão
    nova();
    arrasta(100, 100, 700, 400);
    clique(200, 200);
    digita(L"abc def");
    clique(690, 390);
    bt('X');
    arrasta(500, 200, 900, 600);
    {
        PDib d = compoe();
        OK(px3(d, 599, 250) == 0x1e1e1e && px3(d, 550, 299) == 0x1e1e1e,
           "tarja alcança a última coluna e a última linha");
    }
    SendMessageW(H, WM_DISPLAYCHANGE, 0, 0);
    OK(IsWindow(H), "mudança de monitor não apaga o que foi anotado");
    if (IsWindow(H))
        fecha();
    nova();
    arrasta(800, 500, 1599, 999);
    OK(sel.right == 1600 && sel.bottom == 1000, "arrastar até o canto pega o último ponto da tela");
    fecha();
    nova();
    arrasta(0, 300, 7, 600);
    ev(WM_LBUTTONDOWN, 0, 450);
    ev(WM_MOUSEMOVE, 60, 450);
    ev(WM_LBUTTONUP, 60, 450);
    OK(sel.left >= 0 && sel.right - sel.left >= 10, "área mínima não gera medida inválida");
    fecha();
    nova();
    arrasta(100, 100, 700, 400);
    clique(200, 200);
    digita(L"abc def");
    {
        RECT r = caixaTexto(objs[0]);
        ev(WM_LBUTTONDOWN, r.left + 10, r.top + 8);
        bt(VK_ESCAPE);
        OK(!(edit < 0 && modo == M_SELTXT), "Esc não deixa seleção sem texto");
        {
            ev(WM_MOUSEMOVE, r.left + 40, r.top + 8);
            ev(WM_LBUTTONUP, r.left + 40, r.top + 8);
            OK(IsWindow(H) && objs.size() == 1, "Esc com o botão apertado no texto");
        }
    }
    // versão sóbria: ferramentas com duas opções
    nova();
    arrasta(200, 100, 1300, 700);
    bot(F_SETA);
    OK(ferr == F_SETA, "botão Seta");
    bot(F_SETA);
    OK(ferr == F_LINHA, "segundo clique vira linha");
    bot(F_TARJA);
    OK(ferr == F_TARJA, "Esconder começa pela tarja");
    bot(F_TARJA);
    OK(ferr == F_BLUR, "segundo clique vira blur");
    bot(F_CAIXA);
    bot(F_TARJA);
    OK(ferr == F_BLUR, "lembra a última opção usada");
    bt('X');
    OK(ferr == F_TARJA && varEsc == F_TARJA, "tecla X volta para a tarja");
    // numeração
    bt('N');
    clique(300, 200);
    clique(400, 200);
    cor = CORES[7];
    clique(500, 200);
    OK(objs.size() == 3 && objs[2].t == F_NUM, "um clique põe cada número");
    cor = CORES[0];
    {
        PDib a = compoe();
        bt('Z', true);
        bt('Z', true);
        PDib b = compoe();
        OK(objs.size() == 1 && difs(a, b) > 500, "desfaz número a número");
        bt('Y', true);
        bt('Y', true);
        OK(difs(compoe(), a) == 0, "refaz com a mesma contagem");
    }
    // moldura
    {
        PDib a = compoe();
        bot(B_MOLD);
        PDib b = compoeFinal();
        OK(moldura && b->w == a->w + 80 && b->h == a->h + 80 && px3(b, 2, 2) == 0xe9e7ef &&
               px3(b, 40 + 550, 40 + 300) == px3(a, 550, 300),
           "moldura aumenta a imagem sem mexer no conteúdo");
        png(*b, L"8-moldura.png");
        sobre = B_MOLD;
        retrato(L"7-moldura-tela.png");
        sobre = -1;
        OK(barra.top >= sel.bottom + 40, "barra desvia da moldura");
        bt('G');
        OK(!moldura && difs(compoeFinal(), a) == 0, "desligar a moldura volta ao normal");
    }
    ev(WM_RBUTTONUP, 50, 50);
    OK(IsWindow(H), "botão direito fora não fecha se há anotação");
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    ev(WM_RBUTTONUP, 50, 50);
    OK(!IsWindow(H), "botão direito fora fecha se não há nada");
    // ler texto
    nova();
    arrasta(40, 60, 900, 175);
    {
        DWORD t0 = GetTickCount();
        bot(B_LER);
        printf("      leitura em %lu ms\n", GetTickCount() - t0);
    }
    wstring lido;
    if (OpenClipboard(nullptr)) {
        if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
            lido = (const wchar_t *)GlobalLock(h);
            GlobalUnlock(h);
        }
        CloseClipboard();
    }
    {
        int n = WideCharToMultiByte(CP_UTF8, 0, lido.c_str(), -1, 0, 0, 0, 0);
        std::string u(n, 0);
        WideCharToMultiByte(CP_UTF8, 0, lido.c_str(), -1, &u[0], n, 0, 0);
        printf("      lido: [%s]\n", u.c_str());
    }
    OK(lido.find(L"Pedido 1042 confirmado, retirada na loja") == 0 && lido.find(L"Senha") != wstring::npos,
       "lê o texto na ordem certa");
    {
        int q = 0;
        for (wchar_t c : lido)
            q += c == L'\n';
        OK(q == 2, "mantém as 3 linhas separadas");
    }
    OK(!aberta() && cTit == L"Texto copiado" && cTxt.find(L"Pedido") == 0,
       "ler texto fecha a captura e mostra o que copiou");
    SendMessageW(H, WM_TIMER, 1, 0);
    OK(!IsWindow(H), "o cartão some sozinho");
    nova();
    arrasta(1100, 60, 1500, 300);
    bot(B_LER);
    OK(!aviso.empty() && aberta(), "área sem texto avisa e continua aberta");
    fecha();
    nova();
    arrasta(40, 46, 900, 175);
    bt('X');
    arrasta(596, 57, 899, 174);
    bt('E');
    lido.clear();
    if (OpenClipboard(nullptr)) {
        if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
            lido = (const wchar_t *)GlobalLock(h);
            GlobalUnlock(h);
        }
        CloseClipboard();
    }
    OK(!lido.empty() && lido.find(L"7731") == wstring::npos, "não copia o texto que está sob a tarja");
    fecha();
    nova();
    arrasta(40, 46, 900, 175);
    bt('N');
    clique(860, 150);
    bt('E');
    OK(aberta() && objs.size() == 1, "ler texto não descarta anotações");
    SendMessageW(H, WM_TIMER, 2, 0);
    OK(IsWindow(H) && aviso.empty(), "o recado some e a edição continua");
    fecha();
    {
        wstring q;
        int lim = 0;
        DWORD um = 0xffffffff;
        ocr::le(&um, 1, 1, q, &lim);
        printf("      limite do leitor: %d\n", lim);
        if (lim > 0 && lim <= 12000) {
            nova(lim + 400, 300);
            arrasta(0, 0, lim + 399, 299);
            bot(B_LER);
            OK(!aberta(), "área maior que o limite é reduzida e lida");
            fecha();
        }
    }
    nova();
    arrasta(200, 200, 1000, 700);
    bot(B_MOLD);
    ev(WM_LBUTTONDOWN, 1000, 700);
    ev(WM_MOUSEMOVE, 900, 600);
    sujo = RECT{};
    ev(WM_MOUSEMOVE, 800, 500);
    OK(sujo.right >= 940 && sujo.bottom >= 640 && sujo.right < 9999, "moldura não deixa rastro ao redimensionar");
    ev(WM_LBUTTONUP, 800, 500);
    fecha();
    // Obsidian, com cofre de mentira
    {
        wchar_t tp[MAX_PATH];
        GetTempPathW(MAX_PATH, tp);
        curta = wstring(tp) + L"printsy_teste\\";
        CreateDirectoryW(curta.c_str(), nullptr);
        wstring c1 = curta + L"cofre ação", c2 = curta + L"outro";
        CreateDirectoryW(c1.c_str(), nullptr);
        CreateDirectoryW(c2.c_str(), nullptr);
        arqCofres = saida + L"obsidian.json";
        auto esc8 = [](const wstring &w) {
            std::string r;
            for (wchar_t c : w) {
                char b[8];
                if (c == L'\\')
                    r += "\\\\";
                else if (c > 127) {
                    wsprintfA(b, "\\u%04x", c);
                    r += b;
                } else
                    r += (char)c;
            }
            return r;
        };
        std::string j = "{\"vaults\":{\"a\":{\"path\":\"" + esc8(c2) +
                        "\",\"ts\":1},\"x\":{\"path\":\"Q:\\\\sumiu\",\"ts\":3},\"b\":{\"path\":\"" + esc8(c1) +
                        "\",\"ts\":2,\"open\":true}}}";
        FILE *f = _wfopen(arqCofres.c_str(), L"wb");
        fwrite(j.data(), 1, j.size(), f);
        fclose(f);
        auto v = cofres();
        OK(v.size() == 2 && v[0] == c1 && v[1] == c2, "acha os cofres, o aberto primeiro, e ignora o que sumiu");
        wstring nota = c1 + L"\\Prints.md";
        DeleteFileW(nota.c_str());
        f = _wfopen(nota.c_str(), L"wb");
        fputs("# Minha nota\ntexto meu", f);
        fclose(f);
        gravaIni(L"obsidian", L"cofre", c1);
        for (int k = 0; k < 2; k++) {
            nova();
            arrasta(100, 100, 700, 400);
            bot(B_OBS);
            if (cad) {
                SetWindowTextW(cadA, L"");
                SendMessageW(cadL, WM_KEYDOWN, VK_RETURN, 0);
            }
            if (k == 0)
                OK(!aberta() && cTit == L"Enviado ao Obsidian", "envia ao Obsidian");
            if (aberta())
                fecha();
        }
        char b[4000] = {};
        f = _wfopen(nota.c_str(), L"rb");
        fread(b, 1, 3999, f);
        fclose(f);
        std::string n = b;
        size_t q = 0;
        for (size_t i = 0; (i = n.find("![[Prints/Imagens/Printsy_", i)) != std::string::npos; i++)
            q++;
        OK(n.find("# Minha nota\ntexto meu\n\n| Print |") == 0 && q == 2,
           "nota mantém o que já tinha e ganha os 2 prints");
        size_t a = n.find("![[") + 3;
        std::string im = n.substr(a, n.find("\\|") - a);
        wstring w = c1 + L"\\" + wstring(im.begin(), im.end());
        for (auto &c : w)
            if (c == L'/')
                c = L'\\';
        OK(GetFileAttributesW(w.c_str()) != INVALID_FILE_ATTRIBUTES, "a imagem citada na nota existe");
        arqCofres = saida + L"nada.json";
        nova();
        arrasta(100, 100, 700, 400);
        bt('O');
        OK(!aviso.empty() && aberta(), "sem Obsidian avisa e continua aberto");
        fecha();
    }
    // fixar
    {
        nova();
        arrasta(100, 100, 700, 400);
        bt('N');
        clique(300, 200);
        PDib a = compoe();
        HWND h0 = H;
        bot(B_FIXAR);
        OK(!IsWindow(h0) && IsWindow(H) && H != h0 && !foto && !fundo,
           "fixar troca a captura pela imagem e solta a foto grande");
        RECT r;
        GetWindowRect(H, &r);
        OK(r.left == 100 && r.top == 100 && r.right == 700 && difs(a, pino) == 0,
           "imagem fixada no mesmo lugar e idêntica");
        SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
        GetWindowRect(H, &r);
        OK(r.right - r.left == 660 && r.bottom - r.top == 330, "roda do mouse amplia");
        SendMessageW(H, WM_KEYDOWN, VK_ESCAPE, 0);
        OK(!IsWindow(H), "Esc fecha a imagem fixada");
    }
    // melhorias da auditoria
    nova();
    arrasta(200, 100, 600, 400);
    clique(420, 150);
    digita(L"um texto comprido que passa da borda da area escolhida e continua");
    {
        RECT r = caixaTexto(objs[0]);
        auto L = linhas(objs[0]);
        OK(L.size() > 2 && r.right <= 600 && r.left >= 200 && r.bottom <= 400,
           "texto comprido quebra a linha dentro da área");
        size_t soma = 0;
        for (auto &l : L)
            soma += l.n;
        OK(soma == objs[0].s.size(), "a quebra não perde nenhuma letra");
        retrato(L"11-quebra.png");
        size_t c0 = caret;
        bt(VK_HOME);
        bt(VK_UP);
        bt(VK_END);
        OK(caret < c0 && posCaret(objs[0], caret).y < posCaret(objs[0], c0).y,
           "setas e End andam pelas linhas quebradas");
        bt('A', true);
        digita(L"Palavraenormesemespaconenhumquenaocabenalinhadetexto");
        OK(caixaTexto(objs[0]).right <= 600, "palavra sem espaço também quebra");
        bt('A', true);
        for (int k = 0; k < 40; k++)
            digita(L"mais ");
        OK(objs[0].a.y >= 100, "texto alto sobe, sem passar do topo");
    }
    bt(VK_ESCAPE);
    if (aberta())
        fecha();
    nova();
    arrasta(200, 100, 600, 400);
    clique(590, 390);
    digita(L"canto");
    {
        RECT r = caixaTexto(objs[0]);
        OK(r.right <= 600 && r.bottom <= 400, "texto começado no canto cabe na área");
    }
    bt(VK_ESCAPE);
    fecha();
    // fundo no texto
    nova();
    arrasta(200, 100, 1300, 700);
    clique(400, 300);
    digita(L"Com fundo");
    bot(F_TEXTO);
    OK(edit == 0 && objs[0].fundo && txtFundo, "segundo clique em Texto põe fundo sem parar a escrita");
    bt(VK_ESCAPE);
    {
        PDib d = compoe();
        RECT r = caixaTexto(objs[0]);
        OK(px3(d, r.left - 3 - 200, (r.top + r.bottom) / 2 - 100) == 0xe0443e, "o fundo cobre em volta da letra");
    }
    bt('Z', true);
    bt('Y', true);
    OK(objs[0].fundo, "desfazer e refazer mantêm o fundo");
    sobre = F_TEXTO;
    retrato(L"12-fundo.png");
    sobre = -1;
    // Esc seguro
    bt(VK_ESCAPE);
    OK(aberta() && escArmado, "Esc com anotação avisa antes");
    bt('R');
    OK(!escArmado, "outra ação cancela o aviso");
    bt(VK_ESCAPE);
    bt(VK_ESCAPE);
    OK(!IsWindow(H), "segundo Esc fecha");
    // mover e apagar
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 600, 300);
    bt('A');
    arrasta(700, 200, 900, 300);
    bt('N');
    clique(500, 500);
    bt('B');
    arrasta(800, 560, 1000, 640);
    bt('P');
    arrasta(250, 600, 350, 650);
    bt('V');
    OK(ferr == F_MOVER, "tecla V escolhe Mover");
    arrasta(400, 250, 450, 290);
    OK(objs[0].a.x == 450 && objs[0].b.y == 340, "arrasta a caixa pela borda");
    arrasta(800, 250, 820, 350);
    OK(objs[1].a.x == 720 && objs[1].a.y == 300, "arrasta a seta pela linha");
    arrasta(500, 500, 540, 520);
    OK(objs[2].b.x == 540 && objs[2].b.y == 520, "arrasta o número");
    arrasta(300, 625, 330, 625);
    OK(objs[4].p[0].x == 280, "arrasta o risco da caneta");
    {
        PDib velho = objs[3].img;
        arrasta(900, 600, 850, 570);
        PDib novo = objs[3].img;
        RECT r = norm(objs[3].a, objs[3].b);
        PDib certo = desfoca(r, raioBlur(objs[3]));
        OK(r.left == 750 && novo != velho && difs(novo, certo) == 0, "blur movido desfoca o lugar novo");
    }
    {
        size_t h0 = hpos;
        clique(450, 290);
        OK(marc == 0 && hpos == h0, "clicar só escolhe");
        retrato(L"13-mover.png");
        SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
        SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
        OK(objs[0].tam == 5 && hpos == h0 + 1, "roda muda o tamanho e conta como um desfazer");
        bt('Z', true);
        OK(objs[0].tam == 3, "desfaz o tamanho");
    }
    clique(450, 290);
    bt(VK_DELETE);
    OK(objs.size() == 4 && objs[0].t == F_SETA && marc < 0, "Delete apaga a escolhida");
    bt('Z', true);
    OK(objs.size() == 5, "desfaz o apagar");
    {
        size_t h0 = hpos;
        ev(WM_LBUTTONDOWN, 450, 290);
        ev(WM_MOUSEMOVE, 600, 400);
        bt(VK_ESCAPE);
        OK(aberta() && objs[0].a.x == 450 && hpos == h0, "Esc no meio cancela o movimento");
    }
    {
        POINT a = objs[1].a;
        tCtrl = true;
        arrasta(1100, 200, 1150, 230);
        OK(sel.left == 250 && sel.top == 130 && sel.right == 1350 && objs[1].a.x == a.x, "Ctrl+arrastar move a área");
        arrasta(1100, 200, 3000, 200);
        tCtrl = false;
        OK(sel.right == 1600 && sel.right - sel.left == 1100, "a área não sai da tela");
    }
    objs.clear();
    fecha();
    // lembrar e avisar
    nova();
    arrasta(200, 100, 1300, 700);
    cor = CORES[4];
    tam = 7;
    txtFundo = true;
    fecha();
    cor = CORES[0];
    tam = 3;
    txtFundo = false;
    leEstilo();
    OK(cor == CORES[4] && tam == 7 && txtFundo, "cor, tamanho e fundo voltam na próxima captura");
    gravaIni(L"editor", L"cor", L"99");
    gravaIni(L"editor", L"tamanho", L"abc");
    leEstilo();
    OK(cor == CORES[0] && tam == 3, "configuração estragada não derruba");
    nova();
    arrasta(200, 100, 1300, 700);
    bt(VK_RETURN);
    OK(!IsWindow(H), "Enter copia e fecha");
    // achados da revisão
    nova();
    arrasta(200, 100, 900, 500);
    clique(620, 150);
    digita(L"um texto comprido que passa da borda da area escolhida");
    bt(VK_ESCAPE);
    {
        size_t n = linhas(objs[0]).size();
        RECT r = caixaTexto(objs[0]);
        arrasta(900, 300, 700, 300);
        RECT q = caixaTexto(objs[0]);
        OK(sel.right == 700 && linhas(objs[0]).size() == n && EqualRect(&r, &q),
           "diminuir a área não refaz a quebra do texto pronto");
        bt('V');
        comTecla(tCtrl, 300, 400, 200, 400);
        q = caixaTexto(objs[0]);
        OK(sel.right == 600 && EqualRect(&r, &q), "mover a área não refaz a quebra do texto pronto");
    }
    objs.clear();
    fecha();
    nova();
    arrasta(200, 100, 600, 400);
    clique(420, 150);
    {
        wstring e;
        for (int k = 0; k < 30; k++)
            e += L"\xD83D\xDE00";
        digita(e.c_str());
        bt(VK_HOME, true);
        caret = ancora = 0;
        bt(VK_END);
        OK(linhas(objs[0]).size() > 1 && caret > 0 && !meioPar(objs[0].s, caret), "End não para no meio de um emoji");
    }
    bt(VK_ESCAPE);
    objs.clear();
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 600, 300);
    bt('V');
    clique(400, 250);
    SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
    {
        int t1 = objs[0].tam;
        LONG x = objs[0].a.x;
        bt(VK_RIGHT);
        bt(VK_RIGHT);
        OK(objs[0].a.x == x + 2, "setas movem a anotação");
        bt('Z', true);
        OK(objs[0].tam == t1 && objs[0].a.x == x, "desfazer as setas não desfaz o tamanho");
    }
    objs.clear();
    fecha();
    // auditoria 2: corrigir o que acabou de desenhar
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 600, 300);
    bt(VK_DELETE);
    OK(objs.empty(), "Delete apaga a caixa recém-feita");
    bt('Z', true);
    OK(objs.size() == 1, "desfaz o apagar da recém-feita");
    objs.clear();
    hist = {{}};
    hpos = 0;
    arrasta(400, 200, 600, 300);
    arrasta(450, 200, 490, 230);
    OK(objs.size() == 1 && objs[0].a.x == 440 && objs[0].a.y == 230, "arrastar a borda move a caixa recém-feita");
    arrasta(640, 330, 700, 400);
    OK(objs.size() == 1 && objs[0].a.x == 440 && objs[0].b.x == 700 && objs[0].b.y == 400,
       "puxar o canto estica a caixa");
    retrato(L"14-alcas.png");
    bt('Z', true);
    OK(objs[0].b.x == 640 && objs[0].b.y == 330, "desfaz o esticar");
    arrasta(800, 400, 900, 500);
    OK(objs.size() == 2, "desenhar longe cria outra caixa");
    arrasta(820, 430, 860, 460);
    OK(objs.size() == 3, "desenhar dentro da caixa cria outra");
    {
        size_t h0 = hpos;
        LONG x = objs[2].b.x;
        ev(WM_LBUTTONDOWN, 860, 460);
        ev(WM_MOUSEMOVE, 880, 480);
        bt(VK_ESCAPE);
        ev(WM_LBUTTONUP, 880, 480);
        OK(aberta() && objs.size() == 3 && objs[2].b.x == x && hpos == h0, "Esc no meio cancela o esticar");
    }
    bt(VK_ESCAPE);
    OK(aberta(), "primeiro Esc avisa mesmo com a recém-feita escolhida");
    bt(VK_ESCAPE);
    OK(!IsWindow(H), "segundo Esc fecha direto");
    if (IsWindow(H))
        fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('A');
    arrasta(400, 200, 700, 300);
    arrasta(700, 300, 750, 350);
    OK(objs.size() == 1 && objs[0].b.x == 750 && objs[0].b.y == 350 && objs[0].a.x == 400, "puxa a ponta da seta");
    bt('P');
    arrasta(300, 500, 400, 500);
    arrasta(350, 500, 350, 560);
    OK(objs.size() == 3, "caneta continua riscando por cima do próprio risco");
    bt(VK_DELETE);
    OK(objs.size() == 2, "Delete apaga o último risco");
    objs.clear();
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('B');
    arrasta(300, 150, 500, 250);
    arrasta(500, 250, 560, 300);
    OK(objs.size() == 1 && objs[0].b.x == 560 && objs[0].img && objs[0].img->w == 260 &&
           difs(objs[0].img, desfoca(norm(objs[0].a, objs[0].b), raioBlur(objs[0]))) == 0,
       "esticar o blur desfoca a área nova");
    objs.clear();
    fecha();
    // Shift
    nova();
    arrasta(200, 100, 1300, 700);
    auto comShift = [&](int a, int b, int c, int d) {
        tShift = true;
        arrasta(a, b, c, d);
        tShift = false;
    };
    bt('L');
    comShift(400, 200, 700, 215);
    OK(objs.size() == 1 && objs[0].b.y == 200 && objs[0].b.x == 700, "Shift deixa a linha reta");
    comShift(400, 400, 500, 488);
    OK(objs.size() == 2 && objs[1].b.x - 400 == objs[1].b.y - 400, "Shift trava em 45 graus");
    bt('R');
    comShift(800, 200, 900, 250);
    OK(objs.size() == 3 && objs[2].b.x - objs[2].a.x == objs[2].b.y - objs[2].a.y, "Shift faz caixa quadrada");
    comShift(1200, 600, 1299, 699);
    comShift(1000, 650, 1290, 690);
    OK(objs.back().b.y <= 700 && objs.back().b.x - objs.back().a.x == objs.back().b.y - objs.back().a.y,
       "quadrado não sai da área");
    objs.clear();
    fecha();
    // dois cliques, cor e blur
    nova();
    arrasta(200, 100, 1300, 700);
    clique(400, 300);
    digita(L"abc");
    bt(VK_ESCAPE);
    bt(VK_DELETE);
    OK(objs.empty(), "Delete apaga o texto recém-escrito");
    clique(400, 300);
    digita(L"abc");
    bt(VK_ESCAPE);
    bt('V');
    {
        RECT r = caixaTexto(objs[0]);
        clique(r.left + 6, r.top + 8);
        OK(edit < 0, "um clique com Mover só escolhe");
        clique(r.left + 6, r.top + 8);
        OK(edit == 0, "dois cliques com Mover abrem o texto");
    }
    if (edit >= 0)
        bt(VK_ESCAPE);
    objs.clear();
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('X');
    SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
    OK(!painelAberto && tam == 3, "roda não mexe em tamanho com a tarja");
    bot(B_COR);
    OK(!painelAberto, "cor fica desligada com a tarja");
    bt('R');
    bot(B_COR);
    OK(painelAberto, "cor volta com a caixa");
    bt('B');
    OK(!painelAberto, "escolher blur fecha o painel de cor");
    {
        arrasta(300, 150, 600, 250);
        PDib a = compoe();
        objs.clear();
        tam = 1;
        arrasta(300, 150, 600, 250);
        PDib b = compoe();
        OK(objs.size() == 1 && difs(a, b) == 0, "blur tem a mesma força em qualquer tamanho de texto");
    }
    objs.clear();
    fecha();
    tam = 3;
    OK(claro(CORES[1]) && claro(CORES[2]) && claro(CORES[3]) && claro(CORES[4]) && claro(CORES[7]) &&
           !claro(CORES[0]) && !claro(CORES[5]) && !claro(CORES[6]),
       "letra escura sobre laranja, amarelo, verde e azul");
    // barra móvel e medida
    nova();
    clique(800, 500);
    {
        RECT b0 = barra;
        int y = (b0.top + b0.bottom) / 2;
        ev(WM_LBUTTONDOWN, b0.left + 8, y);
        ev(WM_MOUSEMOVE, b0.left - 92, y - 300);
        ev(WM_LBUTTONUP, b0.left - 92, y - 300);
        OK(barra.left == b0.left - 100 && barra.top == b0.top - 300 && objs.empty(), "arrasta a barra pela alça");
        OK(painel.top >= barra.bottom || painel.bottom <= barra.top, "painel acompanha a barra");
        retrato(L"15-barra.png");
        y = (barra.top + barra.bottom) / 2;
        ev(WM_LBUTTONDOWN, barra.left + 8, y);
        ev(WM_MOUSEMOVE, -500, -500);
        ev(WM_LBUTTONUP, -500, -500);
        OK(barra.left >= 0 && barra.top >= 0, "a barra não sai da tela");
    }
    fecha();
    nova();
    arrasta(200, 100, 900, 500);
    OK(barra.top >= 500, "captura nova começa com a barra no lugar normal");
    fecha();
    nova();
    {
        ev(WM_LBUTTONDOWN, 300, 250);
        ev(WM_MOUSEMOVE, 900, 600);
        Dib d(foto->w, foto->h);
        pinta(d.dc, 0, 0, RECT{0, 0, d.w, d.h});
        GdiFlush();
        int n = 0;
        for (int y = 205; y < 245; y++)
            for (int x = 300; x < 420; x++)
                n += (d.px[(size_t)y * d.w + x] & 0xffffff) == 0x1e1e1e;
        OK(n > 500, "mostra a medida enquanto seleciona");
        png(d, L"16-medida.png");
        sujo = RECT{};
        ev(WM_MOUSEMOVE, 880, 580);
        OK(sujo.top <= 217, "a medida não deixa rastro");
        ev(WM_LBUTTONUP, 880, 580);
    }
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('A');
    arrasta(400, 200, 700, 300);
    sobre = B_PASTA;
    retrato(L"17-seta.png");
    bt('X');
    arrasta(800, 200, 1000, 260);
    sobre = B_COR;
    retrato(L"18-tarja.png");
    sobre = -1;
    objs.clear();
    fecha();
    {
        cTit = L"Printsy está ativo";
        cTxt = L"Aperte Print Screen para capturar";
        cArq.clear();
        cEsc = 1;
        Dib d(330, 66);
        pintaCartao(d.dc, 330, 66);
        png(d, L"19-aviso.png");
    }
    // achados da segunda revisão
    nova();
    arrasta(200, 100, 1300, 700);
    for (int k : {'X', 'B'}) {
        bt(k);
        size_t n = objs.size();
        int y = k == 'X' ? 200 : 400;
        arrasta(400, y, 600, y + 80);
        LONG x = objs.back().a.x;
        arrasta(540, y + 40, 760, y + 100);
        OK(objs.size() == n + 2 && objs[n].a.x == x, k == 'X' ? "segunda tarja por cima não tira a primeira do lugar"
                                                              : "segundo blur por cima não tira o primeiro do lugar");
    }
    objs.clear();
    fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    clique(400, 200);
    digita(L"bbb");
    bt(VK_ESCAPE);
    clique(400, 500);
    clique(400, 500);
    digita(L"aaa");
    bt(VK_ESCAPE);
    {
        auto roda = [] {
            SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
        };
        if (objs.size() == 2) {
            roda();
            int t0 = objs[0].tam, t1 = objs[1].tam;
            RECT r = caixaTexto(objs[0]);
            clique(r.left + 6, r.top + 8);
            bt(VK_ESCAPE);
            roda();
            bool mudou = objs[0].tam != t0;
            bt('Z', true);
            OK(mudou && objs[0].tam == t0 && objs[1].tam == t1, "desfazer não junta ajustes de dois textos");
        } else
            OK(false, "dois textos criados");
    }
    objs.clear();
    fecha();
    tam = 3;
    nova();
    clique(800, 500);
    {
        RECT b0 = barra;
        int y = (b0.top + b0.bottom) / 2;
        ev(WM_LBUTTONDOWN, b0.left + 8, y);
        ev(WM_MOUSEMOVE, b0.left + 8, y - 300);
        bt(VK_ESCAPE);
        ev(WM_LBUTTONUP, b0.left + 8, y - 300);
        OK(aberta() && !barLivre && barra.top == b0.top, "Esc no meio devolve a barra ao lugar");
    }
    fecha();
    nova();
    mon = RECT{0, 0, 400, 1000};
    ev(WM_LBUTTONDOWN, 380, 300);
    ev(WM_MOUSEMOVE, 900, 600);
    sujo = RECT{};
    ev(WM_MOUSEMOVE, 920, 620);
    OK(sujo.left <= 300, "medida presa à borda do monitor não deixa rastro");
    ev(WM_LBUTTONUP, 920, 620);
    fecha();
    // jeito de whiteboard
    auto limpa = [&] {
        objs.clear();
        if (aberta())
            fecha();
    };
    nova();
    arrasta(200, 100, 1300, 700);
    bt('C');
    arrasta(800, 200, 1000, 300);
    {
        PDib d = compoe();
        OK(objs.size() == 1 && px3(d, 600, 150) == 0xe0443e && px3(d, 800, 150) == 0xe0443e &&
               px3(d, 601, 101) != 0xe0443e,
           "tecla C desenha círculo");
    }
    arrasta(1000, 300, 1050, 350);
    OK(objs.size() == 1 && objs[0].b.x == 1050, "estica o círculo recém-feito");
    bot(F_CAIXA);
    int fc = ferr;
    bot(F_CAIXA);
    OK(fc != ferr, "Caixa e círculo dividem o botão");
    limpa();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('S');
    clique(700, 200);
    OK(edit == 0, "tecla S: um clique abre a nota");
    digita(L"Lembrar de conferir o endereço antes de enviar o pedido");
    bt(VK_ESCAPE);
    if (objs.size() == 1) {
        size_t n = linhas(objs[0]).size();
        RECT r = limites(objs[0]);
        PDib d = compoe();
        OK(n > 1 && r.right - r.left > 150 && r.right - r.left < 260 && r.bottom - r.top >= 90,
           "nota tem largura fixa e quebra o texto");
        OK(px3(d, (r.left + r.right) / 2 - 200, r.bottom - 8 - 100) == 0xe0b03a, "nota é amarela e lisa");
        retrato(L"20-nota.png");
        arrasta(r.right - 2, r.bottom - 2, r.right + 98, r.bottom + 38);
        RECT q = limites(objs[0]);
        OK(q.right - q.left >= r.right - r.left + 90 && linhas(objs[0]).size() <= n,
           "esticar a nota abre espaço para o texto");
    } else
        OK(false, "nota criada");
    bt('R');
    OK(cor == CORES[0], "a nota não troca a cor das outras ferramentas");
    bt('S');
    clique(400, 500);
    bt(VK_ESCAPE);
    OK(objs.size() == 1, "nota vazia some");
    limpa();
    tam = 3;
    // várias de uma vez
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    arrasta(600, 200, 700, 300);
    arrasta(1000, 500, 1100, 600);
    bt('V');
    arrasta(380, 180, 720, 320);
    size_t h0 = hpos;
    arrasta(400, 250, 430, 280);
    OK(objs[0].a.x == 430 && objs[1].a.x == 630 && objs[1].a.y == 230 && objs[2].a.x == 1000 && hpos == h0 + 1,
       "move as selecionadas juntas");
    retrato(L"21-varias.png");
    bt(VK_RIGHT);
    OK(objs[0].a.x == 431 && objs[1].a.x == 631, "setas movem as selecionadas");
    bt(VK_DELETE);
    OK(objs.size() == 1 && objs[0].a.x == 1000, "Delete apaga as selecionadas");
    bt('Z', true);
    OK(objs.size() == 3, "um Ctrl+Z traz todas de volta");
    clique(431, 250);
    tShift = true;
    clique(1000, 550);
    tShift = false;
    bt(VK_DELETE);
    OK(objs.size() == 1, "Shift+clique soma à seleção");
    bt('Z', true);
    bt('A', true);
    bt(VK_DELETE);
    OK(objs.empty(), "Ctrl+A seleciona tudo com Mover");
    bt('Z', true);
    {
        LONG x = objs[0].a.x;
        RECT s0 = sel;
        comTecla(tCtrl, 900, 400, 930, 420);
        OK(sel.left == s0.left + 30 && sel.top == s0.top + 20 && objs[0].a.x == x,
           "Ctrl+arrastar no vazio move a área");
    }
    limpa();
    // duplicar
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    comTecla(tAlt, 400, 220, 600, 240);
    OK(objs.size() == 2 && objs[0].a.x == 400 && objs[1].a.x == 600 && objs[1].a.y == 220,
       "Alt+arrastar duplica a recém-feita");
    bt('Z', true);
    OK(objs.size() == 1, "desfaz a cópia");
    bt('V');
    bt('A', true);
    comTecla(tAlt, 400, 250, 500, 250);
    OK(objs.size() == 2, "Alt+arrastar duplica com Mover");
    {
        size_t n = objs.size();
        tAlt = true;
        clique(400, 250);
        tAlt = false;
        OK(objs.size() == n, "Alt+clique sem arrastar não duplica");
    }
    limpa();
    // seta que gruda
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    bt('A');
    arrasta(800, 250, 503, 250);
    bt('V');
    arrasta(450, 200, 450, 260);
    OK(objs.size() == 2 && objs[1].b.x == 503 && objs[1].b.y == 310 && objs[1].a.x == 800 && objs[1].a.y == 250,
       "a seta acompanha a caixa");
    arrasta(500, 360, 600, 360);
    OK(objs[1].b.x >= 600 && objs[1].b.x <= 606, "a seta acompanha quando a caixa estica");
    retrato(L"22-gruda.png");
    bt('Z', true);
    OK(objs[1].b.x == 503, "desfazer volta caixa e seta juntas");
    arrasta(700, 267, 700, 367);
    {
        LONG y = objs[1].b.y;
        arrasta(400, 300, 400, 330);
        OK(objs[1].b.y == y, "mover só a seta solta da caixa");
    }
    clique(400, 330);
    bt(VK_DELETE);
    OK(objs.size() == 1 && objs[0].t == F_SETA, "apagar a caixa deixa a seta");
    limpa();
    // espaço em branco
    nova();
    arrasta(500, 300, 900, 500);
    bt('R');
    arrasta(600, 350, 700, 400);
    PDib so = compoe();
    PDib f0 = foto;
    RECT s0 = sel;
    bt('W');
    {
        PDib d = compoe();
        int mx = (d->w - so->w) / 2, my = (d->h - so->h) / 2;
        OK(mx >= 100 && my >= 60 && px3(d, 3, 3) == 0xffffff && px3(d, d->w - 3, d->h - 3) == 0xffffff,
           "espaço em branco em volta do print");
        bool ig = true;
        for (int y = 0; y < so->h; y += 7)
            for (int x = 0; x < so->w; x++)
                ig &= px3(d, x + mx, y + my) == px3(so, x, y);
        OK(ig, "print e anotações ficam iguais no meio da folha");
        retrato(L"23-espaco.png");
    }
    {
        int w0 = sel.right - sel.left;
        int y = (sel.top + sel.bottom) / 2;
        arrasta(sel.right, y, sel.right + 60, y);
        PDib d = compoe();
        OK(d->w == w0 + 60 && px3(d, d->w - 3, 20) == 0xffffff, "puxar a borda aumenta o branco");
    }
    bt('T');
    clique(sel.left + 30, sel.top + 30);
    digita(L"ao lado");
    bt(VK_ESCAPE);
    bt('W');
    OK(foto == f0 && EqualRect(&sel, &s0) && objs[0].a.x == 600 && objs[0].a.y == 350,
       "desligar devolve o print original");
    bt('W');
    bt('Z', true);
    OK(objs.size() == 1, "desfazer continua valendo com a folha");
    limpa();
    nova(1366, 768);
    clique(600, 400);
    bt('W');
    {
        PDib d = compoe();
        OK(sel.left >= 0 && sel.right <= 1366 && sel.top >= 0 && barra.top >= sel.bottom && barra.bottom <= 768 &&
               px3(d, 3, 3) == 0xffffff,
           "tela cheia: a folha e a barra cabem no monitor");
        retrato(L"24-espaco-cheia.png");
    }
    limpa();
    // a folha não pode descobrir o que a tarja e o blur escondem
    for (int cheia = 0; cheia < 2; cheia++) {
        nova(1366, 768);
        if (cheia)
            clique(1200, 700);
        else
            arrasta(200, 100, 1200, 600);
        int x = sel.left + 60, y = sel.top + 60;
        bt('X');
        arrasta(x, y, x + 300, y + 120);
        bt('B');
        arrasta(x + 400, y, x + 700, y + 120);
        bt('W');
        PDib d = compoe();
        auto cobre = [&](const Obj &o) {
            RECT r = norm(o.a, o.b);
            OffsetRect(&r, -sel.left, -sel.top);
            return r;
        };
        RECT t = cobre(objs[0]), b = cobre(objs[1]);
        bool ok = t.right - t.left >= (cheia ? 180 : 300);
        for (int Y = t.top + 1; Y < t.bottom - 1; Y++)
            for (int X = t.left + 1; X < t.right - 1; X++)
                ok &= px3(d, X, Y) == 0x1e1e1e;
        int esperado = lroundf((selOrig.left + 60 - fDe.x) * fK) + fPara.x;
        ok &= labs(objs[0].a.x - esperado) <= 1;
        OK(ok, cheia ? "print reduzido: a tarja continua cobrindo o mesmo trecho"
                     : "folha: a tarja continua cobrindo o mesmo trecho");
        int mn = 255, mx = 0;
        for (int Y = b.top + 2; Y < b.bottom - 2; Y++)
            for (int X = b.left + 2; X < b.right - 2; X++) {
                int v = (px3(d, X, Y) >> 8) & 255;
                mn = std::min(mn, v);
                mx = std::max(mx, v);
            }
        OK(mx - mn < 110, cheia ? "print reduzido: o blur continua escondendo" : "folha: o blur continua escondendo");
        limpa();
    }
    nova(1366, 768);
    clique(1200, 700);
    bt('R');
    arrasta(301, 203, 517, 411);
    {
        POINT a = objs[0].a, b = objs[0].b;
        for (int i = 0; i < 20; i++)
            bt('W');
        OK(!folha && labs(objs[0].a.x - a.x) <= 1 && labs(objs[0].a.y - a.y) <= 1 && labs(objs[0].b.x - b.x) <= 1 &&
               labs(objs[0].b.y - b.y) <= 1,
           "ligar e desligar várias vezes não tira a anotação do lugar");
    }
    limpa();
    // achados da terceira revisão
    auto roda1 = [] {
        SendMessageW(H, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), 0);
    };
    auto pintaDe = [](COLORREF c) {
        cor = c;
        aplicaEstilo(E_COR);
    };
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    bt('A');
    arrasta(800, 250, 650, 250);
    arrasta(650, 250, 503, 250);
    bt('V');
    arrasta(450, 200, 450, 260);
    OK(objs.size() == 2 && objs[1].b.x == 503 && objs[1].b.y == 310, "puxar a ponta da seta até a caixa gruda");
    limpa();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    arrasta(900, 200, 1000, 300);
    bt('A');
    arrasta(700, 400, 503, 250);
    arrasta(700, 400, 897, 250);
    bt('V');
    arrasta(450, 200, 450, 260);
    OK(objs.size() == 3 && objs[2].b.y == 310 && objs[2].a.y == 250, "puxar uma ponta não solta a outra");
    limpa();
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    bt('A');
    arrasta(800, 250, 503, 250);
    roda1();
    bt('V');
    arrasta(450, 200, 450, 260);
    OK(objs.size() == 2 && objs[1].b.y == 310, "mudar o tamanho da seta não a solta");
    limpa();
    tam = 3;
    nova();
    arrasta(200, 100, 1300, 700);
    cor = CORES[4];
    bt('R');
    arrasta(400, 200, 500, 300);
    bt('S');
    clique(700, 200);
    digita(L"oi");
    bt(VK_ESCAPE);
    bt('R');
    cor = CORES[0];
    bt('A', true);
    if (gr.size() == 2) {
        COLORREF c0 = objs[0].c, c1 = objs[1].c;
        int t0 = objs[0].tam;
        roda1();
        OK(objs[0].tam != t0 && objs[0].c == c0 && objs[1].c == c1, "mudar o tamanho de várias não troca as cores");
        int t1 = objs[1].tam;
        t0 = objs[0].tam;
        pintaDe(CORES[5]);
        OK(objs[0].c == CORES[5] && objs[1].c == CORES[5] && objs[0].tam == t0 && objs[1].tam == t1,
           "mudar a cor de várias não troca os tamanhos");
    } else
        OK(false, "duas selecionadas");
    limpa();
    tam = 3;
    cor = CORES[0];
    cores[P_NOTA] = CORES[2];
    nova();
    arrasta(200, 100, 1300, 700);
    bt('S');
    clique(700, 200);
    digita(L"oi");
    bt(VK_ESCAPE);
    bt('V');
    clique(720, 220);
    OK(marc == 0, "nota escolhida com Mover");
    roda1();
    OK(objs[0].c == CORES[2], "tamanho não muda a cor da nota");
    bt('R');
    OK(cor == CORES[0], "escolher a nota não muda a cor das outras");
    bt('V');
    cliqueI = -1;
    clique(720, 220);
    pintaDe(CORES[5]);
    OK(objs[0].c == CORES[5], "trocar a cor da nota escolhida com Mover");
    bt('R');
    OK(cor == CORES[0] && cores[P_NOTA] == CORES[5], "a cor nova fica só para as notas");
    limpa();
    tam = 3;
    cores[P_NOTA] = CORES[2];
    nova();
    arrasta(200, 100, 1300, 700);
    bt('S');
    clique(700, 200);
    digita(L"oi");
    bt(VK_ESCAPE);
    bt('T');
    clique(720, 220);
    bt(VK_ESCAPE);
    bt('R');
    OK(cor == CORES[0], "editar a nota com Texto não muda a cor das outras");
    bt('T');
    clique(400, 500);
    digita(L"abc");
    bt(VK_ESCAPE);
    bt('S');
    clique(410, 500);
    bt(VK_ESCAPE);
    bt('R');
    OK(cor == CORES[0] && cores[P_NOTA] == CORES[2], "editar um texto com Nota não muda a cor das notas");
    limpa();
    tam = 3;
    cores[P_NOTA] = CORES[2];
    cor = CORES[0];
    nova();
    arrasta(200, 100, 1300, 700);
    bt('S');
    clique(500, 200);
    digita(L"oi");
    bt(VK_ESCAPE);
    {
        RECT r = limites(objs[0]);
        bt('A');
        arrasta(900, 600, (r.left + r.right) / 2, r.bottom - 2);
        LONG y = objs[1].b.y;
        bt('S');
        clique(520, 220);
        digita(L" um texto bem maior que faz a nota crescer para baixo em várias linhas seguidas de uma vez");
        bt(VK_ESCAPE);
        RECT q = limites(objs[0]);
        OK(q.bottom > r.bottom && objs[1].b.y > y && labs(objs[1].b.y - q.bottom) <= 6,
           "a seta acompanha a nota que cresce ao escrever");
        bt('Z', true);
        OK(objs[1].b.y == y, "um desfazer volta a nota e a seta");
    }
    limpa();
    tam = 3;
    cor = CORES[0];
    cores[P_NOTA] = CORES[2];
    nova();
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(400, 200, 500, 300);
    arrasta(600, 200, 700, 300);
    bt('A', true);
    bt(VK_RIGHT);
    clique(400, 250);
    bt(VK_RIGHT);
    bt('Z', true);
    OK(objs[0].a.x == 401 && objs[1].a.x == 601, "desfazer não junta o grupo com o item clicado depois");
    limpa();
    // conta-gotas
    auto clip = [] {
        wstring r;
        if (OpenClipboard(nullptr)) {
            if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
                r = (wchar_t *)GlobalLock(h);
                GlobalUnlock(h);
            }
            CloseClipboard();
        }
        return r;
    };
    auto mancha = [&](int x, int y, COLORREF c) {
        for (int j = y - 6; j <= y + 6; j++)
            for (int i = x - 6; i <= x + 6; i++)
                foto->px[(size_t)j * foto->w + i] =
                    0xff000000 | (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c);
    };
    auto poe = [](const wchar_t *t) {
        if (OpenClipboard(H)) {
            EmptyClipboard();
            HGLOBAL m = GlobalAlloc(GMEM_MOVEABLE, (wcslen(t) + 1) * 2);
            wcscpy((wchar_t *)GlobalLock(m), t);
            GlobalUnlock(m);
            SetClipboardData(CF_UNICODETEXT, m);
            CloseClipboard();
        }
    };
    const COLORREF VERM = RGB(0xc8, 0x37, 0x2d), AZUL = RGB(0x2f, 0x6f, 0xd0);
    nova();
    mancha(500, 300, VERM);
    mancha(900, 300, AZUL);
    arrasta(200, 100, 1300, 700);
    bt('I');
    ev(WM_MOUSEMOVE, 500, 300);
    OK(gota, "tecla I liga o conta-gotas");
    retrato(L"25-gota.png");
    sujo = RECT{};
    {
        RECT a = zonaLupa(POINT{500, 300});
        ev(WM_MOUSEMOVE, 900, 300);
        RECT b = zonaLupa(POINT{900, 300}), u;
        UnionRect(&u, &a, &b);
        UnionRect(&u, &u, &sujo);
        OK(a.right > a.left && EqualRect(&u, &sujo), "a lupa não deixa rastro");
    }
    ev(WM_MOUSEMOVE, 500, 300);
    clique(500, 300);
    OK(clip() == L"#C8372D" && !gota && aberta() && objs.empty() && cor == CORES[0] && !aviso.empty(),
       "clique copia o código e não mexe no desenho");
    OK(pegas.size() == 1 && pegas[0] == VERM, "a cor fica guardada para o caderno");
    bt('I');
    tShift = true;
    clique(900, 300);
    tShift = false;
    OK(cor == AZUL && clip() == L"#2F6FD0", "Shift+clique também usa a cor no desenho");
    bt('R');
    arrasta(400, 400, 600, 500);
    OK(objs.size() == 1 && objs[0].c == AZUL, "desenha com a cor pega");
    bt('I');
    clique(500, 300);
    OK(pegas.size() == 2 && pegas.back() == VERM, "cor repetida não duplica");
    bt('I');
    bt(VK_ESCAPE);
    OK(!gota && aberta() && aviso.find(L"descartar") == wstring::npos, "Esc sai só do conta-gotas");
    bt('I');
    bt('A');
    OK(!gota && ferr == F_SETA, "outra ferramenta sai do conta-gotas");
    limpa();
    leEstilo();
    OK(cor == AZUL, "a cor pega continua na próxima captura");
    cor = CORES[0];
    guardaEstilo();
    leEstilo();
    OK(cor == CORES[0], "volta à cor da paleta");
    nova();
    mancha(500, 300, VERM);
    arrasta(200, 100, 1300, 700);
    bt('R');
    arrasta(700, 400, 800, 500);
    bot(B_COR);
    clique(painel.left + px(466 * bE), painel.top + px(24 * bE));
    OK(gota, "o painel de cor tem o conta-gotas");
    retrato(L"26-painel-gota.png");
    clique(500, 300);
    OK(objs.size() == 1 && objs[0].c == VERM && cor == VERM, "pelo painel, a cor vai para a anotação escolhida");
    bot(B_COR);
    OK(painelAberto && aviso.empty(), "abrir o painel tira o aviso da frente");
    retrato(L"26-painel-gota.png");
    limpa();
    nova();
    mancha(500, 300, VERM);
    poe(L"antes");
    bt('I');
    OK(gota, "funciona antes de escolher a área");
    clique(500, 300);
    OK(clip() == L"#C8372D" && !aberta() && cTit == L"Cor copiada", "sem área: copia e fecha");
    if (aberta())
        fecha();
    nova();
    arrasta(200, 100, 1300, 700);
    {
        bool ok = true;
        bt('I');
        for (POINT q : {POINT{2, 2}, POINT{1597, 2}, POINT{2, 997}, POINT{1597, 997}, POINT{800, 500}}) {
            RECT z = zonaLupa(q);
            ok &= z.right > z.left && z.left >= 0 && z.top >= 0 && z.right <= 1600 && z.bottom <= 1000 &&
                  !PtInRect(&z, q);
        }
        OK(ok, "a lupa cabe na tela e não cobre o ponto");
        ev(WM_MOUSEMOVE, 1597, 997);
        retrato(L"27-gota-canto.png");
        clique(1599, 999);
        OK(pegas.size() == 1, "pega cor na última linha da tela");
        for (int i = 0; i < 6; i++) {
            mancha(300 + i * 50, 300, RGB(10 + i, 20, 30));
            bt('I');
            clique(300 + i * 50, 300);
        }
        OK(pegas.size() == 4 && pegas.back() == RGB(15, 20, 30), "guarda no máximo 4 cores, as últimas");
    }
    limpa();
    cor = CORES[0];
    guardaEstilo();
    // caderno no Obsidian, com cofre de mentira
    {
        wstring cf = curta + L"caderno ação";
        SHFILEOPSTRUCTW op = {};
        wstring ap = cf + wstring(1, L'\0');
        op.wFunc = FO_DELETE;
        op.pFrom = ap.c_str();
        op.fFlags = FOF_NO_UI;
        if (GetFileAttributesW(cf.c_str()) != INVALID_FILE_ATTRIBUTES)
            SHFileOperationW(&op);
        CreateDirectoryW(cf.c_str(), nullptr);
        arqCofres = saida + L"obsidian2.json";
        {
            std::string j = "{\"vaults\":{\"a\":{\"path\":\"";
            for (wchar_t c : cf) {
                char b[8];
                if (c == L'\\')
                    j += "\\\\";
                else if (c > 127) {
                    wsprintfA(b, "\\u%04x", c);
                    j += b;
                } else
                    j += (char)c;
            }
            j += "\",\"ts\":1,\"open\":true}}}";
            FILE *f = _wfopen(arqCofres.c_str(), L"wb");
            fwrite(j.data(), 1, j.size(), f);
            fclose(f);
        }
        gravaIni(L"obsidian", L"assunto", L"");
        auto le = [&](const wstring &n) {
            std::string r;
            FILE *f = _wfopen((cf + n).c_str(), L"rb");
            if (f) {
                char b[8000];
                size_t k;
                while ((k = fread(b, 1, 8000, f)))
                    r.append(b, k);
                fclose(f);
            }
            return r;
        };
        auto conta = [](const std::string &t, const char *q) {
            size_t n = 0;
            for (size_t i = 0; (i = t.find(q, i)) != std::string::npos; i++)
                n++;
            return n;
        };
        auto txt = [](HWND h) {
            wchar_t b[400] = {};
            if (h)
                GetWindowTextW(h, b, 400);
            return wstring(b);
        };
        auto envia = [&] {
            if (cadL)
                SendMessageW(cadL, WM_KEYDOWN, VK_RETURN, 0);
        };
        const wstring N = L"\\Prints\\Puzzle das cadeiras.md";
        nova();
        mancha(500, 300, VERM);
        arrasta(200, 100, 1300, 700);
        bt('I');
        clique(500, 300);
        bt('O');
        OK(cad && IsWindow(cad) && aberta(), "O abre o caderno sem fechar a captura");
        SetWindowTextW(cadA, L"Puzzle das cadeiras");
        SetWindowTextW(cadL, L"Abre a porta | da esquerda");
        if (cad) {
            RECT r;
            GetClientRect(cad, &r);
            Dib d(r.right, r.bottom);
            SendMessageW(cad, WM_PRINT, (WPARAM)d.dc, PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND);
            png(d, L"28-caderno.png");
        }
        envia();
        if (aberta())
            wprintf(L"      erro: %ls\n", ultimoErro.c_str());
        std::string t = le(N);
        OK(!aberta() && cTit == L"Enviado ao Obsidian" && cTxt.find(L"Puzzle das cadeiras") != wstring::npos,
           "Enter envia e o aviso diz o nome da nota");
        OK(t.find("| Print | Cor | Legenda |\n| --- | --- | --- |\n| ![[Prints/Imagens/Printsy_") == 0,
           "a nota nova começa pela tabela");
        OK(t.find("| Abre a porta \\| da esquerda |\n") != std::string::npos, "barra na legenda não quebra a tabela");
        OK(t.find("color:#C8372D") != std::string::npos && t.find("`#C8372D`") != std::string::npos,
           "a cor vai com amostra e código");
        {
            size_t a = t.find("![[") + 3;
            std::string im = t.substr(a == 2 ? 0 : a, t.find("\\|") - a);
            wstring w = cf + L"\\" + wstring(im.begin(), im.end());
            for (auto &c : w)
                if (c == L'/')
                    c = L'\\';
            OK(a != 2 && GetFileAttributesW(w.c_str()) != INVALID_FILE_ATTRIBUTES, "a imagem da tabela existe");
        }
        if (aberta())
            fecha();
        nova();
        arrasta(200, 100, 1300, 700);
        bot(B_OBS);
        OK(txt(cadA) == L"Puzzle das cadeiras" && txt(cadL).empty(), "lembra o assunto e limpa a legenda");
        if (cadL)
            SetWindowTextW(cadL, L"Ação <5 é inválida");
        envia();
        t = le(N);
        OK(conta(t, "| Print |") == 1 && conta(t, "![[") == 2 &&
               t.find("|  | Ação \\<5 é inválida |\n") != std::string::npos,
           "o segundo print entra na mesma tabela");
        if (aberta())
            fecha();
        {
            FILE *f = _wfopen((cf + N).c_str(), L"ab");
            if (f) {
                fputs("\nminha anotação", f);
                fclose(f);
            }
        }
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        envia();
        t = le(N);
        OK(conta(t, "| Print |") == 2 && t.find("\nminha anotação\n\n| Print | Cor | Legenda |\n") != std::string::npos,
           "texto escrito depois da tabela fica, e começa outra tabela");
        if (aberta())
            fecha();
        {
            FILE *f = _wfopen((cf + L"\\Prints\\Cor da loja.md").c_str(), L"wb");
            if (f) {
                fputs("| Print | Cor | Legenda |\r\n| --- | --- | --- |\r\n| ![[Prints/Imagens/Printsy_x.png\\|200]] | "
                      "b | c |",
                      f);
                fclose(f);
            }
        }
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        if (cadA)
            SetWindowTextW(cadA, L"Cor da loja");
        envia();
        t = le(L"\\Prints\\Cor da loja.md");
        OK(conta(t, "| Print |") == 1 && t.find("| b | c |\n| ![[") != std::string::npos,
           "continua a tabela mesmo sem linha no fim");
        if (aberta())
            fecha();
        {
            auto v = assuntos(cf);
            OK(v.size() >= 2 && v[0] == L"Cor da loja" && v[1] == L"Puzzle das cadeiras",
               "lista os assuntos, o mais recente primeiro");
        }
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        if (cadA)
            SetWindowTextW(cadA, L"  ");
        envia();
        OK(le(L"\\Prints.md").find("| Print |") == 0, "sem assunto vai para a nota Prints");
        if (aberta())
            fecha();
        OK(limpaNome(L" a/b:c*?\"<>|#^[]\\d. ") == L"a b c d" && limpaNome(L"CON") == L"CON_" &&
               limpaNome(L"...").empty() && limpaNome(L"../../fora") == L"fora" &&
               limpaNome(wstring(300, L'x')).size() <= 80,
           "nome da nota não aceita o que o Windows recusa");
        nova();
        mancha(500, 300, VERM);
        arrasta(200, 100, 1300, 700);
        bt('O');
        if (cadL) {
            SetWindowTextW(cadL, L"rascunho");
            SendMessageW(cadL, WM_KEYDOWN, VK_ESCAPE, 0);
        }
        OK(!cad && aberta(), "Esc fecha só o caderno");
        bt('O');
        OK(txt(cadL) == L"rascunho", "a legenda não se perde");
        poe(L"antes");
        pegaCorCad();
        OK(!cad && gota, "pegar cor pelo caderno");
        clique(500, 300);
        OK(cad && txt(cadL) == L"rascunho" && pegas.size() == 1 && clip() == L"antes",
           "volta ao caderno com a cor, sem mexer no que estava copiado");
        clique(700, 400);
        OK(!cad && aberta() && objs.empty(), "clicar fora fecha só o caderno");
        limpa();
        {
            wstring q = cf + L"\\Prints\\Trancada.md";
            FILE *f = _wfopen(q.c_str(), L"wb");
            if (f) {
                fputs("x", f);
                fclose(f);
            }
            SetFileAttributesW(q.c_str(), FILE_ATTRIBUTE_READONLY);
            ultimoErro.clear();
            nova();
            arrasta(200, 100, 1300, 700);
            bt('O');
            if (cadA)
                SetWindowTextW(cadA, L"Trancada");
            envia();
            OK(aberta() && cad && !ultimoErro.empty() && le(L"\\Prints\\Trancada.md") == "x",
               "nota trancada: avisa e não fecha nada");
            SetFileAttributesW(q.c_str(), FILE_ATTRIBUTE_NORMAL);
            limpa();
        }
        // achados da quarta revisão
        {
            const wchar_t *q = L"\\Prints\\Lista minha.md";
            FILE *f = _wfopen((cf + q).c_str(), L"wb");
            if (f) {
                fputs("| Item | Preço | Qtd |\n| --- | --- | --- |\n| Pedal | 90 | 2 |\n", f);
                fclose(f);
            }
            nova();
            arrasta(200, 100, 1300, 700);
            bt('O');
            if (cadA)
                SetWindowTextW(cadA, L"Lista minha");
            envia();
            t = le(q);
            OK(t.find("| Pedal | 90 | 2 |\n\n| Print | Cor | Legenda |\n") != std::string::npos,
               "não mistura o print numa tabela do usuário");
            if (aberta())
                fecha();
        }
        {
            const wchar_t *q = L"\\Prints\\Vazia.md";
            FILE *f = _wfopen((cf + q).c_str(), L"wb");
            if (f) {
                fputs("| Print | Cor | Legenda |\n| ----- | --- | ------- |\n", f);
                fclose(f);
            }
            nova();
            arrasta(200, 100, 1300, 700);
            bt('O');
            if (cadA)
                SetWindowTextW(cadA, L"Vazia");
            if (cadL)
                SetWindowTextW(cadL, L"a\\|b 100%% c");
            envia();
            t = le(q);
            OK(conta(t, "| Print |") == 1 && conta(t, "![[") == 1, "continua a nossa tabela mesmo sem nenhuma linha");
            OK(t.find("| a\\\\\\|b 100\\%\\% c |\n") != std::string::npos,
               "barra invertida e %% na legenda não estragam a nota");
            if (aberta())
                fecha();
        }
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        bt(VK_RETURN);
        OK(aberta() && cad, "Enter na captura não fecha nada com o caderno aberto");
        if (aberta())
            bt(VK_ESCAPE);
        OK(aberta() && cad, "Esc na captura não fecha nada com o caderno aberto");
        limpa();
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        if (cadL)
            SetWindowTextW(cadL, L"rascunho");
        SendMessageW(H, WM_DISPLAYCHANGE, 32, MAKELPARAM(1600, 1000));
        OK(aberta(), "mudar a resolução com o caderno aberto não perde o print");
        if (aberta()) {
            if (!cad)
                bt('O');
            OK(txt(cadL) == L"rascunho", "nem a legenda");
        }
        limpa();
        nova();
        arrasta(200, 100, 1300, 700);
        bt('O');
        pegaCorCad();
        ev(WM_RBUTTONUP, 500, 300);
        OK(!gota && cad, "botão direito no conta-gotas volta ao caderno");
        limpa();
        nova();
        mancha(1500, 900, VERM);
        arrasta(200, 100, 700, 500);
        bt('W');
        bt('I');
        clique(1500, 900);
        OK(folha && pegas.size() == 1 && pegas[0] == VERM, "com espaço em branco, a cor vem da tela original");
        {
            bt('I');
            ev(WM_MOUSEMOVE, 1450, 850);
            Dib d(1600, 1000);
            pinta(d.dc, 0, 0, RECT{0, 0, 1600, 1000});
            GdiFlush();
            OK((d.px[(size_t)905 * 1600 + 1505] & 0xffffff) == 0xc8372d, "e a tela original aparece para escolher");
            bt(VK_ESCAPE);
        }
        limpa();
        nova(1366, 768);
        clique(1200, 700);
        bt('O');
        {
            RECT r = {};
            if (cad)
                GetWindowRect(cad, &r);
            OK(cad && r.left >= 0 && r.top >= 0 && r.right <= 1366 && r.bottom <= 768, "o caderno cabe na tela cheia");
        }
        limpa();
        OK(!cad, "fechar a captura fecha o caderno");
        gravaIni(L"obsidian", L"assunto", L"");
    }
    {                                             // anotações refinadas
        auto escuro = [](const PDib &d, RECT r) { // pontos da letra preta que continuam pretos
            int n = 0;
            for (int y = r.top; y < r.bottom; y++)
                for (int x = r.left; x < r.right; x++)
                    n += (px3(d, x, y) & 0xf0f0f0) == 0;
            return n;
        };
        nova();
        arrasta(900, 100, 1500, 700);
        bt('A');
        arrasta(1000, 300, 1300, 300);
        bt(VK_ESCAPE);
        PDib d = compoe();
        OK(px3(d, 388, 196) == 0xe0443e && px3(d, 388, 204) == 0xe0443e, "a ponta da seta é cheia");
        auto grossura = [&](int x) {
            int n = 0;
            for (int y = 180; y < 220; y++)
                n += px3(d, x, y) == 0xe0443e;
            return n;
        };
        OK(grossura(110) >= 1 && grossura(110) < grossura(360), "a seta começa fina e engrossa até a ponta");
        nova();
        arrasta(900, 100, 1500, 700);
        bt('R');
        arrasta(1000, 300, 1300, 400);
        d = compoe();
        OK(px3(d, 99, 199) != 0xe0443e && px3(d, 250, 200) == 0xe0443e, "a caixa tem canto suave");
        nova();
        arrasta(50, 50, 900, 700);
        PDib antesM = compoe();
        RECT letra = {20, 15, 400, 36};
        bt('M');
        OK(cor == COR_MARCA, "o marca-texto começa em amarelo");
        arrasta(60, 75, 500, 75);
        d = compoe();
        OK(escuro(antesM, letra) > 50 && escuro(d, letra) >= escuro(antesM, letra) * 95 / 100,
           "o marca-texto não apaga a letra");
        DWORD m = px3(d, 300, 17);
        OK((m >> 16) > 230 && (m & 255) < 150, "e o realce é amarelo vivo");
        bt('A');
        OK(cor == CORES[0], "a seta continua na cor dela");
        bt('M');
        cor = CORES[4];
        bt('R');
        OK(cor == CORES[0], "trocar a cor do marca-texto não muda a das outras");
        bt('M');
        OK(cor == CORES[4], "e ela fica guardada no marca-texto");
        nova();
        {
            RECT r = {900, 100, 1500, 700};
            HBRUSH b = CreateSolidBrush(RGB(0x20, 0x24, 0x2c));
            FillRect(foto->dc, &r, b);
            DeleteObject(b);
        }
        arrasta(900, 100, 1500, 700);
        bt('M');
        arrasta(1000, 300, 1300, 300);
        d = compoe();
        OK((px3(d, 250, 200) >> 16) > 0x50, "o marca-texto aparece em fundo escuro");
        bt('T');
        clique(1000, 500);
        digita(L"Recibo");
        bt(VK_ESCAPE);
        d = compoe();
        int brancos = 0;
        for (int y = 380; y < 440; y++)
            for (int x = 90; x < 220; x++)
                brancos += px3(d, x, y) == 0xffffff;
        OK(brancos > 100, "o texto tem contorno que separa do fundo");

        nova();
        arrasta(100, 50, 1500, 800);
        bt('A');
        arrasta(900, 300, 1200, 420);
        bt('M');
        arrasta(150, 115, 700, 130);
        bt('P');
        arrasta(500, 500, 900, 600);
        bt('S');
        clique(1100, 500);
        digita(L"Nota");
        bt(VK_ESCAPE);
        bt('T');
        clique(300, 300);
        digita(L"Texto solto");
        bt(VK_ESCAPE);
        larga();
        PDib inteiro = std::make_shared<Dib>(1600, 1000), partes = std::make_shared<Dib>(1600, 1000);
        pinta(inteiro->dc, 0, 0, RECT{0, 0, 1600, 1000});
        for (int y = 0; y < 1000; y += 125)
            for (int x = 0; x < 1600; x += 160) {
                Dib q(160, 125);
                pinta(q.dc, x, y, RECT{x, y, x + 160, y + 125});
                BitBlt(partes->dc, x, y, 160, 125, q.dc, 0, 0, SRCCOPY);
            }
        GdiFlush();
        OK(difs(inteiro, partes) == 0, "redesenhar em pedaços dá a mesma imagem");
        retrato(L"29-refinado.png");

        nova();
        arrasta(900, 100, 1500, 700);
        tam = 15;
        bt('A');
        arrasta(1000, 130, 1400, 130);
        bt('V');
        arrasta(1480, 220, 920, 100);
        OK(escolhidas().size() == 1, "o laço pega seta grossa perto da borda");
        tam = 3;
        nova();
        arrasta(900, 100, 1500, 700);
        bt('M');
        PDib limpo = compoe();
        ev(WM_LBUTTONDOWN, 1000, 300);
        ev(WM_MOUSEMOVE, 1200, 300);
        ev(WM_MOUSEMOVE, 1200, 310);
        ev(WM_LBUTTONUP, 1200, 310);
        {
            PDib d = compoe();
            int ultima = 0;
            for (int x = 300; x < 400; x++)
                if (px3(d, x, 205) != px3(limpo, x, 205))
                    ultima = x;
            int colunas = 0;
            for (int y = 190; y < 225; y++)
                colunas += px3(d, ultima, y) != px3(limpo, ultima, y);
            OK(colunas < 14, "a curva do marca-texto não é cortada reta");
        }
        nova();
        arrasta(900, 100, 1500, 700);
        bt('M');
        limpo = compoe();
        ev(WM_LBUTTONDOWN, 1200, 300);
        ev(WM_MOUSEMOVE, 1201, 300);
        ev(WM_LBUTTONUP, 1201, 300);
        {
            PDib d = compoe();
            int largura = 0;
            for (int x = 280; x < 320; x++)
                largura += px3(d, x, 200) != px3(limpo, x, 200);
            OK(largura > 15, "um toque do marca-texto deixa uma marca visível");
        }
        nova();
        arrasta(900, 100, 1500, 700);
        PDib semRisco = std::make_shared<Dib>(1600, 1000), comRisco = std::make_shared<Dib>(1600, 1000);
        bt('M');
        pinta(semRisco->dc, 0, 0, RECT{0, 0, 1600, 1000});
        arrasta(1000, 130, 1300, 101);
        pinta(comRisco->dc, 0, 0, RECT{0, 0, 1600, 1000});
        GdiFlush();
        OK(px3(semRisco, 1280, 95) == px3(comRisco, 1280, 95) && px3(semRisco, 1280, 108) != px3(comRisco, 1280, 108),
           "o marca-texto não passa da borda da área");
        fecha();
    }
    {
        SHFILEOPSTRUCTW op = {};
        wstring ap = curta.substr(0, curta.size() - 1) + wstring(1, L'\0');
        op.wFunc = FO_DELETE;
        op.pFrom = ap.c_str();
        op.fFlags = FOF_NO_UI;
        SHFileOperationW(&op);
    }
    printf("\n%d testes, %d falhas\n", total, falhas);
    ExitProcess(falhas ? 1 : 0);
}
