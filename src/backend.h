#pragma once

#include <QObject>

// The exercise on show and how it is shown.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString exercise READ exercise NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString cue READ cue NOTIFY changed)
    Q_PROPERTY(QString mistake READ mistake NOTIFY changed)
    Q_PROPERTY(QString feel READ feel NOTIFY changed)
    Q_PROPERTY(bool animated READ animated NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)

public:
    explicit Backend(QObject *parent = nullptr) : QObject(parent) {}

    QString exercise() const;
    QString name() const;
    QString cue() const;
    QString mistake() const;
    QString feel() const;
    bool animated() const { return m_animated; }
    bool paused() const { return m_paused; }

    Q_INVOKABLE void showOther();
    Q_INVOKABLE void toggleAnimated();
    Q_INVOKABLE void togglePaused();

signals:
    // Also emitted by main when the language changes, since the texts are
    // translated here.
    void changed();

private:
    bool m_wrist = false;
    bool m_animated = true;
    bool m_paused = false;
};
