# DLLInjection
# Разработка средств защиты информации. Лабораторная работа №3
## 
> **Селезнев Илья Дмитриевич** группа 932223

## Постановка задачи
### Ознакомиться с механизмом инъекции на примере пользовательского проекта.
Проект: https://disk.yandex.ru/d/xgNGbBK37pmMgQ
Механизм: https://disk.yandex.ru/i/LhhjTMd3mLKS6w

### Реализовать защиту от инъекции.
( первый вариант UpdateProcThreadAttribute): https://disk.yandex.ru/i/oj5Lm1NgeCDiZQ

## Решение
### Принцип работы

![alt text](image.png)


### Структура проекта

```
DLLInjection/
├── DLLInjection.pro
├── bin/                    результаты сборки
├── TargetProcess/          целевой процесс
│   ├── TargetProcess.pro
│   └── Source.cpp
├── VirusDLL/               внедряемая DLL
│   ├── VirusDLL.pro
│   └── Source.cpp
├── DllInjectorAsDll/       инжектор в виде .dll (запускается через Rundll32)
│   ├── DllInjectorAsDll.pro
│   └── Source.cpp
├── DLLInjectorAsProcess/   инжектор в виде .exe
│   ├── DLLInjectorAsProcess.pro
│   └── Source.cpp
├── DLLLoader/              проверка VirusDLL
│   ├── DLLLoader.pro
│   └── Source.cpp
└── ProtectedTargetProcess/ целевой процесс с защитой от загрузки сторонних DLL (не подписанных Microsoft)
    ├── ProtectedTargetProcess.pro
    └── Source.cpp

```

## Как работает защита

Устанавливается политика митигации `PROCESS_CREATION_MITIGATION_POLICY_BLOCK_NON_MICROSOFT_BINARIES_ALWAYS_ON`. Windows будет отклонять любую попытку загрузить DLL, у которой нет действительной подписи Microsoft.
Поскольку `UpdateProcThreadAttribute` применяется только к создаваемому процессу — уже запущенный процесс таким способом защитить нельзя. Для обхода этого процесс пересоздает себя с необходимой политикой.

### Исключение

DLL с действительной подписью Microsoft (например `kernel32.dll`) загружаются без ограничений — политика их не затрагивает.



## Запуск

1. Проверить, что VirusDLL работает (Запустить DLLLoader)
```
<путь>/DLLLoader.exe
```
Появится MessageBox с заголовком `DLLLoader.exe`.

2. Запустить целевой процесс (для каждой инъекции)
```
<path>/TargetProcess.exe
```

3. Инъекция через .exe
```
<path>/DLLInjectorAsProcess.exe <process id>
```
Появится MessageBox с заголовком `TargetProcess.exe`.

4. Инъекция через Rundll32
```
Rundll32.exe <Dll file path> <Exported function> <process id>
```
Появится MessageBox с заголовком `TargetProcess.exe`.

5. Через браузер (только IE)

Поменять process id и Dll file path (до инжектора) в скрипте на актуальные, открыть `Prize.html` в Internet Explorer, нажать кнопку.
JavaScript через ActiveXObject() вызывает Rundll32.exe с инжектором и нужным process id. Работает только в Internet Explorer, больше не поддерживается в современных версиях браузеров.

6. Демонстрация защиты

Запустить защищённый целевой процесс:
```
<path>/ProtectedTargetProcess.exe
```

Провести попытка инжектирования

После должна выскочить ошибка WINDOWS о невозможности применения стороннего .dll

MessageBox не появится — DLL заблокирована до попадания в адресное пространство целевого процесса.