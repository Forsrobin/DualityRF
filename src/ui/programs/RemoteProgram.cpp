#include "ui/programs/RemoteProgram.h"

#include "pipeline/RemoteController.h"
#include "ui/Theme.h"
#include "ui/components/Motion.h"
#include "ui/components/TouchDialogs.h"
#include "ui/panels/CaptureControlPanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/widgets/SpectrumWidget.h"

#include <QAbstractButton>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>

namespace duality {
namespace {
QString number(int index)
{
    return QStringLiteral("%1").arg(index + 1, 2, 10, QLatin1Char('0'));
}

QString defaultName(int index)
{
    return QObject::tr("KEY %1").arg(number(index));
}

QString frequency(const RecordingMetadata &meta)
{
    return QObject::tr("%1 MHz").arg(meta.frequencyHz / 1e6, 0, 'f', 3);
}
} // namespace

class RemoteKey final : public QAbstractButton {
public:
    RemoteKey(int index, QWidget *parent) : QAbstractButton(parent), m_index(index)
    {
        setObjectName(QStringLiteral("remoteKey%1").arg(index + 1));
        setCursor(Qt::PointingHandCursor);
        // Keep the gain editor focused until the keypad handles the first tap.
        setFocusPolicy(Qt::TabFocus);
        setProperty("dismissKeypadFirst", true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setKey(const std::optional<RemoteStore::Key> &key)
    {
        m_frequency = key ? frequency(key->recording) : QString();
        setText(key && !key->name.isEmpty() ? key->name : defaultName(m_index));
    }

    void display(bool edit, bool playing)
    {
        m_action = playing ? tr("SENDING") : !occupied() ? tr("LEARN") : edit ? tr("EDIT") : tr("SEND");
        m_playing = playing;
        setAccessibleName(m_action + " " + text() + " " + m_frequency);
        update();
    }

    bool occupied() const { return !m_frequency.isEmpty(); }
    QSize sizeHint() const override { return {Theme::px(134), Theme::px(66)}; }

    void paintEvent(QPaintEvent *) override
    {
        const int pad = Theme::px(9);
        const int h = Theme::px(16);
        const auto color = m_playing ? Theme::tx : occupied() ? Theme::accent : Theme::rx;
        QPainter p(this);
        p.fillRect(rect(), isDown() ? Theme::pressed : m_playing ? QColor("#46242b")
                              : occupied() ? Theme::selection : Theme::panel);
        p.setPen(hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange) ? Theme::paper
                 : occupied() ? color : Theme::edge);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        p.fillRect(0, 0, Theme::px(3), height(), color);
        const QRect top(pad, pad / 2, width() - 2 * pad, h);
        p.setPen(Theme::muted);
        p.setFont(Theme::mono(Theme::px(10)));
        p.drawText(top, Qt::AlignLeft | Qt::AlignVCenter, number(m_index));
        p.setFont(Theme::display(Theme::px(10)));
        p.setPen(color);
        p.drawText(top, Qt::AlignRight | Qt::AlignVCenter, m_action);
        if (!occupied()) {
            const int r = Theme::px(8);
            const QPoint center(width() / 2, (height() + h) / 2);
            p.fillRect(center.x() - r, center.y() - 1, 2 * r, 2, color);
            p.fillRect(center.x() - 1, center.y() - r, 2, 2 * r, color);
            return;
        }
        p.setPen(Theme::paper);
        p.setFont(Theme::display(Theme::px(15)));
        const QRect title(pad, height() / 2 - h / 2, width() - 2 * pad, Theme::px(21));
        p.drawText(title, Qt::AlignCenter, p.fontMetrics().elidedText(text(), Qt::ElideRight, title.width()));
        p.setFont(Theme::mono(Theme::px(11)));
        p.setPen(Theme::muted);
        p.drawText(0, height() - h - pad / 2, width(), h, Qt::AlignCenter, m_frequency);
    }

private:
    int m_index;
    QString m_frequency, m_action;
    bool m_playing = false;
};

RemoteProgram::RemoteProgram(RemoteController *controller, QWidget *parent)
    : QWidget(parent), m_controller(controller), m_pages(new QStackedWidget(this))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(m_pages);
    m_grid = buildKeys();
    m_setup = buildSetup();
    m_pages->addWidget(m_grid);
    m_pages->addWidget(m_setup);

