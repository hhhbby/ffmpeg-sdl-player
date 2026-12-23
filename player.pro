TEMPLATE = app
CONFIG += console
CONFIG -= app_bundle
CONFIG -= qt
CONFIG += c++14

SOURCES += \
    main.cpp \
    videodecoder.cpp \
    sdlvideooutput.cpp \
    audiodecoder.cpp \
    sdlaudiooutput.cpp \
    audioconverter.cpp \
    demuxer.cpp \
    videodecoder2.cpp \
    player2.cpp \
    audiodecoder2.cpp \
    framequeue.cpp \
    packetqueue.cpp

INCLUDEPATH += D:\hh-code\QtWorkSpace\ffmpeg-4.2.1-win32-dev\include  \
               D:\hh-code\QtWorkSpace\SDL2-2.0.10\include
LIBS += D:\hh-code\QtWorkSpace\ffmpeg-4.2.1-win32-dev\lib\*.lib     \
        D:\hh-code\QtWorkSpace\SDL2-2.0.10\lib\x86\*.lib

HEADERS += \
    videodecoder.h \
    sdlvideooutput.h \
    audiodecoder.h \
    sdlaudiooutput.h \
    noncopyable.h \
    audioconverter.h \
    demuxer.h \
    videodecoder2.h \
    player2.h \
    audiodecoder2.h \
    framequeue.h \
    packetqueue.h
