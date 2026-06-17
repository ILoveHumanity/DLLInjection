#define _WIN32_WINNT 0x0A00
#include <Windows.h>
#include <stdio.h>

// Fallback для старых SDK (до Windows 10 1709)
#ifndef PROCESS_CREATION_MITIGATION_POLICY_BLOCK_NON_MICROSOFT_BINARIES_ALWAYS_ON
#define PROCESS_CREATION_MITIGATION_POLICY_BLOCK_NON_MICROSOFT_BINARIES_ALWAYS_ON (0x00000001ULL << 44)
#endif

BOOL CreateProcessWithBlockDllPolicy(IN LPSTR lpProcessPath, OUT DWORD* dwProcessId, OUT HANDLE* hProcess,
                                     OUT HANDLE* hThread)
{
    // STARTUPINFOEXA - расширенный STARTUPINFO полем lpAttributeList: список атрибутов с политикой митигации.
    STARTUPINFOEXA SiEx = {0};
    PROCESS_INFORMATION Pi = {0};

    /// Размер буфера для LPPROC_THREAD_ATTRIBUTE_LIST — заполняется первым
    /// вызовом InitializeProcThreadAttributeList.
    SIZE_T sAttrSize = NULL;

    if (lpProcessPath == NULL) return FALSE;

    // Очищаем структуры перед использованием во избежание мусорных данных.
    RtlSecureZeroMemory(&SiEx, sizeof(STARTUPINFOEXA));
    RtlSecureZeroMemory(&Pi, sizeof(PROCESS_INFORMATION));

    // Инициализируем структуры, необходимые для запуска процесса.
    // cb должен содержать размер структуры — обязательное требование WinAPI.
    SiEx.StartupInfo.cb = sizeof(STARTUPINFOEXA);

    // Устанавливаем флаг, что используется расширенный STARTUPINFOEXA, а не STARTUPINFO.
    SiEx.StartupInfo.dwFlags = EXTENDED_STARTUPINFO_PRESENT;


    // Готовим структуру LPPROC_THREAD_ATTRIBUTE_LIST.
    // Двойной вызов функции стандартен для Windows
    // первый вызов служит для получения нужного размера
    InitializeProcThreadAttributeList(NULL, 1, NULL, &sAttrSize);

    // Выделяем буфер нужного размера на куче с обнулением.
    LPPROC_THREAD_ATTRIBUTE_LIST pAttrBuf =
        (LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sAttrSize);

    // второй для инициализации элементов структуры в выделенном буфере.
    if (!InitializeProcThreadAttributeList(pAttrBuf, 1, NULL, &sAttrSize))
    {
        printf("[!] InitializeProcThreadAttributeList Failed With Error : %d\n", GetLastError());
        return FALSE;
    }

    // Операционная система проверяет подпись любого исполняемого файла или динамически подключаемой библиотеки (DLL), пытающейся отобразиться в памяти процесса.
    // Если файл не имеет цифровую подпись Microsoft, операционная система блокирует его загрузку.
    DWORD64 dwPolicy = PROCESS_CREATION_MITIGATION_POLICY_BLOCK_NON_MICROSOFT_BINARIES_ALWAYS_ON;

    // Записываем политику митигации в список атрибутов.
    // PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY — идентификатор атрибута политики безопасности.
    if (!UpdateProcThreadAttribute(pAttrBuf, NULL, PROC_THREAD_ATTRIBUTE_MITIGATION_POLICY, &dwPolicy, sizeof(DWORD64),
                                   NULL, NULL))
    {
        printf("[!] UpdateProcThreadAttribute Failed With Error : %d\n", GetLastError());
        return FALSE;
    }

    // Передаём заполненный список атрибутов в расширенную структуру запуска.
    SiEx.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)pAttrBuf;

    if (!CreateProcessA(NULL,           // имя исполняемого файла берётся из lpCommandLine
                        lpProcessPath,  // командная строка: путь + аргументы
                        NULL,           // атрибуты безопасности процесса — по умолчанию
                        NULL,           // атрибуты безопасности потока — по умолчанию
                        FALSE,          // дескрипторы не наследуются
                        EXTENDED_STARTUPINFO_PRESENT,   // EXTENDED_STARTUPINFO_PRESENT — читать lpAttributeList из STARTUPINFOEXA.
                        NULL,  // переменные среды наследуются от родителя
                        NULL,  // рабочий каталог наследуется от родителя
                        &SiEx.StartupInfo,
                        &Pi))
    {
        printf("[!] CreateProcessA Failed With Error : %d\n", GetLastError());
        return FALSE;
    }

    // Возвращаем идентификаторы созданного процесса вызывающей стороне.
    *dwProcessId = Pi.dwProcessId;
    *hProcess = Pi.hProcess;
    *hThread = Pi.hThread;

    // Освобождаем список атрибутов — он больше не нужен после CreateProcess.
    DeleteProcThreadAttributeList(pAttrBuf);
    HeapFree(GetProcessHeap(), 0, pAttrBuf);

    if (*dwProcessId != NULL && *hProcess != NULL && *hThread != NULL)
        return TRUE;
    else
        return FALSE;
}