    connect(controller, &RemoteController::stateChanged, this, &RemoteProgram::updateState);
    connect(controller, &RemoteController::spectrumReady, m_spectrum, &SpectrumWidget::setTrace);
    connect(controller, &RemoteController::errorOccurred, this, &RemoteProgram::message);
    connect(controller, &RemoteController::saved, this, [this](int index) {
        showKeys();
        emit message(tr("Signal saved to key %1").arg(number(index)));
    });
    reloadKeys();
}

QWidget *RemoteProgram::buildKeys()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    const int gap = Theme::px(6);
    root->setContentsMargins(gap, gap, gap, gap);
    root->setSpacing(gap);
    auto *head = new QHBoxLayout;
    m_count = new QLabel(page);
    Theme::setRole(m_count, "title");
    m_edit = new QPushButton(page);
    m_edit->setCheckable(true);
    connect(m_edit, &QPushButton::toggled, this, &RemoteProgram::refresh);
    head->addWidget(m_count, 1);
    head->addWidget(m_edit);
    root->addLayout(head);
    m_hint = new QLabel(page);
    Theme::setRole(m_hint, "muted");
    root->addWidget(m_hint);

    auto *keys = new QGridLayout;
    keys->setSpacing(gap);
    for (int i = 0; i < RemoteStore::kKeys; ++i) {
        auto *key = new RemoteKey(i, page);
        m_keys[i] = key;
        keys->addWidget(key, i / 2, i % 2);
        connect(key, &QAbstractButton::clicked, this, [this, i, key] {
            if (m_edit->isChecked() || !key->occupied())
                openKey(i);
            else
                emit playRequested(i, m_gain->value());
        });
    }
    root->addLayout(keys, 1);

    auto *tx = new QHBoxLayout;
    auto *label = new QLabel(tr("TX gain"), page);
    m_gain = new QDoubleSpinBox(page);
    m_gain->setObjectName("remoteGain");
    m_gain->setRange(0, 60);
    m_gain->setDecimals(1);
    m_gain->setSuffix(tr(" dB"));
    m_gain->setValue(QSettings().value("remote/txGainDb", 26.).toDouble());
    connect(m_gain, &QDoubleSpinBox::valueChanged, this, [](double value) {
        QSettings().setValue("remote/txGainDb", value);
    });
    m_stop = new QPushButton(tr("STOP"), page);
    Theme::setRole(m_stop, "stop");
    connect(m_stop, &QPushButton::clicked, m_controller, &RemoteController::stop);
    tx->addWidget(label);
    tx->addWidget(m_gain, 1);
    tx->addWidget(m_stop);
    root->addLayout(tx);
    return page;
}

QWidget *RemoteProgram::buildSetup()
{
    auto *page = new QWidget;
    auto *root = new QVBoxLayout(page);
    const int gap = Theme::px(6);
    root->setContentsMargins(gap, gap, gap, gap);
    auto *head = new QHBoxLayout;
    m_heading = new QLabel(page);
    Theme::setRole(m_heading, "title");
    m_delete = new QPushButton(tr("DELETE"), page);
    Theme::setRole(m_delete, "danger");
    head->addWidget(m_heading, 1);
    head->addWidget(m_delete);
    connect(m_delete, &QPushButton::clicked, this, &RemoteProgram::erase);
    root->addLayout(head);

    auto *body = new QWidget;
    auto *form = new QVBoxLayout(body);
    form->setContentsMargins(0, 0, 0, 0);
    auto *name = new QHBoxLayout;
    m_name = new QLineEdit(body);
    m_name->setObjectName("remoteName");
    m_name->setReadOnly(true);
    m_name->setMaxLength(RemoteStore::kNameLength);
    auto *rename = new QPushButton(tr("NAME"), body);
    name->addWidget(m_name, 1);
    name->addWidget(rename);
    form->addLayout(name);
    connect(rename, &QPushButton::clicked, this, &RemoteProgram::editName);
    m_controls = new CaptureControlPanel(body, CaptureControlPanel::Purpose::Remote);
    form->addWidget(m_controls);
    form->addStretch();
    m_form = ProgramLayout::scroll(body);
    root->addWidget(m_form, 1);

    m_live = new QWidget(page);
    auto *live = new QVBoxLayout(m_live);
    live->setContentsMargins(0, 0, 0, 0);
    m_phase = new QLabel(m_live);
    m_phase->setAlignment(Qt::AlignCenter);
    Theme::setRole(m_phase, "title");
    auto *hint = new QLabel(tr("The first complete signal will be saved."), m_live);
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    m_spectrum = new SpectrumWidget(m_live);
    live->addWidget(m_phase);
    live->addWidget(hint);
    live->addWidget(m_spectrum, 1);
    root->addWidget(m_live, 1);

    m_arm = new QPushButton(page);
    m_arm->setObjectName("remoteArm");
    connect(m_arm, &QPushButton::clicked, this, &RemoteProgram::arm);
    root->addWidget(m_arm);
    return page;
}

void RemoteProgram::reloadKeys()
{
    for (int i = 0; i < RemoteStore::kKeys; ++i)
        m_keys[i]->setKey(m_controller->store().load(i));
    refresh();
}

