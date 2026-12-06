#pragma once
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QProcess>
#include <QStandardPaths>
#include "Service.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#endif

inline void dsp::Service::playHerobrineTheme() {
    QFile resource(":/vfx/audio/herobrine.mp3");
    if (!resource.open(QIODevice::ReadOnly))
        return;
    const auto path = dataPath() + "/herobrine-theme.mp3";
    QSaveFile output(path);
    const QByteArray bytes = resource.readAll();
    if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit())
        return;
#ifdef Q_OS_WIN
    const HRESULT initialized = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IMMDeviceEnumerator *enumerator = nullptr;
    if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                   IID_PPV_ARGS(&enumerator)))) {
        IMMDevice *device = nullptr;
        if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eMultimedia, &device))) {
            IAudioEndpointVolume *volume = nullptr;
            if (SUCCEEDED(device->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr,
                                           reinterpret_cast<void **>(&volume)))) {
                float current = 0;
                if (SUCCEEDED(volume->GetMasterVolumeLevelScalar(&current)) && current < .5f)
                    volume->SetMasterVolumeLevelScalar(.5f, nullptr);
                volume->Release();
            }
            device->Release();
        }
        enumerator->Release();
    }
    if (SUCCEEDED(initialized))
        CoUninitialize();
    const auto command = QStringLiteral("open \"%1\" type mpegvideo alias dspHerobrine")
        .arg(QDir::toNativeSeparators(path));
    mciSendStringW(L"close dspHerobrine", nullptr, 0, nullptr);
    if (!mciSendStringW(reinterpret_cast<LPCWSTR>(command.utf16()), nullptr, 0, nullptr))
        mciSendStringW(L"play dspHerobrine", nullptr, 0, nullptr);
#else
    const auto wpctl = QStandardPaths::findExecutable("wpctl");
    if (!wpctl.isEmpty()) {
        auto *volume = new QProcess(this);
        connect(volume, &QProcess::finished, volume, [volume, wpctl](int code, QProcess::ExitStatus) {
            bool ok = false;
            const auto text = volume->readAllStandardOutput().simplified().split(' ');
            const double current = text.value(1).toDouble(&ok);
            if (!code && ok && current < .5)
                QProcess::startDetached(wpctl, {"set-volume", "@DEFAULT_AUDIO_SINK@", "0.5"});
            volume->deleteLater();
        });
        connect(volume, &QProcess::errorOccurred, volume, &QObject::deleteLater);
        volume->start(wpctl, {"get-volume", "@DEFAULT_AUDIO_SINK@"});
    }
    const auto ffplay = QStandardPaths::findExecutable("ffplay");
    if (!ffplay.isEmpty())
        QProcess::startDetached(ffplay, {"-nodisp", "-autoexit", "-loglevel", "error", path});
#endif
}
