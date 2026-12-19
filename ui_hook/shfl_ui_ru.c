#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>

void InstallPortableSaves(HMODULE exe);

typedef struct {
    const wchar_t* jp;
    const wchar_t* ru;
} TransEntry;

static const TransEntry g_Translations[] = {
    // --- MENU 101 ---
    { L"システム(&M)", L"Система(&M)" },
    { L"設定(&C)", L"Настройки(&C)" },
    { L"終了(&E)", L"Выход(&E)" },

    // --- DIALOG 104 (Screen mode) ---
    { L"ﾌﾙｽｸﾘｰﾝﾓｰﾄﾞ", L"Полный экран" },
    { L"ｳｨﾝﾄﾞｳﾓｰﾄﾞ", L"Оконный режим" },
    { L"ｷｬﾝｾﾙ", L"Отмена" },

    // --- DIALOG 105 (Version / System info) ---
    { L"バージョン情報", L"О программе" },
    { L"システム情報", L"Сведения о системе" },
    { L"詳細な情報を取得する", L"Получить подробные сведения" },
    { L"クリップボードにコピー", L"Копировать в буфер" },
    { L"ファイルに保存", L"Сохранить в файл" },

    // --- DIALOG 107 / 108 / 109 (Confirm / Exit dialogs) ---
    { L"はい", L"Да" },
    { L"いいえ", L"Нет" },
    { L"今後、このメッセージを表示しない", L"Больше не показывать это сообщение" },

    // --- PropertySheet caption & reset button (.data) ---
    { L"入力・その他設定", L"Ввод и прочие настройки" },
    { L"デフォルト設定に戻す", L"По умолчанию" },

    // --- DIALOG 135 (Keyboard tab) ---
    { L"キーボード", L"Клавиатура" },
    { L"キーボード ショートカットキー設定", L"Горячие клавиши" },
    { L"決定", L"Ввод" },
    { L"キャンセル", L"Отмена" },
    { L"オートプレイ", L"Авточтение" },
    { L"セーブ", L"Сохранить" },
    { L"ロード", L"Загрузить" },
    { L"クイックセーブ", L"Б. сохр." },
    { L"クイックロード", L"Б. загр." },
    { L"ウィンドウを消去", L"Скрыть окно" },
    { L"システムメニュー", L"Сист. меню" },
    { L"環境設定", L"Настройки" },
    { L"テキスト履歴", L"История" },
    { L"次の選択肢までスキップ", L"К след. выбору" },
    { L"前の選択肢に戻る", L"К прошл. выбору" },
    { L"タイトルに戻る", L"В меню" },
    { L"※[Enter]、[Esc]、[F1]～[F5]、[Shift]、[Ctrl]、[Tab]、ｶｰｿﾙｷｰ、\n　 [Alt]等のシステム側で予約されているキーは設定出来ません。",
      L"※ Системные клавиши ([Enter], [Esc], [F1]-[F5], [Shift], [Ctrl], [Tab],\n   стрелки, [Alt] и др.) назначить нельзя." },
    { L"※[Enter]、[Esc]、[F1]～[F5]、[Shift]、[Ctrl]、[Tab]、ｶｰｿﾙｷｰ、\r\n　 [Alt]等のシステム側で予約されているキーは設定出来ません。",
      L"※ Системные клавиши ([Enter], [Esc], [F1]-[F5], [Shift], [Ctrl], [Tab],\r\n   стрелки, [Alt] и др.) назначить нельзя." },
    { L"強制早送りキー設定", L"Клавиша принудительного пропуска" },
    { L"未読テキストは早送りしない", L"Не пропускать непрочитанное" },
    { L"クイックセーブ・ロード", L"Быстрое сохранение и загрузка" },
    { L"F1～F5           … スロット1～5 からクイックロード",
      L"F1-F5           ... Быстрая загрузка (слоты 1-5)" },
    { L"＋F1～F5 … スロット1～5 にクイックセーブ",
      L"+ F1-F5 ... Быстрое сохранение (слоты 1-5)" },
    { L"Shift ＋F1～F5 … スロット1～5 にクイックセーブ",
      L"Shift + F1-F5 ... Быстрое сохранение (слоты 1-5)" },
    { L"Ctrl  ＋F1～F5 … スロット1～5 にクイックセーブ",
      L"Ctrl + F1-F5 ... Быстрое сохранение (слоты 1-5)" },
    { L"※スロット6～10 は、キーボードショートカットキー押下時、または、\n 　クイックセーブ（ロード）ボタン押下時に、順番に使用されます。",
      L"※ Слоты 6-10 используются по очереди при нажатии горячей\n   клавиши или кнопки быстрого сохранения (загрузки)." },
    { L"※スロット6～10 は、キーボードショートカットキー押下時、または、\r\n 　クイックセーブ（ロード）ボタン押下時に、順番に使用されます。",
      L"※ Слоты 6-10 используются по очереди при нажатии горячей\r\n   клавиши или кнопки быстрого сохранения (загрузки)." },

    // --- DIALOG 136 (Mouse / Joystick tab) ---
    { L"マウス・ジョイスティック", L"Мышь / геймпад" },
    { L"ジョイスティックを使用する", L"Использовать геймпад" },
    { L"※[Delete]キーを押下すると、未割り当て状態に設定できます。",
      L"※ Нажмите [Delete], чтобы очистить назначение." },
    { L"マウスボタン設定", L"Кнопки мыши" },
    { L"＜右ボタン＞", L"<Правая>" },
    { L"＜ホイールボタン＞", L"<Колёсико>" },
    { L"右クリックでオートプレイを解除する", L"Снимать авточтение правым кликом" },
    { L"マウスホイール設定", L"Колёсико мыши" },
    { L"＜ホイール↑＞", L"<Колесо ↑>" },
    { L"テキスト履歴表示", L"История текста" },
    { L"テキスト巻き戻し", L"Назад по тексту" },
    { L"ホイール↓で次ページを表示（テキストを読み進める）",
      L"Колёсико ↓ — переход к следующей реплике" },
    { L"で次ページを表示（テキストを読み進める）", L"— переход к следующей реплике" },
    { L"割り当て無し", L"Не назначено" },

    // --- DIALOG 137 (Other tab) ---
    { L"その他", L"Прочее" },
    { L"「その他」設定", L"Прочие настройки" },
    { L"セーブ時に現在のテキストをコメントとして設定する",
      L"Сохранять текст как заметку к сохранению" },
    { L"テキスト履歴フォントにアンチエイリアスをかける",
      L"Сглаживание шрифта в истории текста" },
    { L"画面下にマウスカーソル移動でフレームを消去する",
      L"Скрывать рамку при наведении курсора вниз" },
    { L"終了時にウィンドウの位置を保存する",
      L"Запоминать положение окна при выходе" },
    { L"Webページ表示時に確認ダイアログを表示する",
      L"Подтверждать переход на веб-сайт" },
    { L"ムービーを再生する", L"Играть видео" },
    { L"DirectShowウィンドウを使用する", L"Окно DirectShow" },
    { L"音量 Ｍｉｎ", L"Мин." },
    { L"Ｍａｘ", L"Макс" },
    { L"ポップアップヒントを表示する", L"Всплывающие подсказки" },
    { L"ポップアップヒントが表示されるまでの待ち時間",
      L"Задержка показа подсказок" },
    { L"ミリ秒", L"мс" },
    { L"テキスト履歴 保存ページ数", L"Страниц в истории текста" },
    { L"ページ", L"стр." },
    { L"※保存ページ数を変更すると現在のテキスト履歴は廃棄されます。",
      L"※ Изменение числа страниц очистит историю." },
    { L"テキスト履歴データのセーブ・ロードを行う",
      L"Сохранять историю текста" },

    // --- MessageBox / dynamic alerts ---
    { L"現在の状態で画面モード変更は行えません。\r\n行える状態になってから再度、実行して下さい。",
      L"Невозможно сменить режим экрана в текущем состоянии.\r\nПовторите попытку позже." },
    { L"クリップボードにシステム情報をコピーしました。",
      L"Сведения о системе скопированы в буфер обмена." },
    { L"システム情報ファイルの作成に失敗しました。",
      L"Не удалось создать файл сведений о системе." },
    { L"システム情報をファイルに保存しました。",
      L"Сведения о системе сохранены в файл." },
    { L"「Navel」のWebページを表示します。\nよろしいですか？",
      L"Открыть веб-сайт Navel?\nВы уверены?" },
    { L"エラー", L"Ошибка" },
};

