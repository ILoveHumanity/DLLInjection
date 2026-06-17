TEMPLATE = app
CONFIG += console c++17
CONFIG -= qt

TARGET = ProtectedTargetProcess
DESTDIR = $$PWD/../bin

SOURCES += Source.cpp

LIBS += -lkernel32 -luser32
