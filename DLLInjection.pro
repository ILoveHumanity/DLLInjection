TEMPLATE = subdirs

SUBDIRS += \
    TargetProcess \
    VirusDLL \
    DllInjectorAsDll \
    DLLInjectorAsProcess \
    DLLLoader \
    ProtectedTargetProcess

# Порядок сборки (зависимости)
DllInjectorAsDll.depends = VirusDLL
DLLInjectorAsProcess.depends = VirusDLL
DLLLoader.depends = VirusDLL
