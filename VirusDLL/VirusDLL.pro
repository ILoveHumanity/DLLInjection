TEMPLATE = lib
CONFIG += shared c++17
CONFIG -= qt

TARGET = VirusDLL
DESTDIR = $$PWD/../bin

SOURCES += Source.cpp
LIBS += -lpsapi -luser32