static const int g_TransCount = (int)(sizeof(g_Translations) / sizeof(g_Translations[0]));

static BOOL TranslateWideString(const wchar_t* src, wchar_t* dst, int dstCap) {
    if (!src || !src[0]) return FALSE;

    // 1. Exact table match
    for (int i = 0; i < g_TransCount; ++i) {
        if (wcscmp(src, g_Translations[i].jp) == 0) {
            wcsncpy(dst, g_Translations[i].ru, dstCap - 1);
            dst[dstCap - 1] = L'\0';
            return TRUE;
        }
    }

    // 2. Pattern: 『...』\nを終了しますか？ (or \r\n)
    const wchar_t* exitEnd = wcsstr(src, L"を終了しますか？");
    if (exitEnd) {
        const wchar_t* openQ = wcschr(src, L'『');
        const wchar_t* closeQ = openQ ? wcschr(openQ + 1, L'』') : NULL;
        if (openQ && closeQ && closeQ > openQ + 1) {
            wchar_t title[256];
            int len = (int)(closeQ - (openQ + 1));
            if (len > 255) len = 255;
            wcsncpy(title, openQ + 1, len);
            title[len] = L'\0';
            _snwprintf(dst, dstCap - 1, L"Выйти из\n«%ls»?", title);
            dst[dstCap - 1] = L'\0';
            return TRUE;
        }
        wcsncpy(dst, L"Выйти из игры?", dstCap - 1);
        dst[dstCap - 1] = L'\0';
        return TRUE;
    }

    // 3. Pattern: ボタン%d
    if (wcsncmp(src, L"ボタン", 3) == 0 && src[3] >= L'0' && src[3] <= L'9') {
        _snwprintf(dst, dstCap - 1, L"Кнопка %ls", src + 3);
        dst[dstCap - 1] = L'\0';
        return TRUE;
    }

    // 4. Pattern: -画面設定- %s
    if (wcsncmp(src, L"-画面設定- ", 7) == 0) {
        _snwprintf(dst, dstCap - 1, L"-Настройки экрана- %ls", src + 7);
        dst[dstCap - 1] = L'\0';
        return TRUE;
    }

    // 5. Pattern: Shift/Ctrl ＋F1～F5 … スロット1～5 にクイックセーブ
    const wchar_t* qsPart = wcsstr(src, L"＋F1～F5");
    if (qsPart && wcsstr(src, L"クイックセーブ")) {
        wchar_t prefix[32];
        int plen = (int)(qsPart - src);
        if (plen > 31) plen = 31;
        wcsncpy(prefix, src, plen);
        prefix[plen] = L'\0';
        // trim trailing spaces
        while (plen > 0 && (prefix[plen - 1] == L' ' || prefix[plen - 1] == L'　')) {
            prefix[--plen] = L'\0';
        }
        if (plen > 0) {
            _snwprintf(dst, dstCap - 1, L"%ls + F1-F5 ... Быстр. сохр. (слоты 1-5)", prefix);
        } else {
            wcsncpy(dst, L"+ F1-F5 ... Быстр. сохр. (слоты 1-5)", dstCap - 1);
        }
        dst[dstCap - 1] = L'\0';
        return TRUE;
    }

    return FALSE;
}

