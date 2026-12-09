QT += core gui widgets sql
CONFIG += c++11
TARGET = FigureEditor
TEMPLATE = app

SOURCES += main.cpp \
    database.cpp \
    shapeitem.cpp \
    figuredelegate.cpp \
    mainwindow.cpp

HEADERS += database.h \
    shapeitem.h \
    figuredelegate.h \
    mainwindow.h

# чтобы русские строки в исходниках корректно читались MSVC
msvc: QMAKE_CXXFLAGS += /utf-8
