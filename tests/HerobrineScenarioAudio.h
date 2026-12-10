#pragma once
// Interactive test only. Do not alter the production victory theme or
// the machine's audio settings in unattended CTest runs.
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#endif

namespace dsp {
class HerobrineScenarioAudio {
#ifdef Q_OS_WIN
    bool opened=false;
    static bool setSystemVolume() {
        const HRESULT initialized=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        IMMDeviceEnumerator *enumerator=nullptr;
        bool ok=false;
        if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,
                                      IID_PPV_ARGS(&enumerator)))) {
            IMMDevice *device=nullptr;
            if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender,eMultimedia,&device))) {
                IAudioEndpointVolume *volume=nullptr;
                if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,
                                              reinterpret_cast<void **>(&volume)))) {
                    // Set the level before unmuting, avoiding a momentary
                    // burst at the previous system volume.
                    ok=SUCCEEDED(volume->SetMasterVolumeLevelScalar(.5f,nullptr)) &&
                       SUCCEEDED(volume->SetMute(FALSE,nullptr));
                    volume->Release();
                }
                device->Release();
            }
            enumerator->Release();
        }
        if (SUCCEEDED(initialized)) CoUninitialize();
        return ok;
    }
#else
    QProcess player;
    static bool command(const QString &program,const QStringList &args) {
        if (program.isEmpty()) return false;
        QProcess process;
        process.start(program,args);
        if (!process.waitForStarted(1500)) return false;
        if (!process.waitForFinished(2000)) {
            process.kill();
            process.waitForFinished(1000);
            return false;
        }
        return process.exitStatus()==QProcess::NormalExit && process.exitCode()==0;
    }
    static bool setSystemVolume() {
        const auto wpctl=QStandardPaths::findExecutable("wpctl");
        if (command(wpctl,{"set-volume","@DEFAULT_AUDIO_SINK@","0.5"}) &&
            command(wpctl,{"set-mute","@DEFAULT_AUDIO_SINK@","0"}))
            return true;
        const auto pactl=QStandardPaths::findExecutable("pactl");
        if (command(pactl,{"set-sink-volume","@DEFAULT_SINK@","50%"}) &&
            command(pactl,{"set-sink-mute","@DEFAULT_SINK@","0"}))
            return true;
        const auto amixer=QStandardPaths::findExecutable("amixer");
        return command(amixer,{"-q","sset","Master","50%"}) &&
               command(amixer,{"-q","sset","Master","unmute"});
    }
#endif
public:
    static bool resourceAvailable() {
        QFile resource(":/vfx/audio/herobrine.mp3");
        return resource.open(QIODevice::ReadOnly) && resource.size()>0;
    }
    bool start(const QString &directory) {
        QFile resource(":/vfx/audio/herobrine.mp3");
        if (!resource.open(QIODevice::ReadOnly)) {
            qWarning()<<"Herobrine scenario audio: embedded theme unavailable";
            return false;
        }
        const auto path=QDir(directory).filePath("herobrine-battle-preview.mp3");
        const auto bytes=resource.readAll();
        QSaveFile output(path);
        if (bytes.isEmpty() || !output.open(QIODevice::WriteOnly) ||
            output.write(bytes)!=bytes.size() || !output.commit()) {
            qWarning()<<"Herobrine scenario audio: cannot extract theme";
            return false;
        }
#ifndef Q_OS_WIN
        const auto ffplay=QStandardPaths::findExecutable("ffplay");
        const auto mpv=QStandardPaths::findExecutable("mpv");
        if (ffplay.isEmpty() && mpv.isEmpty()) {
            qWarning()<<"Herobrine scenario audio: ffplay or mpv required";
            return false;
        }
#endif
        if (!setSystemVolume()) {
            qWarning()<<"Herobrine scenario audio: cannot set system output to 50% and unmute";
            return false;
        }
        qInfo()<<"Herobrine scenario audio: system output 50%, unmuted";
#ifdef Q_OS_WIN
        const auto open=QStringLiteral("open \"%1\" type mpegvideo alias dspHerobrinePreview")
            .arg(QDir::toNativeSeparators(path));
        if (mciSendStringW(reinterpret_cast<LPCWSTR>(open.utf16()),nullptr,0,nullptr)) {
            qWarning()<<"Herobrine scenario audio: MCI open failed";
            return false;
        }
        opened=true;
        if (mciSendStringW(L"play dspHerobrinePreview repeat",nullptr,0,nullptr)) {
            // Some MPEG drivers do not support repeat; still play the song.
            if (mciSendStringW(L"play dspHerobrinePreview",nullptr,0,nullptr)) {
                stop();
                qWarning()<<"Herobrine scenario audio: MCI play failed";
                return false;
            }
        }
#else
        player.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        if (!ffplay.isEmpty()) {
            player.start(ffplay,{"-nodisp","-autoexit","-loglevel","error","-loop","0",path});
            if (!player.waitForStarted(2000)) {
                if (mpv.isEmpty()) {
                    qWarning()<<"Herobrine scenario audio: ffplay failed to start";
                    return false;
                }
                player.start(mpv,{"--no-config","--no-video","--really-quiet","--loop-file=inf",path});
                if (!player.waitForStarted(2000)) {
                    qWarning()<<"Herobrine scenario audio: mpv failed to start";
                    return false;
                }
            }
        } else {
            player.start(mpv,{"--no-config","--no-video","--really-quiet","--loop-file=inf",path});
            if (!player.waitForStarted(2000)) {
                qWarning()<<"Herobrine scenario audio: mpv failed to start";
                return false;
            }
        }
#endif
        qInfo()<<"Herobrine scenario audio: theme started";
        return true;
    }
    void stop() {
#ifdef Q_OS_WIN
        if (opened) {
            mciSendStringW(L"close dspHerobrinePreview",nullptr,0,nullptr);
            opened=false;
        }
#else
        if (player.state()!=QProcess::NotRunning) {
            player.terminate();
            if (!player.waitForFinished(500)) {
                player.kill();
                player.waitForFinished(1000);
            }
        }
#endif
    }
    ~HerobrineScenarioAudio() { stop(); }
};
} // namespace dsp
