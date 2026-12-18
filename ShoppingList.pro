QT += core gui widgets sql network concurrent

CONFIG += c++17
TEMPLATE = app
TARGET = ShoppingList

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/api/rateclient.cpp \
    src/models/items.cpp \
    src/network/udpsync.cpp \
    src/storage/dbmanager.cpp \
    src/widgets/summary.cpp \
    src/windows/editor.cpp \
    src/windows/mainwindow.cpp

HEADERS += \
    src/api/rateclient.h \
    src/core/constants.h \
    src/models/items.h \
    src/network/udpsync.h \
    src/storage/dbmanager.h \
    src/widgets/summary.h \
    src/windows/editor.h \
    src/windows/mainwindow.h

RESOURCES += resources/resources.qrc
