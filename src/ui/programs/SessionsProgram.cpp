#include "ui/programs/SessionsProgram.h"

#include "pipeline/RecordingAnalyzer.h"
#include "storage/Session.h"
#include "ui/Theme.h"
#include "ui/components/Motion.h"
#include "ui/components/TouchDialogs.h"
#include "ui/panels/PlaybackPanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/panels/SessionList.h"

#include <QColor>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSize>
#include <QScroller>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include <algorithm>

namespace duality {

namespace {

constexpr int kRecRole = Qt::UserRole;
constexpr int kWaveformRole = Qt::UserRole + 1;

class RecordingDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *p, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        const auto peaks = index.data(kWaveformRole).value<QVector<float>>();
        if (peaks.isEmpty()) {
            QStyledItemDelegate::paint(p, option, index);
            return;
        }

        // Keep both lines and the selection background native. Give the
        // duration priority when the player or list scrollbar takes space.
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);
        const auto text = index.data().toString();
        const auto &fm = opt.fontMetrics;
        QString details = text.section('\n', 1);
        const int room = opt.rect.width() - 26;
        if (room - fm.horizontalAdvance(details) < 42)
            details = details.simplified();
        const int width = std::min(Theme::px(72), room - fm.horizontalAdvance(details));
        if (width < 12) {
            QStyledItemDelegate::paint(p, option, index);
            return;
        }
        opt.text = fm.elidedText(text.section('\n', 0, 0), Qt::ElideMiddle, room - width)
                   + QChar::LineSeparator + details;
        opt.widget->style()->drawControl(QStyle::CE_ItemViewItem, &opt, p, opt.widget);

        const int x = opt.rect.right() - 8 - width;
        const int y = opt.rect.center().y();
        for (int i = 0; i < width; ++i) {
            const auto start = i * peaks.size() / width;
            const auto end = std::max(start + 1, (i + 1) * peaks.size() / width);
            const float peak = *std::max_element(peaks.cbegin() + start, peaks.cbegin() + end);
            const int h = qRound(Theme::px(12) * peak);
            p->fillRect(x + i, y - h, 1, 2 * h + 1,
                        i % 2 ? Theme::rx : Theme::faded(Theme::rx, 68));
        }
        p->fillRect(x, y, width, 1, Theme::faded(Theme::rx, 150));
    }
};

// "N recording" / "N recordings", built without chained arg() so the count is
// always right.
QString recordingCountText(int n)
{
    return QString::number(n) +
           (n == 1 ? QObject::tr(" recording") : QObject::tr(" recordings"));
}

// A bold, underlined section heading matching the dividers used elsewhere.
QLabel *makeSection(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    Theme::setRole(label, "section");
    return label;
}

QString formatBandwidth(double hz)
{
    if (hz <= 0.0)
        return QStringLiteral("auto");
    return QStringLiteral("%1 MHz").arg(hz / 1e6, 0, 'f', 3);
}

