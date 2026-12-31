#pragma once

#include "dsp/IdentifierScan.h"
#include <QElapsedTimer>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <array>

namespace duality {

// Frequencies run clockwise over 300 degrees. Live radius shows power above the background.
class IdentifierScope final : public QWidget {
public:
    explicit IdentifierScope(QWidget *parent);
    void setTuning(const StreamParams &params, float threshold);
    void setScan(const IdentifierScan &scan);

protected:
    void paintEvent(QPaintEvent *) override;
    void hideEvent(QHideEvent *) override;
    void showEvent(QShowEvent *) override;

private:
    using State = IdentifierScan::State;
    void syncTimer();
    double levelRadius(float db) const;
    void drawSpectrum(QPainter &p, QPointF centre, double radius) const;
    void drawGrid(QPainter &p, QPointF centre, double radius) const;
    void drawDial(QPainter &p, QPointF centre, double radius, bool fresh) const;
    void drawReadings(QPainter &p, const QRectF &area, bool fresh) const;

    StreamParams m_params;
    float m_threshold = -20.f;
    float m_floorDb = -120.f;
    State m_state = State::Idle;
    std::optional<DetectedPeak> m_peak;
    static constexpr int kBars = 240;
    std::array<float, kBars> m_levels{};
    std::array<float, kBars> m_held{};
    QPixmap m_grid;
    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_frameMs = -1;
    qint64 m_readoutMs = -1;
    qint64 m_lockMs = -1;
};

} // namespace duality