static BOOL Cp932ToTranslatedW(const char* srcA, wchar_t* dstW, int dstCap) {
    if (!srcA || !srcA[0]) return FALSE;
    wchar_t wbuf[1024];
    int n = MultiByteToWideChar(932, 0, srcA, -1, wbuf, 1024);
    if (n <= 0) return FALSE;
    return TranslateWideString(wbuf, dstW, dstCap);
}

static void TranslateWindowText(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd)) return;
    wchar_t cur[1024];
    int len = GetWindowTextW(hWnd, cur, 1024);
    if (len <= 0) return;
    wchar_t tr[1024];
    if (TranslateWideString(cur, tr, 1024)) {
        SetWindowTextW(hWnd, tr);
    }
}

static void TranslateTabControl(HWND hTab) {
    if (!hTab || !IsWindow(hTab)) return;
    int count = (int)SendMessageW(hTab, TCM_GETITEMCOUNT, 0, 0);
    for (int i = 0; i < count; ++i) {
        wchar_t text[256] = {0};
        TCITEMW tci;
        ZeroMemory(&tci, sizeof(tci));
        tci.mask = TCIF_TEXT;
        tci.pszText = text;
        tci.cchTextMax = 256;
        if (SendMessageW(hTab, TCM_GETITEMW, (WPARAM)i, (LPARAM)&tci)) {
            wchar_t tr[256];
            if (TranslateWideString(text, tr, 256)) {
                tci.pszText = tr;
                SendMessageW(hTab, TCM_SETITEMW, (WPARAM)i, (LPARAM)&tci);
            }
        }
    }
}