void RemoteProgram::refresh()
{
    const bool playing = m_controller->state() == RemoteController::State::Playing;
    const bool edit = m_edit->isChecked();
    int count = 0;
    for (int i = 0; i < RemoteStore::kKeys; ++i) {
        if (m_keys[i]->occupied())
            ++count;
        m_keys[i]->display(edit, playing && i == m_controller->activeKey());
        m_keys[i]->setEnabled(!playing);
    }
    m_edit->setText(edit ? tr("DONE") : tr("EDIT KEYS"));
    m_edit->setEnabled(!playing && (count || edit));
    m_gain->setEnabled(!playing);
    m_stop->setEnabled(playing);
    m_count->setText(tr("%1 / %2 SAVED").arg(count).arg(RemoteStore::kKeys));
    m_hint->setText(playing ? tr("Sending key %1 once…").arg(number(m_controller->activeKey()))
                    : edit ? tr("Choose a key to edit.")
                    : count ? tr("Tap a saved key to send once.")
                            : tr("Choose an empty key to learn a signal."));
}

void RemoteProgram::openKey(int index)
{
    m_index = index;
    const auto key = m_controller->store().load(index);
    m_name->setText(key && !key->name.isEmpty() ? key->name : defaultName(index));
    m_heading->setText(key ? tr("%1   /   %2").arg(number(index), frequency(key->recording))
                           : tr("LEARN KEY %1").arg(number(index)));
    updateState();
    m_form->verticalScrollBar()->setValue(0);
    Motion::switchPage(m_pages, m_setup);
}

void RemoteProgram::showKeys()
{
    m_index = -1;
    m_edit->setChecked(false);
    reloadKeys();
    Motion::switchPage(m_pages, m_grid, true);
}

bool RemoteProgram::back()
{
    if (m_controller->state() != RemoteController::State::Idle) {
        m_controller->stop();
        return true;
    }
    if (m_pages->currentWidget() == m_setup) {
        showKeys();
        return true;
    }
    m_edit->setChecked(false);
    return false;
}

void RemoteProgram::updateState()
{
    using State = RemoteController::State;
    const auto state = m_controller->state();
    if (m_index < 0) {
        refresh();
        return;
    }
    const bool busy = state != State::Idle;
    const bool filled = m_keys[m_index]->occupied();
    m_form->setVisible(!busy);
    m_live->setVisible(busy);
    m_delete->setVisible(!busy && filled);
    m_phase->setText(state == State::Recording ? tr("RECORDING") : tr("PRESS YOUR REMOTE"));
    m_arm->setText(busy ? tr("CANCEL") : filled ? tr("REPLACE SIGNAL") : tr("AUTO CAPTURE"));
    Theme::setRole(m_arm, busy ? "stop" : "primary");
}

void RemoteProgram::editName()
{
    const QString old = m_name->text();
    if (!TouchDialogs::editText(m_name, tr("KEY NAME")))
        return;
    const QString name = m_name->text().simplified();
    m_name->setText(name.isEmpty() ? defaultName(m_index) : name);
    if (m_keys[m_index]->occupied() && !m_controller->rename(m_index, m_name->text())) {
        m_name->setText(old);
        emit message(tr("Could not rename this key"));
    }
}

void RemoteProgram::erase()
{
    if (!TouchDialogs::confirmDelete(this, tr("DELETE KEY"),
                                    tr("Delete the recording for %1?").arg(m_name->text())))
        return;
    if (m_controller->clear(m_index))
        showKeys();
    else
        emit message(tr("Could not delete this key"));
}

void RemoteProgram::arm()
{
    if (m_controller->state() != RemoteController::State::Idle) {
        m_controller->stop();
        return;
    }
    if (m_keys[m_index]->occupied() && !TouchDialogs::confirmReplace(this,
            tr("Record a new signal for %1? The saved signal stays in place until "
               "the new recording succeeds.").arg(m_name->text())))
        return;
    const auto p = m_controls->streamParams();
    m_spectrum->clear();
    m_spectrum->setAxis(p.frequencyHz, p.sampleRateHz);
    m_spectrum->setCaptureRange(p.frequencyHz, 2 * m_controls->captureRangeHz());
    emit learnRequested(m_index, m_name->text());
}

QString RemoteProgram::infoText()
{
    return tr("<p>Use your own fixed-code remotes on frequencies you are authorized to use. "
              "A recording cannot reproduce a changing or rolling code.</p>"
              "<p><b>Learn</b> — Select RX, choose an empty key, name it and set the frequency. "
              "Tap AUTO CAPTURE, then press the original remote once. The first complete burst "
              "above the peak level is saved after the quiet interval.</p>"
              "<p><b>Send</b> — Select a TX device and set gain. Tap a saved key to send once. "
              "STOP or Back interrupts playback.</p>"
              "<p><b>Edit keys</b> — Rename, replace or delete a signal. "
              "Remote keys are stored separately from Sessions.</p>");
}

} // namespace duality
