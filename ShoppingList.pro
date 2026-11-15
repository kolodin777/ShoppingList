QT       += core gui widgets
CONFIG   += c++17 console
CONFIG   -= app_bundle
TARGET   = ShoppingList
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    adaptivefield.cpp \
    formwindow.cpp

HEADERS += \
    mainwindow.h \
    widgets.h \
    adaptivefield.h \
    formwindow.h