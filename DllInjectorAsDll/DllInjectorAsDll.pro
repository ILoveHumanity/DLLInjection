TEMPLATE = lib
CONFIG += shared c++17
CONFIG -= qt

TARGET = DllInjectorAsDll
DESTDIR = $$PWD/../bin

SOURCES += Source.cpp
LIBS += -lkernel32
