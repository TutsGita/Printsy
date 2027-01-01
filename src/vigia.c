// Vigia: fica sempre aberto. Só cuida do atalho e do ícone; todo o resto vive no editor,
// que é outro processo e devolve a memória ao fechar.
#define UNICODE
#include <windows.h>
#include <shellapi.h>
#include "comum.h"

enum { M_CAPTURAR = 1, M_ATALHO, M_PASTA, M_INICIO, M_SAIR, T_ENXUGA = 1, T_TENTA = 2, T_VOLTA = 3, T_GANCHO = 4 };

static WCHAR dir[MAX_PATH], ini[MAX_PATH], editor[MAX_PATH], eu[MAX_PATH], nome[64], linha[MAX_PATH + 40], txt[200];
static NOTIFYICONDATAW nid;
static HWND janela;
static UINT tecla, mods, msgBarra;
static BOOL ativo, pausado; // pausado: a janela "Mudar atalho" está aberta
static HHOOK gancho;
static BOOL segurando;
static DWORD visto; // visto: hora do último aperto recebido
static const WCHAR RUN[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// sem biblioteca C: o compilador ainda pode pedir estas duas
void *memset(void *d, int c, size_t n) {
    volatile char *p = d;
    while (n--)
        *p++ = (char)c;
    return d;
}

void *memcpy(void *d, const void *s, size_t n) {
    volatile char *p = d;
    const char *q = s;
    while (n--)
        *p++ = *q++;
    return d;
}

static void enxuga(void) {
    SetProcessWorkingSetSize(GetCurrentProcess(), (SIZE_T)-1, (SIZE_T)-1);
}

static void enxugaDepois(void) {
    SetTimer(janela, T_ENXUGA, 1500, NULL);
}

static void lerIni(void) {
    tecla = GetPrivateProfileIntW(L"atalho", L"tecla", VK_SNAPSHOT, ini);
    mods = GetPrivateProfileIntW(L"atalho", L"mods", 0, ini);
    GetPrivateProfileStringW(L"atalho", L"nome", L"Print Screen", nome, 64, ini);
}

// O Windows entrega o Print Screen para a captura dele mesmo com o atalho registrado; por isso, só nessa
// tecla, o Printsy a recebe antes de todos. As outras teclas passam direto: nada é guardado nem alterado.
static BOOL perdida(DWORD agora) {
    return segurando && agora - visto > 2000;
} // o soltar da tecla se perdeu (ex.: uma janela de administrador tomou o foco)

static LRESULT CALLBACK antes(int c, WPARAM w, LPARAM l) {
    if (c == HC_ACTION && ((KBDLLHOOKSTRUCT *)l)->vkCode == VK_SNAPSHOT) {
        DWORD agora = GetTickCount();
        if (perdida(agora))
            segurando = FALSE;
        if (w == WM_KEYUP || w == WM_SYSKEYUP) {
            if (segurando) {
                segurando = FALSE;
                return 1;
            }
        } else if (segurando) {
            visto = agora;
            return 1;
        } else {
            UINT m = (GetAsyncKeyState(VK_CONTROL) < 0 ? MOD_CONTROL : 0) |
                     (GetAsyncKeyState(VK_MENU) < 0 ? MOD_ALT : 0) | (GetAsyncKeyState(VK_SHIFT) < 0 ? MOD_SHIFT : 0) |
                     ((GetAsyncKeyState(VK_LWIN) < 0 || GetAsyncKeyState(VK_RWIN) < 0) ? MOD_WIN : 0);
            if (pausado) {
                HWND a = FindWindowW(CLASSE_ATALHO, NULL);
                if (a && GetForegroundWindow() == a) {
                    segurando = TRUE;
                    visto = agora;
                    PostMessageW(a, WM_PRINT_APERTADO, m, 0);
                    return 1;
                }
            } else if (tecla == VK_SNAPSHOT && m == mods) {
                segurando = TRUE;
                visto = agora;
                PostMessageW(janela, WM_HOTKEY, 1, 0);
                return 1;
            }
        }
    }
    return CallNextHookEx(NULL, c, w, l);
}

static void soltaGancho(void) {
    if (gancho) {
        UnhookWindowsHookEx(gancho);
        gancho = NULL;
    }
    segurando = FALSE;
    KillTimer(janela, T_GANCHO);
}

static BOOL
poeGancho(void) { // refeito de minuto em minuto: o Windows pode soltá-lo, e outro programa pode passar na frente
    soltaGancho();
    gancho = SetWindowsHookExW(WH_KEYBOARD_LL, antes, GetModuleHandleW(NULL), 0);
    if (gancho)
        SetTimer(janela, T_GANCHO, 60000, NULL);
    return gancho != NULL;
}

static BOOL registrar(void) {
    UnregisterHotKey(janela, 1);
    soltaGancho();
    ativo = RegisterHotKey(janela, 1, mods | MOD_NOREPEAT,
                           tecla); // no Print Screen é só reserva, para quando o gancho não é chamado
    if (tecla == VK_SNAPSHOT && poeGancho())
        ativo = TRUE;
    if (ativo)
        KillTimer(janela, T_TENTA);
    else
        SetTimer(janela, T_TENTA, 10000, NULL);
    return ativo;
}

static void dica(void) {
    lstrcpyW(nid.szTip, L"Printsy: ");
    lstrcatW(nid.szTip, nome);
    lstrcatW(nid.szTip, ativo ? L" captura a tela" : L" está em uso por outro programa");
}

static void icone(DWORD acao) {
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    dica();
    Shell_NotifyIconW(acao, &nid);
}

static void avisoOcupado(void) {
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = NIIF_WARNING;
    lstrcpyW(nid.szInfoTitle, L"Atalho ocupado");
    lstrcpyW(nid.szInfo, nome);
    lstrcatW(nid.szInfo,
             L" já é usado por outro programa. Feche o outro programa ou clique aqui para mudar o atalho do Printsy.");
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void abrir(LPCWSTR arg) {
    static STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    si.cb = sizeof si;
    lstrcpyW(linha, L"\"");
    lstrcatW(linha, editor);
    lstrcatW(linha, L"\" ");
    lstrcatW(linha, arg);
    if (CreateProcessW(editor, linha, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        AllowSetForegroundWindow(pi.dwProcessId);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    } else
        MessageBoxW(NULL, L"Não encontrei o PrintsyEditor.exe. Ele precisa ficar na mesma pasta do Printsy.exe.",
                    L"Printsy", MB_ICONERROR);
    enxuga();
    enxugaDepois();
}

static BOOL iniciaJunto(void) {
    return RegGetValueW(HKEY_CURRENT_USER, RUN, L"Printsy", RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}

static void trocaInicio(void) {
    if (iniciaJunto())
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN, L"Printsy");
    else {
        lstrcpyW(linha, L"\"");
        lstrcatW(linha, eu);
        lstrcatW(linha, L"\" /inicio");
        if (RegSetKeyValueW(HKEY_CURRENT_USER, RUN, L"Printsy", REG_SZ, linha, (lstrlenW(linha) + 1) * 2))
            MessageBoxW(NULL, L"O Windows não deixou ligar o início automático.", L"Printsy", MB_ICONERROR);
    }
}

static void menu(void) {
    POINT p;
    HMENU m = CreatePopupMenu();
    UINT r;
    menusEscuros();
    if (!ativo && !pausado)
        registrar();
    icone(NIM_MODIFY);
    lstrcpyW(txt, L"Capturar agora\t");
    lstrcatW(txt, nome);
    AppendMenuW(m, MF_STRING, M_CAPTURAR, txt);
    AppendMenuW(m, MF_STRING, M_ATALHO, L"Mudar atalho...");
    AppendMenuW(m, MF_STRING, M_PASTA, L"Abrir pasta dos prints");
    AppendMenuW(m, MF_STRING | (iniciaJunto() ? MF_CHECKED : 0), M_INICIO, L"Iniciar com o Windows");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, M_SAIR, L"Sair do Printsy");
    SetMenuDefaultItem(m, M_CAPTURAR, FALSE);
    GetCursorPos(&p);
    SetForegroundWindow(janela);
    r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, janela, NULL);
    PostMessageW(janela, WM_NULL, 0, 0);
    DestroyMenu(m);
    switch (r) {
    case M_CAPTURAR:
        abrir(L"");
        break;
    case M_ATALHO:
        abrir(L"/atalho");
        break;
    case M_PASTA:
        abrir(L"/pasta");
        break;
    case M_INICIO:
        trocaInicio();
        break;
    case M_SAIR:
        DestroyWindow(janela);
        return;
    }
    enxugaDepois();
}

static void retoma(void) {
    pausado = FALSE;
    KillTimer(janela, T_VOLTA);
    lerIni();
    registrar();
    icone(NIM_MODIFY);
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == msgBarra && msgBarra) {
        icone(NIM_ADD);
        enxugaDepois();
        return 0;
    } // o Explorer reiniciou
    switch (m) {
    case WM_HOTKEY:
        abrir(L"");
        return 0;
    case WM_JA_ABERTO:
        if (ativo || pausado)
            abrir(L"/aviso");
        else {
            avisoOcupado();
            enxugaDepois();
        }
        return 0;
    case WM_TRAY:
        if (LOWORD(l) == WM_LBUTTONUP)
            abrir(L"");
        else if (LOWORD(l) == WM_RBUTTONUP)
            menu();
        else if (LOWORD(l) == NIN_BALLOONUSERCLICK)
            abrir(L"/atalho");
        else
            enxugaDepois();
        return 0;
    case WM_NOVA_TECLA: {
        UINT t = tecla, o = mods;
        tecla = (UINT)w;
        mods = (UINT)l;
        if (registrar())
            return 1;
        tecla = t;
        mods = o;
        registrar();
        return 0;
    }
    case WM_PAUSA:
        if (w) {
            UnregisterHotKey(h, 1);
            ativo = FALSE;
            pausado = TRUE;
            poeGancho();
            KillTimer(h, T_TENTA);
            SetTimer(h, T_VOLTA, 2000, NULL);
        } else
            retoma();
        enxugaDepois();
        return 1;
    case WM_TIMER:
        if (w == T_ENXUGA)
            KillTimer(h, T_ENXUGA);
        else if (w == T_GANCHO) {
            if (!segurando || perdida(GetTickCount()))
                poeGancho();
        } else if (w == T_VOLTA) {
            if (!FindWindowW(CLASSE_ATALHO, NULL))
                retoma();
        } // a janela caiu sem avisar
        else if (registrar())
            icone(NIM_MODIFY);
        enxuga();
        return 0;
    case WM_DESTROY:
        soltaGancho();
        Shell_NotifyIconW(NIM_DELETE, &nid);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static BOOL comWindows(void) {
    WCHAR *c = GetCommandLineW();
    for (; *c; c++)
        if (c[0] == L' ' && c[1] == L'/' && c[2] == L'i')
            return TRUE;
    return FALSE;
} // aberto pelo próprio Windows: não avisa

void inicio(void) {
    static WNDCLASSW wc;
    static MSG msg;
    WCHAR *p, *b;
    BOOL jaAberto;
    CreateMutexW(NULL, FALSE, L"PrintsyVigiaUnico");
    jaAberto = GetLastError() == ERROR_ALREADY_EXISTS;
    GetModuleFileNameW(NULL, eu, MAX_PATH - 24);
    lstrcpyW(dir, eu);
    for (b = p = dir; *p; p++)
        if (*p == L'\\')
            b = p;
    *b = 0;
    lstrcpyW(ini, dir);
    lstrcatW(ini, L"\\printsy.ini");
    lstrcpyW(editor, dir);
    lstrcatW(editor, L"\\PrintsyEditor.exe");
    if (jaAberto) {
        HWND a = FindWindowW(CLASSE_VIGIA, NULL);
        if (a)
            PostMessageW(a, WM_JA_ABERTO, 0, 0);
        ExitProcess(0);
    }
    lerIni();
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = CLASSE_VIGIA;
    RegisterClassW(&wc);
    msgBarra = RegisterWindowMessageW(L"TaskbarCreated");
    janela = CreateWindowExW(WS_EX_TOOLWINDOW, CLASSE_VIGIA, L"Printsy", WS_POPUP, 0, 0, 0, 0, NULL, NULL, wc.hInstance,
                             NULL);
    registrar();
    nid.cbSize = sizeof nid;
    nid.hWnd = janela;
    nid.uID = 1;
    nid.uCallbackMessage = WM_TRAY;
    nid.hIcon = LoadImageW(wc.hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                           GetSystemMetrics(SM_CYSMICON), 0);
    icone(NIM_ADD);
    if (!ativo)
        avisoOcupado();
    else if (!comWindows())
        abrir(L"/aviso");
    enxuga();
    enxugaDepois(); // já nasce abaixo de 1 MB, e limpa de novo quando o Windows terminar de mostrar o ícone
    while (GetMessageW(&msg, NULL, 0, 0) > 0)
        DispatchMessageW(&msg);
    ExitProcess(0);
}
