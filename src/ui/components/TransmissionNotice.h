#pragma once

#include <QWidget>

namespace duality {

// Read-only warning about configured options. It does not report RF activity.
class TransmissionNotice final : public QWidget {
    Q_OBJECT
public:
    enum class Tx { Locked, Off, Enabled };

    explicit TransmissionNotice(QWidget *parent = nullptr);
    void setState(Tx tx, bool replayEnabled);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    bool warning() const { return m_tx == Tx::Enabled || m_replay; }

    Tx m_tx = Tx::Locked;
    bool m_replay = false;
    QString m_message;
    QString m_replayText;
};

} // namespace duality
