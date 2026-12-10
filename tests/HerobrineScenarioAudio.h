#pragma once
// Interactive test only. Do not alter the production victory theme or
// the machine's audio settings in unattended CTest runs.
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>
#include <QElapsedTimer>
#include <QList>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#endif

namespace dsp {
// Supervise a real child process instead of interpreting waitForStarted()
// as proof of playback. Also covers players which exit at end-of-file.
class ScenarioLoopPlayer {
public:
    struct Candidate { QString executable; QStringList args; };
private:
    QProcess process;
    QTimer watchdog;
    QElapsedTimer lifetime;
    QList<Candidate> candidates;
    int current=-1;
    int starts=0;
    bool requested=false;
    bool launch(int first) {
        for (int i=first;i<candidates.size();++i) {
            const auto &candidate=candidates[i];
            if (candidate.executable.isEmpty()) continue;
            process.setStandardInputFile(QProcess::nullDevice());
            process.setProcessChannelMode(QProcess::ForwardedChannels);
            qInfo()<<"Herobrine audio: launching"<<candidate.executable;
            process.start(candidate.executable,candidate.args);
            if (!process.waitForStarted(2000)) {
                qWarning()<<"Herobrine audio: start failed"<<process.errorString();
                if (process.state()!=QProcess::NotRunning) {
                    process.kill();
                    process.waitForFinished(1000);
                }
                continue;
            }
            // Catch unsupported options, missing decoder/audio device, etc.
            // A process which immediately exits is not a working player.
            if (process.waitForFinished(400) || process.state()!=QProcess::Running) {
                qWarning()<<"Herobrine audio: player exited during startup"
                          <<process.exitCode()<<process.errorString();
                continue;
            }
            current=i;
            ++starts;
            lifetime.restart();
            return true;
        }
        current=-1;
        return false;
    }
    void maintain() {
        if (!requested || process.state()!=QProcess::NotRunning) return;
        const bool eof=current>=0 && process.exitStatus()==QProcess::NormalExit &&
                       process.exitCode()==0 && lifetime.elapsed()>=800;
        if (eof) {
            qInfo()<<"Herobrine audio: restarting completed track";
            if (launch(current)) return;
        } else {
            qWarning()<<"Herobrine audio: unexpected player exit"<<process.exitCode();
            if (launch(current+1)) return;
        }
        // Do not enter an unlimited tight failure loop with broken players.
        requested=false;
        watchdog.stop();
        qCritical()<<"Herobrine audio: all players failed; playback unavailable";
    }
public:
    ScenarioLoopPlayer() {
        watchdog.setInterval(100);
        QObject::connect(&watchdog,&QTimer::timeout,&watchdog,[this]{maintain();});
    }
    bool start(const QList<Candidate> &options) {
        stop();
        candidates=options;
        starts=0;
        requested=true;
        if (!launch(0)) {
            requested=false;
            return false;
        }
        watchdog.start();
        return true;
    }
    bool running() const { return requested && process.state()==QProcess::Running; }
    bool failed() const { return !requested; }
    int successfulStarts() const { return starts; }
    void stop() {
        requested=false;
        watchdog.stop();
        if (process.state()!=QProcess::NotRunning) {
            process.terminate();
            if (!process.waitForFinished(500)) {
                process.kill();
                process.waitForFinished(1000);
            }
        }
    }
    ~ScenarioLoopPlayer() { stop(); }
};

class HerobrineScenarioAudio {
#ifdef Q_OS_WIN
    bool opened=false;
    QTimer watchdog;
    bool healthy=false;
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
    ScenarioLoopPlayer player;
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
        if (ffplay.isEmpty() && mpv.isEmpty() &&
            QStandardPaths::findExecutable("cvlc").isEmpty()) {
            qWarning()<<"Herobrine scenario audio: mpv, ffplay or cvlc required";
            return false;
        }
#endif
        const bool volumeAdjusted=setSystemVolume();
        if (!volumeAdjusted)
            qWarning()<<"Herobrine scenario audio: cannot set system output to 50% and unmute; using reduced player volume";
        else
            qInfo()<<"Herobrine scenario audio: system output 50%, unmuted";
#ifdef Q_OS_WIN
        const auto open=QStringLiteral("open \"%1\" type mpegvideo alias dspHerobrinePreview")
            .arg(QDir::toNativeSeparators(path));
        if (mciSendStringW(reinterpret_cast<LPCWSTR>(open.utf16()),nullptr,0,nullptr)) {
            qWarning()<<"Herobrine scenario audio: MCI open failed";
            return false;
        }
        opened=true;
        if (!volumeAdjusted)
            mciSendStringW(L"setaudio dspHerobrinePreview volume to 500",nullptr,0,nullptr);
        if (mciSendStringW(L"play dspHerobrinePreview repeat",nullptr,0,nullptr) &&
            mciSendStringW(L"play dspHerobrinePreview from 0",nullptr,0,nullptr)) {
            stop();
            qWarning()<<"Herobrine scenario audio: MCI play failed";
            return false;
        }
        healthy=true;
        // MPEG drivers may accept play but not repeat. Restart at EOF,
        // including when the user is choosing a move or a turn is paused.
        watchdog.setInterval(100);
        QObject::connect(&watchdog,&QTimer::timeout,&watchdog,[this] {
            wchar_t mode[32]{};
            if (mciSendStringW(L"status dspHerobrinePreview mode",mode,32,nullptr)) {
                healthy=false;
                watchdog.stop();
                qCritical()<<"Herobrine audio: cannot query MCI playback";
            } else if (QString::fromWCharArray(mode)=="stopped") {
                if (mciSendStringW(L"play dspHerobrinePreview from 0",nullptr,0,nullptr)) {
                    healthy=false;
                    watchdog.stop();
                    qCritical()<<"Herobrine audio: cannot restart MCI playback";
                }
            }
        });
        watchdog.start();
#else
        const QString level=volumeAdjusted?QStringLiteral("100"):QStringLiteral("50");
        // mpv has native audio-only looping. ffplay is the compatible
        // fallback; avoid -autoexit and check actual process survival.
        const QList<ScenarioLoopPlayer::Candidate> options{
            {mpv,{"--no-config","--no-video","--audio-display=no","--loop-file=inf",
                  "--volume="+level,path}},
            {ffplay,{"-nodisp","-loop","0","-loglevel","warning","-volume",level,"-i",path}},
            {QStandardPaths::findExecutable("cvlc"),
             {"--intf","dummy","--no-video","--loop",path}}
        };
        if (!player.start(options)) {
            qCritical()<<"Herobrine scenario audio: no working audio player";
            return false;
        }
#endif
        qInfo()<<"Herobrine scenario audio: theme started";
        return true;
    }
    bool failed() const {
#ifdef Q_OS_WIN
        return !healthy;
#else
        return player.failed();
#endif
    }
    void stop() {
#ifdef Q_OS_WIN
        healthy=false;
        watchdog.stop();
        if (opened) {
            mciSendStringW(L"close dspHerobrinePreview",nullptr,0,nullptr);
            opened=false;
        }
#else
        player.stop();
#endif
    }
    ~HerobrineScenarioAudio() { stop(); }
};
} // namespace dsp