static void TranslateComboBox(HWND hCb) {
    int count = (int)SendMessageW(hCb, CB_GETCOUNT, 0, 0);
    if (count <= 0) return;
    int sel = (int)SendMessageW(hCb, CB_GETCURSEL, 0, 0);
    BOOL anyChanged = FALSE;
    for (int i = 0; i < count; ++i) {
        wchar_t text[256] = {0};
        if (SendMessageW(hCb, CB_GETLBTEXTLEN, (WPARAM)i, 0) < 255) {
            SendMessageW(hCb, CB_GETLBTEXT, (WPARAM)i, (LPARAM)text);
            wchar_t tr[256];
            if (TranslateWideString(text, tr, 256)) {
                LRESULT itemData = SendMessageW(hCb, CB_GETITEMDATA, (WPARAM)i, 0);
                SendMessageW(hCb, CB_DELETESTRING, (WPARAM)i, 0);
                SendMessageW(hCb, CB_INSERTSTRING, (WPARAM)i, (LPARAM)tr);
                SendMessageW(hCb, CB_SETITEMDATA, (WPARAM)i, itemData);
                anyChanged = TRUE;
            }
        }
    }
    if (anyChanged && sel != CB_ERR) {
        SendMessageW(hCb, CB_SETCURSEL, (WPARAM)sel, 0);
    }
}

static HFONT GetSafeUiFont(HWND hWnd) {
    // Use stock DEFAULT_GUI_FONT (kernel-owned, never overridden by UIF's CreateFont hook,
    // has both real Latin and real Cyrillic glyphs!)
    // If inside a PropertySheet, prefer the tab control's native Segoe UI font if available.
    HWND hParent = GetParent(hWnd);
    if (hParent) {
        HWND hGrand = GetParent(hParent);
        HWND hSheet = (hGrand && hGrand != GetDesktopWindow()) ? hGrand : hParent;
        HWND hTab = FindWindowExW(hSheet, NULL, L"SysTabControl32", NULL);
        if (hTab) {
            HFONT hTabFont = (HFONT)SendMessageW(hTab, WM_GETFONT, 0, 0);
            if (hTabFont) return hTabFont;
        }
    }
    return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}

