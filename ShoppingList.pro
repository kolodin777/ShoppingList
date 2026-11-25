QT       += core gui widgets
CONFIG   += c++17 console
CONFIG   -= app_bundle
TARGET   = ShoppingList
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    shoppingmodel.cpp \
    formwindow.cpp

HEADERS += \
    mainwindow.h \
    shoppingmodel.h \
    formwindow.h