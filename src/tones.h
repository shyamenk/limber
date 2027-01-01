#pragma once

#include <QAudioSink>
#include <QBuffer>
#include <QObject>
#include <memory>

// Plays the two soft tones that guide a session without looking at it.
class Tones : public QObject {
    Q_OBJECT
    // Set when there is nothing to play them on.
    Q_PROPERTY(bool silent READ silent NOTIFY silentChanged)

public:
    explicit Tones(QObject *parent = nullptr) : QObject(parent) {}

    bool silent() const { return m_silent; }
    void play(const QString &tone);
    // The first look for a sound device takes long enough to stall the
    // animation, so do it while nothing moves.
    void prepare();

    static constexpr int sampleRate = 48000;
    // 16-bit mono samples: "hold" rises, "release" falls.
    static QByteArray samples(const QString &tone);

signals:
    void silentChanged();

private:
    void setSilent(bool silent);

    bool m_silent = false;
    QByteArray m_samples;
    QBuffer m_buffer;
    std::unique_ptr<QAudioSink> m_sink;
};