static BOOL CALLBACK EnumChildTranslateProc(HWND hChild, LPARAM lParam) {
    (void)lParam;
    wchar_t cls[64] = {0};
    GetClassNameW(hChild, cls, 64);
    // Do not override font on SysTabControl32 itself (it already has native Segoe UI)
    if (_wcsicmp(cls, L"SysTabControl32") != 0) {
        HFONT hFont = GetSafeUiFont(hChild);
        if (hFont) {
            SendMessageW(hChild, WM_SETFONT, (WPARAM)hFont, TRUE);
        }
    }
    TranslateWindowText(hChild);
    if (_wcsicmp(cls, L"SysTabControl32") == 0) {
        TranslateTabControl(hChild);
    } else if (_wcsicmp(cls, L"ComboBox") == 0) {
        TranslateComboBox(hChild);
    }
    return TRUE;
}

static void TranslateDialogTree(HWND hDlg) {
    if (!hDlg || !IsWindow(hDlg)) return;
    TranslateWindowText(hDlg);
    EnumChildWindows(hDlg, EnumChildTranslateProc, 0);
    HWND hParent = GetParent(hDlg);
    if (hParent && hParent != GetDesktopWindow()) {
        wchar_t pcls[64] = {0};
        GetClassNameW(hParent, pcls, 64);
        if (_wcsicmp(pcls, L"#32770") == 0) {
            TranslateWindowText(hParent);
            EnumChildWindows(hParent, EnumChildTranslateProc, 0);
        }
    }
}

static BOOL TranslateMenuRecursive(HMENU hMenu) {
    if (!hMenu || !IsMenu(hMenu)) return FALSE;
    BOOL changed = FALSE;
    int count = GetMenuItemCount(hMenu);
    for (int i = 0; i < count; ++i) {
        wchar_t text[256] = {0};
        if (GetMenuStringW(hMenu, (UINT)i, text, 256, MF_BYPOSITION) > 0) {
            wchar_t tr[256];
            if (TranslateWideString(text, tr, 256)) {
                MENUITEMINFOW mii;
                ZeroMemory(&mii, sizeof(mii));
                mii.cbSize = sizeof(mii);
                mii.fMask = MIIM_STRING;
                mii.dwTypeData = tr;
                if (SetMenuItemInfoW(hMenu, (UINT)i, TRUE, &mii)) {
                    changed = TRUE;
                }
            }
        }
        HMENU hSub = GetSubMenu(hMenu, i);
        if (hSub) {
            if (TranslateMenuRecursive(hSub)) changed = TRUE;
        }
    }
    return changed;
}

// --- IAT hooks ---
typedef BOOL (WINAPI *PFN_SetWindowTextA)(HWND, LPCSTR);
typedef BOOL (WINAPI *PFN_SetDlgItemTextA)(HWND, int, LPCSTR);
typedef LRESULT (WINAPI *PFN_SendMessageA)(HWND, UINT, WPARAM, LPARAM);
typedef int (WINAPI *PFN_MessageBoxA)(HWND, LPCSTR, LPCSTR, UINT);
typedef HMENU (WINAPI *PFN_LoadMenuA)(HINSTANCE, LPCSTR);

static PFN_SetWindowTextA Real_SetWindowTextA = NULL;
static PFN_SetDlgItemTextA Real_SetDlgItemTextA = NULL;
static PFN_SendMessageA Real_SendMessageA = NULL;
static PFN_MessageBoxA Real_MessageBoxA = NULL;
static PFN_LoadMenuA Real_LoadMenuA = NULL;

static BOOL WINAPI Hook_SetWindowTextA(HWND hWnd, LPCSTR lpString) {
    wchar_t tr[1024];
    if (Cp932ToTranslatedW(lpString, tr, 1024)) {
        return SetWindowTextW(hWnd, tr);
    }
    return Real_SetWindowTextA ? Real_SetWindowTextA(hWnd, lpString) : SetWindowTextA(hWnd, lpString);
}