// Если определено — процесс защищает сам себя через самоперезапуск.
// Иначе — запускает с защитой внешний процесс (RuntimeBroker.exe).
#define LOCAL_BLOCKDLLPOLICY

// Аргумент командной строки, служащий маркером защищённого запуска.
#define STOP_ARG "xakep"


int main(int argc, char* argv[])
{
    DWORD dwProcessId = NULL;
    HANDLE hProcess = NULL, hThread = NULL;

#ifdef LOCAL_BLOCKDLLPOLICY
    // Если есть STOP_ARG, то процесс может спокойно продолжать свое выполнение.
    if (argc == 2 && (strcmp(argv[1], STOP_ARG) == 0))
    {
        Sleep(1000);
        printf("[+] Process Is Now Protected With The Block Dll Policy\n");
        // Основная логика
        printf("PID: %lu\n", GetCurrentProcessId());
        int i = 0;
        while (TRUE)
        {
            printf("Processing - %d\n", i++);
            Sleep(1000);
        }
    } else // STOP_ARG отсутствует — текущий экземпляр запущен без защиты.
    {
        printf("[!] Local Process Is Not Protected With The Block Dll Policy\n");
        // Получаем абсолютный путь к собственному исполняемому файлу.
        CHAR pcFilename[MAX_PATH * 2];
        if (!GetModuleFileNameA(NULL, (LPSTR)&pcFilename, MAX_PATH * 2))
        {
            printf("[!] GetModuleFileNameA Failed With Error : %d\n", GetLastError());
            return -1;
        }

        // Формируем командную строку с флагом xakep. (путь xakep)
        DWORD dwBufferSize = (DWORD)(lstrlenA(pcFilename) + lstrlenA(STOP_ARG) + 0xFF); // Берем с запасом
        CHAR* pcBuffer = (CHAR*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, dwBufferSize);
        if (!pcBuffer) return -1;

        sprintf_s(pcBuffer, dwBufferSize, "%s %s", pcFilename, STOP_ARG);

        // Запускаем защищённую копию себя.
        if (!CreateProcessWithBlockDllPolicy(pcBuffer, &dwProcessId, &hProcess, &hThread))
        {
            HeapFree(GetProcessHeap(), 0, pcBuffer);
            return -1;
        }

        HeapFree(GetProcessHeap(), 0, pcBuffer);

        printf("[i] Protected Process Created With PID %d\n", dwProcessId);
    }
#endif

#ifndef LOCAL_BLOCKDLLPOLICY
    // Режим запуска внешнего процесса с защитой (LOCAL_BLOCKDLLPOLICY не определён).
    if (!CreateProcessWithBlockDllPolicy((LPSTR) "C:\\Windows\\System32\\RuntimeBroker.exe", &dwProcessId, &hProcess,
                                         &hThread))
    {
        return -1;
    }
    printf("[i] Process Created With Pid %d\n", dwProcessId);
#endif

    return 0;
}
