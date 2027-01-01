#include "tones.h"

#include <QAudioDevice>
#include <QMediaDevices>
#include <QtMath>

QByteArray Tones::samples(const QString &tone) {
    const bool hold = tone == "hold";
    const double notes[2] = {hold ? 440.0 : 659.26, hold ? 659.26 : 440.0};
    constexpr double second = 0.16, length = 0.9;
    QByteArray bytes(qsizetype(length * sampleRate) * 2, '\0');
    auto *out = reinterpret_cast<qint16 *>(bytes.data());
    for (qsizetype i = 0; i < bytes.size() / 2; ++i) {
        const double time = double(i) / sampleRate;
        double value = 0;
        for (int note = 0; note < 2; ++note) {
            const double since = time - note * second;
            if (since < 0)
                continue;
            // A quick, soft start and a long fade, so it never clicks.
            const double swell = qMin(1.0, since / 0.02) * qExp(-5 * since);
            value += swell * qSin(2 * M_PI * notes[note] * since);
        }
        const double ending = qMin(1.0, (length - time) / 0.1);
        out[i] = qint16(value * ending * 0.18 * 32767);
    }
    return bytes;
}

void Tones::play(const QString &tone) {
    QAudioFormat format;
    format.setSampleRate(sampleRate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);

    // Looked up every time, so headphones plugged in halfway are used.
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    m_sink.reset();
    setSilent(device.isNull());
    if (device.isNull())
        return;
    m_buffer.close();
    m_samples = samples(tone);
    m_buffer.setData(m_samples);
    m_buffer.open(QIODevice::ReadOnly);
    m_sink = std::make_unique<QAudioSink>(device, format);
    m_sink->start(&m_buffer);
    setSilent(m_sink->error() == QAudio::OpenError);
}

void Tones::prepare() {
    setSilent(QMediaDevices::defaultAudioOutput().isNull());
}

void Tones::setSilent(bool silent) {
    if (m_silent == silent)
        return;
    m_silent = silent;
    emit silentChanged();
}
