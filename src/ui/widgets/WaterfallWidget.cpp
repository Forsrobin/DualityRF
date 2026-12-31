#include "ui/widgets/WaterfallWidget.h"
#include "ui/Theme.h"

#include <QPainter>
#include <algorithm>

namespace duality {

WaterfallWidget::WaterfallWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(120);
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void WaterfallWidget::writeRow(const QVector<float> &db)
{
    if (db.isEmpty())
        return;
    if (m_image.isNull() || db.size() != m_bins) {
        m_bins = db.size();
        // Keep only the columns the panel can display. Use the strongest
        // bin per column so a narrow peak survives downsampling.
        m_image = QImage(std::min(m_bins, Theme::kDisplayWidth), kHistory, QImage::Format_RGB32);
        m_newest = 0;
        m_filledRows = 0;
    }
    // Write upwards so the newest row is already first in memory. Rendering
    // needs at most two source rectangles, even when the ring wraps.
    m_newest = (m_newest + kHistory - 1) % kHistory;
    m_filledRows = std::min(m_filledRows + 1, kHistory);
    auto *line = reinterpret_cast<QRgb *>(m_image.scanLine(m_newest));
    const auto *first = db.constData();
    for (int x = 0; x < m_image.width(); ++x) {
        const auto *last = db.constData() + (x + 1) * m_bins / m_image.width();
        line[x] = Theme::spectrumColor(Theme::normalizeDb(*std::max_element(first, last)));
        first = last;
    }
}

void WaterfallWidget::addRow(const QVector<float> &db)
{
    writeRow(db);
    update();
}

void WaterfallWidget::setRows(const QVector<QVector<float>> &rows)
{
    clear();
    for (const auto &row : rows)
        writeRow(row);
    update();
}

void WaterfallWidget::clear()
{
    m_image = {};
    m_newest = 0;
    m_filledRows = 0;
    update();
}

void WaterfallWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), Theme::scope);
    if (!m_filledRows) {
        painter.setPen(Theme::edge);
        for (int y = 0; y < height(); y += 5)
            painter.drawLine(0, y, 4, y);
        painter.setPen(Theme::muted);
        painter.setFont(Theme::mono(Theme::px(10)));
        painter.drawText(rect(), Qt::AlignCenter, tr("WATERFALL  /  NO DATA"));
        return;
    }
    const int first = std::min(m_filledRows, kHistory - m_newest);
    const int split = qRound(double(height()) * first / m_filledRows);
    painter.drawImage(QRect(0, 0, width(), split), m_image,
                      QRect(0, m_newest, m_image.width(), first));
    if (first < m_filledRows)
        painter.drawImage(QRect(0, split, width(), height() - split), m_image,
                          QRect(0, 0, m_image.width(), m_filledRows - first));
}

} // namespace duality
