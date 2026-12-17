/* SPDX-License-Identifier: MPL-2.0
 * Emerald HD desktop hub. Windows-native control surface for the local,
 * original-first research environment; no shell/batch launchers required.
 * Does not embed copyrighted game assets or change the emulated game.
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>
#include <stdbool.h>

#define PATH_CAP 2048
#define CMD_CAP 8192
#define ID_HD 101
#define ID_NEW 102
#define ID_STOCK 103
#define ID_VRAM 104
#define ID_BUILD 105
#define ID_TEST 106
#define ID_ZONES 107
#define ID_AUDIT 108
#define ID_DASH 109
#define ID_LOG 110
#define ID_VIDEO 111
#define ID_OPEN_VIDEO 112
#define ID_TIMER 1

static WCHAR root[PATH_CAP], last_log[PATH_CAP], job_name[96];
static HWND main_window, status_text, buttons[12];
static HANDLE current_job, hd_game;
static HFONT title_font, normal_font;
static HBRUSH background_brush;
static const COLORREF BG = RGB(20,20,20), FG = RGB(236,236,236);
static const COLORREF PANEL = RGB(43,43,43), ACCENT = RGB(255,102,0);
static const WCHAR *labels[12] = {
    L"Gioca HD (slot ricerca)", L"Gioca HD (slot nuova partita)",
    L"mGBA originale", L"HD - VRAM senza salvataggi",
    L"Compila il motore HD", L"Esegui i test",
    L"20 zone - preflight", L"Audit statico Hoenn",
    L"Apri dashboard 518 mappe", L"Apri ultimo log",
    L"Registra video QA", L"Apri ultimo video QA"
};

static void file_at(WCHAR *out, size_t cap, const WCHAR *relative) {
    _snwprintf_s(out, cap, _TRUNCATE, L"%ls\\%ls", root, relative);
}
static bool exists(const WCHAR *path) {
    DWORD a = GetFileAttributesW(path);
    return a != INVALID_FILE_ATTRIBUTES;
}
static bool directory(const WCHAR *relative) {
    WCHAR full[PATH_CAP];
    file_at(full, PATH_CAP, relative);
    return CreateDirectoryW(full, NULL) || GetLastError() == ERROR_ALREADY_EXISTS;
}
static void set_status(const WCHAR *message) {
    if (status_text) SetWindowTextW(status_text, message);
}
static void show_error(const WCHAR *title, const WCHAR *message) {
    MessageBoxW(main_window, message, title, MB_OK | MB_ICONERROR);
    set_status(message);
}
static bool require_file(const WCHAR *relative) {
    WCHAR path[PATH_CAP];
    file_at(path, PATH_CAP, relative);
    if (exists(path)) return true;
    WCHAR message[PATH_CAP + 120];
    _snwprintf_s(message, _countof(message), _TRUNCATE,
                 L"File mancante:\n%ls\n\nNessun processo avviato.", path);
    show_error(L"Prerequisito non disponibile", message);
    return false;
}
static void archive_last(const WCHAR *relative, const WCHAR *stem) {
    WCHAR source[PATH_CAP], destination[PATH_CAP];
    file_at(source, PATH_CAP, relative);
    if (!exists(source)) return;
    if (!directory(L"local-output\\launcher")) return;
    if (!directory(L"local-output\\launcher\\history")) return;
    SYSTEMTIME now;
    GetLocalTime(&now);
    for (unsigned n=0; n<100; ++n) {
        WCHAR name[200];
        _snwprintf_s(name, _countof(name), _TRUNCATE,
          L"local-output\\launcher\\history\\%ls-%04u%02u%02u-%02u%02u%02u-%02u.txt",
          stem, now.wYear, now.wMonth, now.wDay,
          now.wHour, now.wMinute, now.wSecond, n);
        file_at(destination, PATH_CAP, name);
        if (CopyFileW(source, destination, TRUE)) break;
        if (GetLastError()!=ERROR_FILE_EXISTS) break;
    }
}

/* Launches the target program directly (no cmd.exe or .bat). The original
 * game and the research viewer remain separate processes and use private
 * save/session paths. stdio can be captured to a local ignored log.
 */