// One recording's metadata as a compact key/value block.
QString formatInfo(const RecordingMetadata &m)
{
    const auto row = [](const QString &k, const QString &v) {
        return QStringLiteral(
                   "<tr><td style='color:%3;padding-right:10px;'>%1</td>"
                   "<td>%2</td></tr>")
            .arg(k.toHtmlEscaped(), v.toHtmlEscaped(), Theme::muted.name());
    };
    QString device = m.deviceLabel.isEmpty() ? m.deviceDriver : m.deviceLabel;
    if (device.isEmpty())
        device = QStringLiteral("—");
    QString rows;
    rows += row(QObject::tr("Started"),
                m.startedUtc.toLocalTime().toString(
                    QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    rows += row(QObject::tr("Duration"),
                QStringLiteral("%1 s").arg(m.durationSec, 0, 'f', 2));
    rows += row(QObject::tr("Samples"), QString::number(m.samples));
    rows += row(QObject::tr("Frequency"),
                QStringLiteral("%1 MHz").arg(m.frequencyHz / 1e6, 0, 'f', 3));
    rows += row(QObject::tr("Sample rate"),
                QStringLiteral("%1 MS/s").arg(m.sampleRateHz / 1e6, 0, 'f', 3));
    rows += row(QObject::tr("Bandwidth"), formatBandwidth(m.bandwidthHz));
    rows += row(QObject::tr("RX gain"),
                QStringLiteral("%1 dB").arg(m.rxGainDb, 0, 'f', 1));
    rows += row(QObject::tr("Trigger"), m.trigger);
    rows += row(QObject::tr("Device"), device);
    rows += row(QObject::tr("Concurrent TX"),
                m.concurrentTx.isEmpty() ? QObject::tr("none") : m.concurrentTx);
    rows += row(QObject::tr("Format"),
                QString::fromLatin1(sampleFormatName(m.format)));
    return QStringLiteral("<table>%1</table>").arg(rows);
}

} // namespace

SessionsProgram::SessionsProgram(SessionStore *store, RecordingAnalyzer *analyzer, QWidget *parent)
    : QWidget(parent)
    , m_store(store)
    , m_analyzer(analyzer)
    , m_stack(new QStackedWidget(this))
    , m_sessions(new SessionList(store, this))
    , m_detailTitle(new QLabel(this))
    , m_detailSubtitle(new QLabel(this))
    , m_recordings(new QListWidget(this))
    , m_recordingBox(new QWidget(this))
    , m_info(new QLabel(this))
    , m_deleteRecordingButton(new QPushButton(tr("DELETE RECORDING"), this))
    , m_player(new PlaybackPanel(store, this))
{
    // ---- List page: NEW SESSION + the flat session list. ----
    auto *listPage = new QWidget(this);
    auto *listLayout = new QVBoxLayout(listPage);
    listLayout->setContentsMargins(6, 6, 6, 6);
    auto *listHeader = new QHBoxLayout;
    auto *newButton = new QPushButton(tr("NEW SESSION"), listPage);
    newButton->setCursor(Qt::PointingHandCursor);
    connect(newButton, &QPushButton::clicked, this,
            &SessionsProgram::newSessionRequested);
    auto *deleteAll = new QPushButton(tr("DELETE ALL"), listPage);
    deleteAll->setCursor(Qt::PointingHandCursor);
    deleteAll->setEnabled(false);
    connect(m_sessions, &SessionList::sessionsAvailable, deleteAll, &QPushButton::setEnabled);
    Theme::setRole(newButton, "primary");
    Theme::setRole(deleteAll, "danger");
    connect(deleteAll, &QPushButton::clicked, this,
            &SessionsProgram::promptDeleteAllSessions);
    listHeader->addWidget(newButton, 1);
    listHeader->addWidget(deleteAll);
    connect(m_sessions, &SessionList::sessionActivated, this, &SessionsProgram::openSession);
    listLayout->addLayout(listHeader);
    listLayout->addWidget(m_sessions, 1);

    // ---- Detail page (scrollable): header, recordings, info, player. ----
    auto *detailBody = new QWidget;
    auto *detailLayout = new QVBoxLayout(detailBody);
    detailLayout->setContentsMargins(6, 6, 6, 6);

    auto *headerRow = new QHBoxLayout;
    auto *back = new QPushButton(tr("‹ Sessions"), detailBody);
    back->setCursor(Qt::PointingHandCursor);
    connect(back, &QPushButton::clicked, this, &SessionsProgram::showList);
    auto *deleteSession = new QPushButton(tr("DELETE"), detailBody);
    deleteSession->setCursor(Qt::PointingHandCursor);
    Theme::setRole(deleteSession, "danger");
    Theme::setRole(m_deleteRecordingButton, "danger");
    connect(deleteSession, &QPushButton::clicked, this,
            &SessionsProgram::promptDeleteSession);
    headerRow->addWidget(back);
    headerRow->addStretch(1);
    headerRow->addWidget(deleteSession);
    detailLayout->addLayout(headerRow);

    Theme::setRole(m_detailTitle, "title");
    m_detailTitle->setWordWrap(true);
    Theme::setRole(m_detailSubtitle, "muted");
    detailLayout->addWidget(m_detailTitle);
    detailLayout->addWidget(m_detailSubtitle);

    detailLayout->addWidget(makeSection(tr("Recordings"), detailBody));
    m_recordings->setObjectName(QStringLiteral("recordings"));
    m_recordings->setItemDelegate(new RecordingDelegate(m_recordings));
    m_recordings->setWordWrap(true);
    m_recordings->setCursor(Qt::PointingHandCursor);
    // Three complete finger-sized rows plus the frame. Keep the SPI pane compact.
    m_recordings->ensurePolished();
    const int rowHeight = 2 * m_recordings->fontMetrics().height() + Theme::px(16);
    m_recordings->setFixedHeight(Theme::kSpi ? 140 : 3 * rowHeight + 2);
    m_recordings->setAlternatingRowColors(true);
    m_recordings->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_recordings->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    QScroller::grabGesture(m_recordings->viewport(), QScroller::TouchGesture);
    connect(m_recordings->verticalScrollBar(), &QScrollBar::valueChanged,
            this, &SessionsProgram::requestVisibleWaveforms);
    connect(m_analyzer, &RecordingAnalyzer::waveformReady, this,
            [this](int row, const QVector<float> &peaks) {
                if (auto *item = m_recordings->item(row))
                    item->setData(kWaveformRole, QVariant::fromValue(peaks));
            });
    connect(m_recordings, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
                showRecording(item->data(kRecRole).toInt());
            });
    detailLayout->addWidget(m_recordings);

    // The player + info + delete group, hidden until a recording is picked.
    // Playback sits above the read-only info so the controls are reachable
    // without scrolling past the metadata.
    auto *recBoxLayout = new QVBoxLayout(m_recordingBox);
    recBoxLayout->setContentsMargins(0, 0, 0, 0);
    recBoxLayout->addWidget(makeSection(tr("Playback"), m_recordingBox));
    recBoxLayout->addWidget(m_player);
    recBoxLayout->addWidget(makeSection(tr("Recording info"), m_recordingBox));
    m_info->setTextFormat(Qt::RichText);
    m_info->setWordWrap(true);
    recBoxLayout->addWidget(m_info);
    m_deleteRecordingButton->setCursor(Qt::PointingHandCursor);
    connect(m_deleteRecordingButton, &QPushButton::clicked, this,
            [this] { promptDeleteRecording(m_currentRecording); });
    recBoxLayout->addWidget(m_deleteRecordingButton);
    m_recordingBox->setVisible(false);
    detailLayout->addWidget(m_recordingBox);
    detailLayout->addStretch(1);

    auto *detailScroll = ProgramLayout::scroll(detailBody);
    m_stack->addWidget(listPage);     // index 0
    m_stack->addWidget(detailScroll); // index 1

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(m_stack);
}

