#include "backend.h"

QString Backend::exercise() const {
    return m_wrist ? "wrist-palm-up" : "chin-tuck";
}

QString Backend::name() const {
    return m_wrist ? tr("Palm-up wrist stretch") : tr("Chin tuck");
}

QString Backend::cue() const {
    return m_wrist ? tr("Arm forward, palm up. Ease your fingers down with your other hand.")
                   : tr("Glide your head straight back, as if making a double chin.");
}

QString Backend::mistake() const {
    return m_wrist ? tr("Don't force your fingers. Stop at a mild stretch.") : tr("Don't lift or drop your chin.");
}

QString Backend::feel() const {
    return m_wrist ? tr("Feel it along the inside of your forearm.") : tr("Feel it at the back of your neck.");
}

void Backend::showOther() {
    m_wrist = !m_wrist;
    emit changed();
}

void Backend::toggleAnimated() {
    m_animated = !m_animated;
    emit changed();
}

void Backend::togglePaused() {
    m_paused = !m_paused;
    emit changed();
}