static BOOL WINAPI Hook_SetDlgItemTextA(HWND hDlg, int nIDDlgItem, LPCSTR lpString) {
    wchar_t tr[1024];
    if (Cp932ToTranslatedW(lpString, tr, 1024)) {
        return SetDlgItemTextW(hDlg, nIDDlgItem, tr);
    }
    return Real_SetDlgItemTextA ? Real_SetDlgItemTextA(hDlg, nIDDlgItem, lpString) : SetDlgItemTextA(hDlg, nIDDlgItem, lpString);
}

static LRESULT WINAPI Hook_SendMessageA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) {
    if ((Msg == CB_ADDSTRING || Msg == CB_INSERTSTRING || Msg == LB_ADDSTRING || Msg == WM_SETTEXT) && lParam) {
        wchar_t tr[1024];
        if (Cp932ToTranslatedW((LPCSTR)lParam, tr, 1024)) {
            return SendMessageW(hWnd, Msg, wParam, (LPARAM)tr);
        }
    }
    return Real_SendMessageA ? Real_SendMessageA(hWnd, Msg, wParam, lParam) : SendMessageA(hWnd, Msg, wParam, lParam);
}

static int WINAPI Hook_MessageBoxA(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType) {
    wchar_t trText[1024], trCap[256];
    BOOL hasT = Cp932ToTranslatedW(lpText, trText, 1024);
    BOOL hasC = Cp932ToTranslatedW(lpCaption, trCap, 256);
    if (hasT || hasC) {
        if (!hasT) {
            if (lpText) MultiByteToWideChar(932, 0, lpText, -1, trText, 1024);
            else trText[0] = L'\0';
        }
        if (!hasC) {
            if (lpCaption) MultiByteToWideChar(932, 0, lpCaption, -1, trCap, 256);
            else trCap[0] = L'\0';
        }
        return MessageBoxW(hWnd, lpText ? trText : NULL, lpCaption ? trCap : NULL, uType);
    }
    return Real_MessageBoxA ? Real_MessageBoxA(hWnd, lpText, lpCaption, uType) : MessageBoxA(hWnd, lpText, lpCaption, uType);
}

static HMENU WINAPI Hook_LoadMenuA(HINSTANCE hInstance, LPCSTR lpMenuName) {
    HMENU hMenu = Real_LoadMenuA ? Real_LoadMenuA(hInstance, lpMenuName) : LoadMenuA(hInstance, lpMenuName);
    if (hMenu) {
        TranslateMenuRecursive(hMenu);
    }
    return hMenu;
}

static void* HookIAT(HMODULE hMod, const char* targetDll, const char* funcName, void* newFunc) {
    if (!hMod) return NULL;
    BYTE* pBase = (BYTE*)hMod;
    IMAGE_DOS_HEADER* pDos = (IMAGE_DOS_HEADER*)pBase;
    if (pDos->e_magic != IMAGE_DOS_SIGNATURE) return NULL;
    IMAGE_NT_HEADERS* pNt = (IMAGE_NT_HEADERS*)(pBase + pDos->e_lfanew);
    if (pNt->Signature != IMAGE_NT_SIGNATURE) return NULL;

    IMAGE_DATA_DIRECTORY* pDataDir = &pNt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!pDataDir->VirtualAddress || !pDataDir->Size) return NULL;

    IMAGE_IMPORT_DESCRIPTOR* pImport = (IMAGE_IMPORT_DESCRIPTOR*)(pBase + pDataDir->VirtualAddress);
    for (; pImport->Name; pImport++) {
        char* modName = (char*)(pBase + pImport->Name);
        if (_stricmp(modName, targetDll) == 0) {
            IMAGE_THUNK_DATA* pThunk = (IMAGE_THUNK_DATA*)(pBase + pImport->FirstThunk);
            IMAGE_THUNK_DATA* pOrigThunk = pImport->OriginalFirstThunk ?
                (IMAGE_THUNK_DATA*)(pBase + pImport->OriginalFirstThunk) : pThunk;
            for (; pOrigThunk->u1.AddressOfData; pOrigThunk++, pThunk++) {
                if (!(pOrigThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG)) {
                    IMAGE_IMPORT_BY_NAME* pName = (IMAGE_IMPORT_BY_NAME*)(pBase + pOrigThunk->u1.AddressOfData);
                    if (strcmp((char*)pName->Name, funcName) == 0) {
                        void* prev = (void*)pThunk->u1.Function;
                        if (prev == newFunc) return prev;
                        DWORD oldProtect;
                        if (!VirtualProtect(&pThunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProtect)) return NULL;
                        InterlockedExchange((volatile LONG*)&pThunk->u1.Function, (LONG)newFunc);
                        VirtualProtect(&pThunk->u1.Function, sizeof(void*), oldProtect, &oldProtect);
                        return prev;
                    }
                }
            }
        }
    }
    return NULL;
}

