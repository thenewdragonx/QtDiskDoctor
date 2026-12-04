QT += widgets
CONFIG += c++20
TARGET = QtDiskDoctor
SOURCES += src/main.cpp
HEADERS += src/core.hpp src/native.hpp src/physical.hpp src/statistics.hpp
# Не включаем корень проекта: VERSION не должен затенять <version>.
CONFIG -= include_source_dir
INCLUDEPATH -= $$PWD
VERSION = 0.2.1
win32:RC_FILE = resources/app.rc
win32-g++:QMAKE_CXXFLAGS += -fstack-protector-strong
win32-g++:QMAKE_LFLAGS += -Wl,--dynamicbase,--nxcompat,--high-entropy-va
win32-msvc:QMAKE_CXXFLAGS += /GS /guard:cf
win32-msvc:QMAKE_LFLAGS += /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA
win32:RC_INCLUDEPATH += $$PWD/resources
