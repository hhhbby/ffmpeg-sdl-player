TEMPLATE = app
CONFIG += console
CONFIG -= app_bundle
CONFIG -= qt
CONFIG += c++14

SOURCES += \
    src/main.cpp \
    src/decoder/videodecoder.cpp \
    src/sdloutput/sdlvideooutput.cpp \
    src/decoder/audiodecoder.cpp \
    src/sdloutput/sdlaudiooutput.cpp \
    src/converter/audioconverter.cpp \
    src/demuxer/demuxer.cpp \
    src/decoder/videodecoder2.cpp \
    src/player/player2.cpp \
    src/decoder/audiodecoder2.cpp \
    src/queue/framequeue.cpp \
    src/queue/packetqueue.cpp

INCLUDEPATH += D:\hh-code\QtWorkSpace\ffmpeg-4.2.1-win32-dev\include  \
               D:\hh-code\QtWorkSpace\SDL2-2.0.10\include   \
               $$PWD\src

LIBS += D:\hh-code\QtWorkSpace\ffmpeg-4.2.1-win32-dev\lib\*.lib     \
        D:\hh-code\QtWorkSpace\SDL2-2.0.10\lib\x86\*.lib

HEADERS += \
    src/decoder/videodecoder.h \
    src/sdloutput/sdlvideooutput.h \
    src/decoder/audiodecoder.h \
    src/sdloutput/sdlaudiooutput.h \
    src/noncopyable.h \
    src/converter/audioconverter.h \
    src/demuxer/demuxer.h \
    src/decoder/videodecoder2.h \
    src/player/player2.h \
    src/decoder/audiodecoder2.h \
    src/queue/framequeue.h \
    src/queue/packetqueue.h
