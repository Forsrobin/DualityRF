#pragma once

#include "core/Types.h"

#include <QFileDevice>

#include <memory>
#include <span>
#include <vector>

namespace duality {

// Streams cf32 samples to disk in the native cs16 format. Used from the RX
// worker thread; QFile's internal buffering absorbs disk latency spikes.
class IqFileWriter {
public:
    // Auto segments stay private until finalized. Abandoning a segment
    // (too short, disk full) discards the temporary file.
    enum class Mode { Direct, Atomic };
    explicit IqFileWriter(const QString &path, Mode mode = Mode::Direct);

    bool isOpen() const { return m_file->isOpen(); }
    QString path() const { return m_file->fileName(); }
    qint64 samplesWritten() const { return m_samples; }

    bool write(std::span<const Complex> samples);
    bool finalize(qint64 dropTrailingSamples = 0);

private:
    std::unique_ptr<QFileDevice> m_file;
    std::vector<std::int16_t> m_conv;
    qint64 m_samples = 0;
};

} // namespace duality