void SessionsProgram::refresh()
{
    m_sessions->refresh();
    // If a detail page is open, reload that session from disk (its recordings
    // may have changed) or fall back to the list if it is gone.
    if (m_stack->currentIndex() == 1 && m_session) {
        auto reloaded = Session::load(m_session->dir());
        if (reloaded) {
            m_session = std::move(reloaded);
            rebuildDetail();
        } else {
            showList();
        }
    }
    m_player->refresh();
}

void SessionsProgram::showList()
{
    m_analyzer->cancelWaveforms();
    Motion::switchPage(m_stack, m_stack->widget(0), true);
}

void SessionsProgram::openSession(const QString &sessionDir)
{
    m_currentRecording = -1;
    m_session = Session::load(sessionDir);
    if (!m_session) {
        showList();
        return;
    }
    rebuildDetail();
    Motion::switchPage(m_stack, m_stack->widget(1));
    qobject_cast<QScrollArea *>(m_stack->widget(1))->verticalScrollBar()->setValue(0);
}

void SessionsProgram::rebuildDetail()
{
    if (!m_session)
        return;
    m_detailTitle->setText(m_session->name());
    const auto &recordings = m_session->recordings();
    m_detailSubtitle->setText(
        tr("Created %1  ·  %2")
            .arg(m_session->created().toLocalTime().toString(
                QStringLiteral("yyyy-MM-dd HH:mm")))
            .arg(recordingCountText(static_cast<int>(recordings.size()))));

    m_analyzer->cancelWaveforms();
    m_recordings->clear();
    for (int i = 0; i < recordings.size(); ++i) {
        const RecordingMetadata &m = recordings[i];
        const QString text =
            QStringLiteral("%1\n%2 MHz  ·  %3 MS/s  ·  %4 s")
                .arg(m.file)
                .arg(m.frequencyHz / 1e6, 0, 'f', 3)
                .arg(m.sampleRateHz / 1e6, 0, 'f', 3)
                .arg(m.durationSec, 0, 'f', 1);
        auto *item = new QListWidgetItem(text, m_recordings);
        item->setData(kRecRole, i);
        const int lineH = m_recordings->fontMetrics().height();
        item->setSizeHint(QSize(0, lineH * 2 + Theme::px(16)));
    }
    if (recordings.isEmpty()) {
        auto *empty =
            new QListWidgetItem(tr("No recordings in this session"), m_recordings);
        empty->setFlags(Qt::NoItemFlags);
        empty->setForeground(Theme::muted);
    }
    requestVisibleWaveforms();

    // Keep the current recording selected if it still exists, else collapse the
    // info/player box.
    if (m_currentRecording >= 0 && m_currentRecording < recordings.size())
        showRecording(m_currentRecording);
    else {
        m_currentRecording = -1;
        m_recordingBox->setVisible(false);
    }
}