// --- Thread window hook (catches all dialogs & menus automatically) ---
static HHOOK g_hCallWndHook = NULL;

static LRESULT CALLBACK CallWndProcHook(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && lParam) {
        const CWPSTRUCT* cwp = (const CWPSTRUCT*)lParam;
        if (cwp->message == WM_INITDIALOG || cwp->message == WM_SHOWWINDOW) {
            wchar_t cls[64] = {0};
            GetClassNameW(cwp->hwnd, cls, 64);
            if (_wcsicmp(cls, L"#32770") == 0) {
                TranslateDialogTree(cwp->hwnd);
            }
        } else if (cwp->message == WM_INITMENU || cwp->message == WM_INITMENUPOPUP) {
            TranslateMenuRecursive((HMENU)cwp->wParam);
        } else if (cwp->message == WM_ACTIVATE && LOWORD(cwp->wParam) != WA_INACTIVE) {
            HMENU hMenu = GetMenu(cwp->hwnd);
            if (hMenu && TranslateMenuRecursive(hMenu)) {
                DrawMenuBar(cwp->hwnd);
            }
        }
    }
    return CallNextHookEx(g_hCallWndHook, nCode, wParam, lParam);
}

static void InstallHooks(void) {
    HMODULE hExe = GetModuleHandleW(NULL);
    if (hExe) {
        InstallPortableSaves(hExe);
        Real_SetWindowTextA  = (PFN_SetWindowTextA)HookIAT(hExe, "USER32.dll", "SetWindowTextA", (void*)Hook_SetWindowTextA);
        Real_SetDlgItemTextA = (PFN_SetDlgItemTextA)HookIAT(hExe, "USER32.dll", "SetDlgItemTextA", (void*)Hook_SetDlgItemTextA);
        Real_SendMessageA    = (PFN_SendMessageA)HookIAT(hExe, "USER32.dll", "SendMessageA", (void*)Hook_SendMessageA);
        Real_MessageBoxA     = (PFN_MessageBoxA)HookIAT(hExe, "USER32.dll", "MessageBoxA", (void*)Hook_MessageBoxA);
        Real_LoadMenuA       = (PFN_LoadMenuA)HookIAT(hExe, "USER32.dll", "LoadMenuA", (void*)Hook_LoadMenuA);
    }
    if (!g_hCallWndHook) {
        g_hCallWndHook = SetWindowsHookExW(WH_CALLWNDPROC, CallWndProcHook, NULL, GetCurrentThreadId());
    }
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    (void)hinstDLL;
    (void)lpvReserved;
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        InstallHooks();
    } else if (fdwReason == DLL_PROCESS_DETACH) {
        if (g_hCallWndHook) {
            UnhookWindowsHookEx(g_hCallWndHook);
            g_hCallWndHook = NULL;
        }
    }
    return TRUE;
}
