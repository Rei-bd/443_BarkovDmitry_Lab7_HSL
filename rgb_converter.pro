QT       += core gui widgets

CONFIG   += c++17
TARGET    = rgb_converter
TEMPLATE  = app

SOURCES  += main.cpp \
            mainwindow.cpp \
            colormath.cpp

HEADERS  += mainwindow.h

# Suppress deprecation warnings from Qt itself
DEFINES  += QT_DEPRECATED_WARNINGS