void SessionsProgram::requestVisibleWaveforms()
{
    if (!m_session || m_session->recordings().isEmpty() || !m_recordings->count())
        return;
    // Include a partially visible row. An empty vector marks a pending or
    // unavailable preview so scrolling never queues a second read for it.
    const int rowHeight = m_recordings->item(0)->sizeHint().height();
    const int offset = m_recordings->verticalScrollBar()->value();
    const int viewport = m_recordings->height() - 2 * m_recordings->frameWidth();
    const int end = (offset + viewport + rowHeight - 1) / rowHeight;
    for (int row = offset / rowHeight; row < std::min(end, m_recordings->count()); ++row) {
        auto *item = m_recordings->item(row);
        if (!item->data(kWaveformRole).isValid()) {
            item->setData(kWaveformRole, QVariant::fromValue(QVector<float>{}));
            m_analyzer->requestWaveform(*m_session, row);
        }
    }
}

void SessionsProgram::showRecording(int index)
{
    if (!m_session || index < 0 || index >= m_session->recordings().size()) {
        m_currentRecording = -1;
        m_recordingBox->setVisible(false);
        return;
    }
    m_currentRecording = index;
    const RecordingMetadata &meta = m_session->recordings()[index];
    m_info->setText(formatInfo(meta));
    m_player->select(m_session->dir(), meta.file);
    m_recordingBox->setVisible(true);
}

void SessionsProgram::promptDeleteSession()
{
    if (!m_session)
        return;
    if (!TouchDialogs::confirmDelete(this, tr("DELETE SESSION"),
            tr("Permanently delete %1 and all its recordings?").arg(m_session->name())))
        return;
    m_store->deleteSession(m_session->dir());
    m_session.reset();
    m_currentRecording = -1;
    showList();
    emit sessionsChanged();
}

void SessionsProgram::promptDeleteAllSessions()
{
    const QStringList dirs = m_store->listSessionDirs();
    if (dirs.isEmpty())
        return;
    if (!TouchDialogs::confirmDelete(this, tr("DELETE ALL SESSIONS"),
            tr("Permanently delete all %1 sessions and their recordings? This cannot be undone.")
                .arg(dirs.size())))
        return;
    for (const QString &dir : dirs)
        m_store->deleteSession(dir);
    m_session.reset();
    m_currentRecording = -1;
    showList();
    emit sessionsChanged();
}

void SessionsProgram::promptDeleteRecording(int index)
{
    if (!m_session || index < 0 || index >= m_session->recordings().size())
        return;
    const QString file = m_session->recordings()[index].file;
    if (!TouchDialogs::confirmDelete(this, tr("DELETE RECORDING"),
                                     tr("Permanently delete %1?").arg(file)))
        return;
    m_session->removeRecording(index);
    // The list shifts after a delete; drop the selection rather than guess.
    m_currentRecording = -1;
    rebuildDetail();
    emit sessionsChanged();
}

} // namespace duality