static HANDLE spawn(const WCHAR *program, const WCHAR *arguments,
                    const WCHAR *log, bool console) {
    WCHAR command[CMD_CAP];
    if (_snwprintf_s(command, _countof(command), _TRUNCATE,
                     L"\"%ls\" %ls", program, arguments ? arguments : L"") < 0) {
        show_error(L"Avvio non riuscito", L"Riga di comando troppo lunga.");
        return NULL;
    }
    SECURITY_ATTRIBUTES security = {sizeof(security), NULL, TRUE};
    HANDLE output = INVALID_HANDLE_VALUE;
    STARTUPINFOW startup = {0};
    startup.cb = sizeof(startup);
    BOOL inherit = FALSE;
    if (log) {
        output = CreateFileW(log, GENERIC_WRITE, FILE_SHARE_READ, &security,
                             CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (output == INVALID_HANDLE_VALUE) {
            show_error(L"Log non disponibile", L"Impossibile aprire il file di log.");
            return NULL;
        }
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = output;
        startup.hStdError = output;
        startup.hStdInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ,
                                 &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (startup.hStdInput == INVALID_HANDLE_VALUE) {
            CloseHandle(output);
            return NULL;
        }
        inherit = TRUE;
    }
    PROCESS_INFORMATION process = {0};
    DWORD flags = console ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW;
    BOOL ok = CreateProcessW(program, command, NULL, NULL, inherit, flags,
                             NULL, root, &startup, &process);
    DWORD error = ok ? ERROR_SUCCESS : GetLastError();
    if (log) {
        CloseHandle(output);
        CloseHandle(startup.hStdInput);
    }
    if (!ok) {
        WCHAR message[360];
        _snwprintf_s(message, _countof(message), _TRUNCATE,
             L"Impossibile avviare il programma (errore Windows %lu).", error);
        show_error(L"Avvio non riuscito", message);
        return NULL;
    }
    CloseHandle(process.hThread);
    return process.hProcess;
}
static bool prepare_logs(void) {
    return directory(L"local-output") && directory(L"local-output\\launcher");
}
/* A research save is a seed, NEVER the writable session itself. */
static bool hd_running(void) {
    if (!hd_game) return false;
    if (WaitForSingleObject(hd_game, 0) == WAIT_TIMEOUT) return true;
    CloseHandle(hd_game); hd_game = NULL;
    return false;
}
static void launch_hd(bool new_game, bool vram) {
    if (current_job || hd_running()) {
        show_error(L"Operazione in corso",
                   L"Chiudi prima il gioco HD o termina la compilazione corrente.");
        return;
    }
    if (!require_file(L"Pokemon - Versione Smeraldo.gba") ||
        !require_file(L"local-build\\bin\\SmeraldoHD_World_HD.exe")) return;
    if (!prepare_logs()) {
        show_error(L"Log non disponibile", L"Impossibile preparare la cartella locale.");
        return;
    }
    WCHAR program[PATH_CAP], rom[PATH_CAP], seed[PATH_CAP], slot[PATH_CAP];
    WCHAR log[PATH_CAP], replay[PATH_CAP], args[CMD_CAP];
    file_at(program, PATH_CAP, L"local-build\\bin\\SmeraldoHD_World_HD.exe");
    file_at(rom, PATH_CAP, L"Pokemon - Versione Smeraldo.gba");
    file_at(seed, PATH_CAP,
        L"Salvataggi_privati\\zone-seeds\\Lega_Completa_ITA.sav");
    file_at(log, PATH_CAP, L"local-output\\last-live-session.log");
    file_at(replay, PATH_CAP, L"local-output\\last-live-inputs.txt");
    if (vram) {
        /* Non-validated graphics must not write any user's saved progress. */
        if (exists(seed))
            _snwprintf_s(args, _countof(args), _TRUNCATE,
                         L"--rom \"%ls\" --save \"%ls\"",rom,seed);
        else
            _snwprintf_s(args, _countof(args), _TRUNCATE,L"--rom \"%ls\"",rom);
    } else {
        if (!directory(L"Salvataggi_privati") ||
            !directory(L"Salvataggi_privati\\sessioni") ||
            !directory(L"Salvataggi_privati\\sessioni\\hd")) {
            show_error(L"Salvataggio",L"Impossibile creare la cartella privata dei salvataggi HD.");
            return;
        }
        file_at(slot, PATH_CAP, new_game ?
                L"Salvataggi_privati\\sessioni\\hd\\NuovaPartita.sav" :
                L"Salvataggi_privati\\sessioni\\hd\\Ricerca.sav");
        if (!new_game && !exists(slot) && exists(seed)) {
            WIN32_FILE_ATTRIBUTE_DATA info;
            if (!GetFileAttributesExW(seed,GetFileExInfoStandard,&info) ||
                info.nFileSizeHigh ||
                (info.nFileSizeLow != 128u*1024u &&
                 info.nFileSizeLow != 128u*1024u + 16u) ||
                !CopyFileW(seed,slot,TRUE)) {
                show_error(L"Salvataggio",L"Impossibile inizializzare lo slot privato da Flash128.");
                return;
            }
        }
        _snwprintf_s(args, _countof(args), _TRUNCATE,
                     L"--rom \"%ls\" --save-session \"%ls\"",rom,slot);
    }
    wcscat_s(args, CMD_CAP, L" --fullscreen");
    archive_last(L"local-output\\last-live-session.log", L"session");
    archive_last(L"local-output\\last-live-inputs.txt", L"inputs");
    WCHAR old_trace[PATH_CAP], old_vram[64];
    DWORD trace_len=GetEnvironmentVariableW(L"SM_INPUT_REPLAY_OUTPUT",old_trace,PATH_CAP);
    DWORD vram_len=GetEnvironmentVariableW(L"SM_LIVE_BG",old_vram,_countof(old_vram));
    SetEnvironmentVariableW(L"SM_INPUT_REPLAY_OUTPUT",replay);
    SetEnvironmentVariableW(L"SM_LIVE_BG",vram ? L"1" : NULL);
    HANDLE game=spawn(program,args,log,false);
    SetEnvironmentVariableW(L"SM_INPUT_REPLAY_OUTPUT",
                            trace_len && trace_len<PATH_CAP?old_trace:NULL);
    SetEnvironmentVariableW(L"SM_LIVE_BG",
                            vram_len && vram_len<_countof(old_vram)?old_vram:NULL);
    if (game) {
        hd_game=game;
        SetTimer(main_window,ID_TIMER,350,NULL);
        set_status(vram ?
            L"HD VRAM sperimentale in esecuzione: salvataggio di ricerca non persistente." :
            L"HD in esecuzione: progressi sullo slot privato dedicato. Verifica l'ultimo log.");
        wcscpy_s(last_log,PATH_CAP,log);
    }
}
static void launch_stock(void) {
    if (!require_file(L"mGBA_stock\\mGBA-0.10.5-win64\\mGBA.exe") ||
        !require_file(L"Pokemon - Versione Smeraldo.gba")) return;
    if (!directory(L"Salvataggi_privati") ||
        !directory(L"Salvataggi_privati\\sessioni") ||
        !directory(L"Salvataggi_privati\\sessioni\\originale")) {
        show_error(L"Sessione originale", L"Impossibile creare la directory privata.");
        return;
    }
    WCHAR original[PATH_CAP], isolated[PATH_CAP], program[PATH_CAP], args[CMD_CAP];
    file_at(original, PATH_CAP, L"Pokemon - Versione Smeraldo.gba");
    file_at(isolated, PATH_CAP,
            L"Salvataggi_privati\\sessioni\\originale\\Pokemon - Versione Smeraldo.gba");
    file_at(program, PATH_CAP, L"mGBA_stock\\mGBA-0.10.5-win64\\mGBA.exe");
    if (!CopyFileW(original, isolated, TRUE) && GetLastError()!=ERROR_FILE_EXISTS) {
        show_error(L"Sessione originale", L"Copia privata della ROM non riuscita.");
        return;
    }
    _snwprintf_s(args, _countof(args), _TRUNCATE, L"\"%ls\"", isolated);
    HANDLE game = spawn(program, args, NULL, false);
    if (game) {
        CloseHandle(game);
        set_status(L"mGBA originale avviato nella sua sessione privata con salvataggi persistenti.");
    }
}
static void start_task(const WCHAR *name, const WCHAR *relative_exe,
                       const WCHAR *arguments, bool bash) {
    if (current_job || (wcscmp(name,L"build")==0 && hd_running())) {
        show_error(L"Operazione già in esecuzione",
                   L"Attendi la fine del gioco HD o del processo di compilazione.");
        return;
    }
    if (!prepare_logs()) {
        show_error(L"Log non disponibile", L"Impossibile creare local-output\\launcher.");
        return;
    }
    WCHAR program[PATH_CAP], logfile[PATH_CAP];
    if (bash) wcscpy_s(program, PATH_CAP, L"C:\\msys64\\usr\\bin\\bash.exe");
    else file_at(program, PATH_CAP, relative_exe);
    if (!exists(program)) {
        show_error(L"Strumento mancante", L"Ambiente Python/MSYS2 non disponibile.");
        return;
    }
    WCHAR logname[256];
    _snwprintf_s(logname, _countof(logname), _TRUNCATE,
                 L"local-output\\launcher\\%ls.log", name);
    archive_last(logname, name);
    file_at(logfile, PATH_CAP, logname);
    /* MinGW tools are required by some native regression tests. */
    WCHAR old_path[32768], new_path[32768];
    DWORD path_len = GetEnvironmentVariableW(L"PATH", old_path, _countof(old_path));
    _snwprintf_s(new_path, _countof(new_path), _TRUNCATE,
      L"C:\\msys64\\mingw64\\bin;C:\\msys64\\usr\\bin;%ls",
      path_len && path_len < _countof(old_path) ? old_path : L"");
    SetEnvironmentVariableW(L"PATH", new_path);
    WCHAR old_msystem[128], old_chere[128];
    DWORD mlen=GetEnvironmentVariableW(L"MSYSTEM",old_msystem,_countof(old_msystem));
    DWORD clen=GetEnvironmentVariableW(L"CHERE_INVOKING",old_chere,_countof(old_chere));
    SetEnvironmentVariableW(L"MSYSTEM", L"MINGW64");
    SetEnvironmentVariableW(L"CHERE_INVOKING", L"1");
    HANDLE job = spawn(program, arguments, logfile, false);
    SetEnvironmentVariableW(L"PATH", path_len && path_len<_countof(old_path)?old_path:NULL);
    SetEnvironmentVariableW(L"MSYSTEM",mlen && mlen<_countof(old_msystem)?old_msystem:NULL);
    SetEnvironmentVariableW(L"CHERE_INVOKING",clen && clen<_countof(old_chere)?old_chere:NULL);
    if (!job) return;
    current_job=job;
    wcscpy_s(job_name, _countof(job_name), name);
    wcscpy_s(last_log, PATH_CAP, logfile);
    WCHAR msg[200];
    _snwprintf_s(msg, _countof(msg), _TRUNCATE, L"%ls in esecuzione. Il risultato apparirà qui.",name);
    set_status(msg);
    SetTimer(main_window, ID_TIMER, 350, NULL);
}
static void open_document(const WCHAR *relative) {
    WCHAR full[PATH_CAP];
    file_at(full, PATH_CAP, relative);
    if (!exists(full)) {
        show_error(L"Documento assente", L"Il documento non esiste. Esegui prima l'audit.");
        return;
    }
    if ((INT_PTR) ShellExecuteW(main_window,L"open",full,NULL,root,SW_SHOWNORMAL)<=32)
        show_error(L"Impossibile aprire", L"Windows non riesce ad aprire il documento.");
}
static void handle_button(int id) {
    switch(id) {
      case ID_HD: launch_hd(false,false); break;
      case ID_NEW: launch_hd(true,false); break;
      case ID_STOCK: launch_stock(); break;
      case ID_VRAM: launch_hd(false,true); break;
      case ID_BUILD:
        start_task(L"build",NULL,L"-c \"bash ./build-local-mgba.sh\"",true); break;
      case ID_TEST:
        start_task(L"tests",L".venv\\Scripts\\python.exe",
                   L"-m unittest discover -s tests -v",false); break;
      case ID_ZONES:
        start_task(L"zones",L".venv\\Scripts\\python.exe",
                   L"research\\local_hoenn_20_runner.py --mode dry-run --parallel 4",false); break;
      case ID_AUDIT:
        start_task(L"hoenn",L".venv\\Scripts\\python.exe",
                   L"research\\desktop_tasks.py hoenn-audit",false); break;
      case ID_DASH: {
        WCHAR newest[PATH_CAP];
        file_at(newest, PATH_CAP, L"local-output\\hoenn_518_dashboard.html");
        if (exists(newest)) open_document(L"local-output\\hoenn_518_dashboard.html");
        else open_document(L"local-output\\hoenn_518_2026_11_06\\hoenn_518_dashboard.html");
        break;
      }
      case ID_VIDEO: {
        /* One native popup instead of stacked modal questions. All presets
         * use original GBA input; none writes ROM or research save files. */
        HMENU menu=CreatePopupMenu();
        if(!menu){show_error(L"Video QA",L"Impossibile aprire il menu.");break;}
        AppendMenuW(menu,MF_STRING,1,L"Introduzione originale (4x)");
        AppendMenuW(menu,MF_STRING,2,L"Titolo e menu iniziale (4x)");
        AppendMenuW(menu,MF_STRING,3,L"Primo ingresso nel mondo");
        AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        AppendMenuW(menu,MF_STRING,4,L"Ingresso Centro Pokémon");
        AppendMenuW(menu,MF_STRING,5,L"Uscita Centro Pokémon");
        AppendMenuW(menu,MF_STRING,6,L"Dialogo Albanova");
        AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        AppendMenuW(menu,MF_STRING,7,L"Lotta selvatica Numel (6 secondi)");
        AppendMenuW(menu,MF_STRING,14,L"Lotta Allenatore: Cuordilava (6 secondi)");
        AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        AppendMenuW(menu,MF_STRING,8,L"Borsa: apertura (6 secondi)");
        AppendMenuW(menu,MF_STRING,9,L"Borsa: ritorno alla mappa (6 secondi)");
        AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        AppendMenuW(menu,MF_STRING,10,L"Squadra Pokémon: apertura (6 secondi)");
        AppendMenuW(menu,MF_STRING,11,L"Squadra Pokémon: ritorno alla mappa (6 secondi)");
        AppendMenuW(menu,MF_SEPARATOR,0,NULL);
        AppendMenuW(menu,MF_STRING,12,L"PokéNav: apertura (6 secondi)");
        AppendMenuW(menu,MF_STRING,13,L"PokéNav: ritorno alla mappa (6 secondi)");
        RECT pos;
        GetWindowRect(buttons[ID_VIDEO-ID_HD],&pos);
        SetForegroundWindow(main_window);
        int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_LEFTALIGN|TPM_TOPALIGN,
                                  pos.left,pos.bottom,0,main_window,NULL);
        DestroyMenu(menu);
        const WCHAR *presets[]={
          L"",L"intro",L"menu",L"primo-ingresso",
          L"centro-entrata",L"centro-uscita",L"albanova-dialogo",
          L"lotta-numel",L"borsa-apertura",L"borsa-ritorno",
          L"squadra-apertura",L"squadra-ritorno",
          L"pokenav-apertura",L"pokenav-ritorno",L"allenatore-cuordilava"
        };
        const WCHAR *tasks[]={
          L"",L"video-intro",L"video-menu",L"video-first-world",
          L"video-enter",L"video-exit",L"video-dialogue",
          L"video-battle",L"video-bag-open",L"video-bag-return",
          L"video-party-open",L"video-party-return",
          L"video-pokenav-open",L"video-pokenav-return",L"video-trainer-gym"
        };
        if(choice>=1&&choice<=14){
          WCHAR args[300];
          _snwprintf_s(args,_countof(args),_TRUNCATE,
              L"research\\qa_capture_video.py --preset %ls",presets[choice]);
          start_task(tasks[choice],L".venv\\Scripts\\python.exe",args,false);
        }
        break;
      }
      case ID_OPEN_VIDEO: {
        WCHAR search[PATH_CAP], folder[PATH_CAP]={0};
        file_at(search,PATH_CAP,L"local-output\\qa-video\\*");
        WIN32_FIND_DATAW item;
        HANDLE found=FindFirstFileW(search,&item);
        FILETIME newest={0,0};
        if(found!=INVALID_HANDLE_VALUE){
          do {
            if(!(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
               wcscmp(item.cFileName,L".")==0 || wcscmp(item.cFileName,L"..")==0)continue;
            WCHAR candidate[PATH_CAP];
            _snwprintf_s(candidate,PATH_CAP,_TRUNCATE,
               L"local-output\\qa-video\\%ls\\confronto-stock-HD.mp4",item.cFileName);
            WCHAR absolute[PATH_CAP];file_at(absolute,PATH_CAP,candidate);
            if(exists(absolute) && CompareFileTime(&item.ftLastWriteTime,&newest)>0){
              wcscpy_s(folder,PATH_CAP,candidate); newest=item.ftLastWriteTime;
            }
          }while(FindNextFileW(found,&item));
          FindClose(found);
        }
        if(folder[0])open_document(folder);
        else show_error(L"Video QA",L"Nessun video disponibile. Registra prima una transizione.");
        break;
      }
      case ID_LOG:
        if (last_log[0] && exists(last_log)) {
            if ((INT_PTR)ShellExecuteW(main_window,L"open",last_log,NULL,root,SW_SHOWNORMAL)<=32)
                show_error(L"Log", L"Impossibile aprire il log.");
        } else show_error(L"Nessun log",L"Avvia prima una compilazione, verifica o sessione HD.");
        break;
    }
}
static void render_button(DRAWITEMSTRUCT *item) {
    HDC hdc=item->hDC;
    RECT r=item->rcItem;
    COLORREF fill=item->CtlID==ID_HD ? RGB(75,43,25) : PANEL;
    HBRUSH brush=CreateSolidBrush(fill);
    HPEN pen=CreatePen(PS_SOLID,1,item->CtlID==ID_HD?ACCENT:RGB(88,88,88));
    HGDIOBJ oldbrush=SelectObject(hdc,brush),oldpen=SelectObject(hdc,pen);
    RoundRect(hdc,r.left+1,r.top+1,r.right-1,r.bottom-1,12,12);
    SelectObject(hdc,oldbrush);SelectObject(hdc,oldpen);
    DeleteObject(brush);DeleteObject(pen);
    SetTextColor(hdc,FG);SetBkMode(hdc,TRANSPARENT);
    SelectObject(hdc,normal_font);
    DrawTextW(hdc, labels[item->CtlID-ID_HD],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if(item->itemState&ODS_FOCUS) DrawFocusRect(hdc,&r);
}
static LRESULT CALLBACK wndproc(HWND win,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
      case WM_CREATE: {
        background_brush=CreateSolidBrush(BG);
        title_font=CreateFontW(31,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
                     DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        normal_font=CreateFontW(18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,
                     DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        HWND title=CreateWindowW(L"STATIC",L"Pokémon Smeraldo HD",
                    WS_VISIBLE|WS_CHILD,24,16,720,42,win,NULL,NULL,NULL);
        SendMessageW(title,WM_SETFONT,(WPARAM)title_font,TRUE);
        HWND sub=CreateWindowW(L"STATIC",
          L"480x320  |  Fullscreen proporzionale  |  ROM originale intatta",
          WS_VISIBLE|WS_CHILD,26,65,750,29,win,NULL,NULL,NULL);
        SendMessageW(sub,WM_SETFONT,(WPARAM)normal_font,TRUE);
        for(int i=0;i<12;i++){
            int x=24+(i%2)*388, y=108+(i/2)*66;
            buttons[i]=CreateWindowW(L"BUTTON",labels[i],WS_CHILD|WS_VISIBLE|
                 WS_TABSTOP|BS_OWNERDRAW,x,y,370,53,win,(HMENU)(INT_PTR)(ID_HD+i),NULL,NULL);
            SendMessageW(buttons[i],WM_SETFONT,(WPARAM)normal_font,TRUE);
        }
        status_text=CreateWindowW(L"STATIC",
          L"Pronto. Gli slot HD hanno salvataggi persistenti; VRAM sperimentale non salva.",
          WS_VISIBLE|WS_CHILD|SS_LEFT,26,514,746,76,win,NULL,NULL,NULL);
        SendMessageW(status_text,WM_SETFONT,(WPARAM)normal_font,TRUE);
        return 0;
      }
      case WM_COMMAND:
        if(HIWORD(wp)==BN_CLICKED && LOWORD(wp)>=ID_HD && LOWORD(wp)<=ID_OPEN_VIDEO){
            handle_button(LOWORD(wp)); return 0;
        }break;
      case WM_DRAWITEM:
        if(wp>=ID_HD && wp<=ID_OPEN_VIDEO){render_button((DRAWITEMSTRUCT*)lp);return TRUE;}
        break;
      case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp,FG);
        SetBkMode((HDC)wp,TRANSPARENT);
        return (INT_PTR)background_brush;
      case WM_ERASEBKGND: {
        RECT r;GetClientRect(win,&r);FillRect((HDC)wp,&r,background_brush);return TRUE;
      }
      case WM_TIMER:
        if(wp==ID_TIMER && current_job){
            if(WaitForSingleObject(current_job,0)==WAIT_OBJECT_0){
                DWORD code=999;
                GetExitCodeProcess(current_job,&code);
                CloseHandle(current_job);current_job=NULL;
                WCHAR result[240];
                _snwprintf_s(result,_countof(result),_TRUNCATE,
                  L"%ls terminato: %ls (exit %lu). Premi 'Apri ultimo log' per i dettagli.",
                  job_name,code==0?L"PASS":L"ERRORE",code);
                set_status(result);
            }
        }
        if(wp==ID_TIMER && hd_game && !hd_running())
          set_status(L"Sessione HD terminata. Slot conservato; controlla il log per il risultato.");
        if(wp==ID_TIMER && !hd_game && !current_job)KillTimer(win,ID_TIMER);
        return 0;
      case WM_DESTROY:
        if(current_job)CloseHandle(current_job); // child continues, never force-kill.
        if(hd_game)CloseHandle(hd_game);
        if(title_font)DeleteObject(title_font);
        if(normal_font)DeleteObject(normal_font);
        if(background_brush)DeleteObject(background_brush);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(win,msg,wp,lp);
}
static bool setup_root(void) {
    DWORD n=GetModuleFileNameW(NULL,root,PATH_CAP);
    if(!n||n>=PATH_CAP)return false;
    WCHAR *slash=wcsrchr(root,L'\\');
    if(!slash)return false;
    *slash=0;
    return true;
}
static int selftest(void) {
    if(!prepare_logs()) return 3;
    WCHAR report[PATH_CAP];
    file_at(report,PATH_CAP,L"local-output\\launcher\\selftest.txt");
    FILE *out=_wfopen(report,L"w, ccs=UTF-8");
    if(!out)return 3;
    const WCHAR *files[] = {
       L"Pokemon - Versione Smeraldo.gba",
       L"local-build\\bin\\SmeraldoHD_World_HD.exe",
       L"mGBA_stock\\mGBA-0.10.5-win64\\mGBA.exe",
       L".venv\\Scripts\\python.exe",L"build-local-mgba.sh",
       L"research\\desktop_tasks.py",L"research\\qa_capture_video.py",
       L"local-build\\bin\\mgba_local_scout.exe"
    };
    int missing=0;
    fwprintf(out,L"Emerald HD launcher preflight (no game execution)\n");
    for(size_t i=0;i<_countof(files);i++){
        WCHAR path[PATH_CAP];file_at(path,PATH_CAP,files[i]);
        bool ok=exists(path);
        fwprintf(out,L"%ls %ls\n",ok?L"PASS":L"FAIL",files[i]);
        if(!ok)missing++;
    }
    fclose(out);
    return missing?2:0;
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR cmd,int show) {
    (void)previous;(void)cmd;
    if(!setup_root())return 3;
    if(wcsstr(GetCommandLineW(),L"--self-test"))return selftest();
    WNDCLASSEXW wc={0};
    wc.cbSize=sizeof(wc);wc.hInstance=instance;wc.lpfnWndProc=wndproc;
    wc.lpszClassName=L"EmeraldHDDesktopHub";
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassExW(&wc))return 2;
    main_window=CreateWindowExW(0,wc.lpszClassName,L"Emerald HD - Centro di controllo",
      WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
      CW_USEDEFAULT,CW_USEDEFAULT,820,650,NULL,NULL,instance,NULL);
    if(!main_window)return 2;
    ShowWindow(main_window,show);UpdateWindow(main_window);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    return (int)m.wParam;
}
