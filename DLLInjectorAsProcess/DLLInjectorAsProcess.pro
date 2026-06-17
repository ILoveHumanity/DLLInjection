TEMPLATE = app
CONFIG += console c++17
CONFIG -= qt

TARGET = DLLInjectorAsProcess
DESTDIR = $$PWD/../bin

SOURCES += Source.cpp
LIBS += -lkernel32
