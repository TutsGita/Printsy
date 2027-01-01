// Imagens da página do projeto, desenhadas pelo próprio programa sobre telas inventadas.
// Uso: testes\saida\teste.exe /telas  (grava em design\telas)
static bool cena(const wchar_t *arquivo) {
    nova();
    G::Bitmap b((saida + arquivo).c_str());
    if (b.GetLastStatus() != G::Ok)
        return false;
    G::Graphics g(foto->dc);
    g.DrawImage(&b, 0, 0, 1600, 1000);
    GdiFlush();
    preto->px[0] = 0;
    return true;
}

static int geraTelas() {
    saida = dirApp + L"\\..\\..\\design\\telas\\";
    if (!cena(L"cenas\\pedido.png")) {
        printf("FAIL  falta design/telas/cenas/pedido.png\n");
        return 1;
    }
    arrasta(150, 70, 1450, 760);
    bt('X');
    arrasta(341, 287, 496, 319);
    bt('M');
    arrasta(343, 346, 608, 346);
    bt('C');
    arrasta(744, 606, 866, 654);
    larga();
    retrato(L"esconder.png");
    bt('S');
    clique(1080, 250);
    digita(L"Conferir o total antes de enviar");
    bt(VK_ESCAPE);
    bt('A');
    arrasta(1120, 348, 872, 622);
    bt('T');
    clique(612, 507);
    digita(L"Faltou 1");
    bt(VK_ESCAPE);
    larga();
    retrato(L"editor.png");
    fecha();

    cena(L"cenas\\ajustes.png");
    arrasta(520, 90, 1350, 680);
    bt('N');
    clique(1128, 294);
    clique(1128, 404);
    clique(850, 543);
    bt('T');
    clique(886, 530);
    digita(L"Teste antes de imprimir tudo");
    bt(VK_ESCAPE);
    bt('R');
    arrasta(562, 510, 820, 576);
    larga();
    retrato(L"passos.png");
    fecha();

    cena(L"cenas\\cores.png");
    arrasta(600, 205, 1000, 640);
    bt('I');
    ev(WM_MOUSEMOVE, 800, 350);
    retrato(L"conta-gotas.png");
    clique(800, 350);
    bt('I');
    clique(735, 520);
    aviso.clear();
    cadTem = true;
    cadAss = L"Puzzle das cadeiras";
    cadLeg = L"Terracota: abre a porta da sala 2";
    abreCaderno();
    Dib d(foto->w, foto->h);
    pinta(d.dc, 0, 0, RECT{0, 0, d.w, d.h});
    RECT r;
    GetWindowRect(cad, &r);
    Dib c(r.right - r.left, r.bottom - r.top);
    SendMessageW(cad, WM_PRINT, (WPARAM)c.dc, PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND);
    BitBlt(d.dc, r.left, r.top, c.w, c.h, c.dc, 0, 0, SRCCOPY);
    png(d, L"caderno.png");
    fechaCaderno();
    fecha();
    cena(L"cenas\\capa.png");
    arrasta(320, 200, 1280, 670);
    bt('X');
    arrasta(536, 382, 750, 426);
    bt('M');
    arrasta(546, 470, 748, 470);
    bt('C');
    arrasta(528, 502, 684, 560);
    bt('S');
    clique(970, 260);
    digita(L"Conferir o total antes de enviar");
    bt(VK_ESCAPE);
    bt('A');
    arrasta(1010, 372, 694, 522);
    larga();
    retrato(L"capa.png");
    fecha();
    return 0;
}
