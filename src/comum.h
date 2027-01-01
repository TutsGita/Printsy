// Combinado entre o vigia (Printsy.exe) e o editor (PrintsyEditor.exe)
#pragma once
#define CLASSE_VIGIA L"PrintsyVigia"
#define CLASSE_ATALHO L"PrintsyAtalho"
#define WM_TRAY (WM_APP + 1)
#define WM_NOVA_TECLA (WM_APP + 2)     // wParam=tecla, lParam=modificadores; devolve 1 se conseguiu registrar
#define WM_PAUSA (WM_APP + 3)          // wParam=1 solta o atalho, 0 registra de novo
#define WM_JA_ABERTO (WM_APP + 4)      // abriram o Printsy.exe de novo: mostre em que pé está
#define WM_PRINT_APERTADO (WM_APP + 5) // para a janela "Mudar atalho": apertaram Print Screen; wParam=modificadores

// Menus do Windows no tema escuro. A função não tem nome público (ordinal 135 da uxtheme) e existe desde a versão 1809;
// em versão mais antiga, o menu continua claro.
static void menusEscuros(void) {
    typedef LONG(WINAPI * VERSAO)(OSVERSIONINFOW *);
    typedef int(WINAPI * MODO)(int);
    typedef void(WINAPI * REFAZ)(void);
    static int feito;
    OSVERSIONINFOW v;
    HMODULE n = GetModuleHandleW(L"ntdll.dll"), u;
    VERSAO f;
    if (feito || !n)
        return;
    feito = 1;
    f = (VERSAO)(void *)GetProcAddress(n, "RtlGetVersion");
    v.dwOSVersionInfoSize = sizeof v;
    if (!f || f(&v) || v.dwBuildNumber < 17763)
        return;
    u = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!u)
        return;
    {
        MODO m = (MODO)(void *)GetProcAddress(u, (LPCSTR)135);
        REFAZ r = (REFAZ)(void *)GetProcAddress(u, (LPCSTR)136);
        if (m)
            m(2);
        if (r)
            r();
    } // 2 = sempre escuro
}
