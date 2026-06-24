QT += core gui widgets
CONFIG += c++20
TARGET = PocExplorer
TEMPLATE = app

SOURCES += \
    main.cpp \
    PocGenerator.cpp \
    PocExplorer.cpp

HEADERS += \
    PocData.hpp \
    PocGenerator.hpp \
    PocExplorer.hpp

# Build artefact stays in the PoC folder
DESTDIR = .
OBJECTS_DIR = .obj
MOC_DIR     = .moc
