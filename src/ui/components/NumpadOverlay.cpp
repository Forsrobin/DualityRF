#include "ui/components/NumpadOverlay.h"
#include "ui/Theme.h"
#include "ui/components/Motion.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QBoxLayout>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFocusEvent>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QSpinBox>

namespace duality {

namespace {

// Height of the pad as a slice of the (fixed-size) host window.
const double kHeightFraction = Theme::kSpi ? 0.45 : 0.35;

// Plain numeric text (no prefix/suffix) for a spin box's current value, with
// trailing zeros trimmed so the buffer starts clean and editable.
QString plainValue(QAbstractSpinBox *box)
{
    if (auto *d = qobject_cast<QDoubleSpinBox *>(box)) {
        QString s = QString::number(d->value(), 'f', d->decimals());
        if (s.contains(QLatin1Char('.'))) {
            while (s.endsWith(QLatin1Char('0')))
                s.chop(1);
            if (s.endsWith(QLatin1Char('.')))
                s.chop(1);
        }
        return s;
    }
    if (auto *i = qobject_cast<QSpinBox *>(box))
        return QString::number(i->value());
    return QString();
}

} // namespace

NumpadOverlay::NumpadOverlay(QWidget *host)
    : QWidget(host)
    , m_host(host)
    , m_currentLabel(new QLabel(this))
    , m_newLabel(new QLabel(this))
    , m_dotKey(nullptr)
    , m_doneKey(nullptr)
    , m_signKey(nullptr)
{
    setObjectName(QStringLiteral("NumpadOverlay"));
    setAttribute(Qt::WA_StyledBackground);
    // The pad and its keys never take focus, so tapping them keeps the edited
    // field focused (and thus the pad open).
    setFocusPolicy(Qt::NoFocus);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header bar: original value on the left, live edit on the right. A framed
    // strip sits flush against the pad's top edge and is divided from the keys
    // below by a border, so the value readout reads as part of the pad.
    auto *headerBar = new QWidget(this);
    headerBar->setObjectName(QStringLiteral("NumpadHeader"));
    // A plain QWidget only paints a stylesheet background with this attribute,
    // otherwise just the border would show over a transparent bar.
    headerBar->setAttribute(Qt::WA_StyledBackground, true);
    auto *header = new QHBoxLayout(headerBar);
    header->setContentsMargins(8, Theme::px(6), 8, Theme::px(6));
    m_newLabel->setObjectName(QStringLiteral("newValue"));
    m_newLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    header->addWidget(m_currentLabel, 1);
    header->addWidget(m_newLabel, 1);
    root->addWidget(headerBar);

    // Key grid: a phone-style numpad plus edit/confirm keys down the right.
    auto *keys = new QWidget(this);
    auto *grid = new QGridLayout(keys);
    grid->setContentsMargins(4, 4, 4, 4);
    grid->setSpacing(Theme::px(3));
    const char *digits[4][3] = {
        {"7", "8", "9"}, {"4", "5", "6"}, {"1", "2", "3"}, {"", "0", "."}};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 3; ++c) {
            if (!*digits[r][c])
                continue;
            const QString label = QString::fromLatin1(digits[r][c]);
            QPushButton *key = makeKey(label);
            grid->addWidget(key, r, c);
            if (label == QLatin1String("."))
                m_dotKey = key;
            connect(key, &QPushButton::clicked, this,
                    [this, label] { appendText(label); });
        }

    QPushButton *backKey = makeKey(tr("DEL"));
    QPushButton *clearKey = makeKey(QStringLiteral("C"));
    m_signKey = makeKey(QStringLiteral("±"));
    auto *cancel = makeKey(tr("CANCEL"));
    cancel->setObjectName("cancelKey");
    m_doneKey = makeKey(tr("OK"));
    Theme::setRole(m_doneKey, "primary");
    Theme::setRole(clearKey, "danger");
    connect(backKey, &QPushButton::clicked, this, &NumpadOverlay::backspace);
    connect(clearKey, &QPushButton::clicked, this, &NumpadOverlay::clearInput);
    connect(m_signKey, &QPushButton::clicked, this, &NumpadOverlay::toggleSign);
    connect(cancel, &QPushButton::clicked, this, &NumpadOverlay::detach);
    connect(m_doneKey, &QPushButton::clicked, this, &NumpadOverlay::commit);
    grid->addWidget(cancel, 3, 0);
    grid->addWidget(backKey, 0, 3);
    grid->addWidget(clearKey, 1, 3);
    grid->addWidget(m_signKey, 2, 3);
    grid->addWidget(m_doneKey, 3, 3);

    // Even, expanding cells so the keys stay large and tappable.
    for (int c = 0; c < 4; ++c)
        grid->setColumnStretch(c, 1);
    for (int r = 0; r < 4; ++r)
        grid->setRowStretch(r, 1);
    root->addWidget(keys, 1);

    hide();
    qApp->installEventFilter(this);
}

QPushButton *NumpadOverlay::makeKey(const QString &label)
{
    auto *key = new QPushButton(label, this);
    key->setFocusPolicy(Qt::NoFocus);
    key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    return key;
}

QAbstractSpinBox *NumpadOverlay::resolveTarget(QObject *obj) const
{
    auto *w = qobject_cast<QWidget *>(obj);
    if (!w || !m_host->isAncestorOf(w))
        return nullptr;
    // A spin box focuses its internal line edit; edit the spin box behind it.
    if (qobject_cast<QLineEdit *>(w)) {
        if (auto *box = qobject_cast<QAbstractSpinBox *>(w->parentWidget()))
            return box;
        return nullptr; // a standalone text field: not ours to drive
    }
    return qobject_cast<QAbstractSpinBox *>(w);
}

bool NumpadOverlay::eventFilter(QObject *obj, QEvent *event)
{
    switch (event->type()) {
    case QEvent::FocusIn: {
        // Only pop the pad open when the user actually reaches for a field
        // (tap, tab or shortcut). Focus a widget gets just because its screen
        // was shown or the window (re)activated must not open the pad — that is
        // what made the pad appear by default on a program's first entry.
        const auto reason = static_cast<QFocusEvent *>(event)->reason();
        const bool userDriven =
            reason == Qt::MouseFocusReason || reason == Qt::TabFocusReason ||
            reason == Qt::BacktabFocusReason || reason == Qt::ShortcutFocusReason;
        if (QAbstractSpinBox *box = userDriven ? resolveTarget(obj) : nullptr) {
            if (box->isEnabled() && !box->isReadOnly())
                attachTo(box);
        } else if (isVisible()) {
            // Focus moved to some other real widget we don't drive: dismiss the
            // pad. Ignore focus events targeting non-widget objects (e.g. the
            // QStyle or the backing QWindow), which fire as a side effect of
            // showing the pad and must not tear it back down.
            auto *w = qobject_cast<QWidget *>(obj);
            if (w && !isAncestorOf(w))
                detach();
        }
        break;
    }
    case QEvent::MouseButtonPress: {
        auto *w = qobject_cast<QWidget *>(obj);
        if (!w || w == this || isAncestorOf(w))
            break;
        // A step button can focus the box before the mouse press arrives.
        // Leave those buttons free to step without opening a draft.
        auto *box = resolveTarget(w);
        if (box && box->isEnabled() && !box->isReadOnly()) {
            auto *editor = box->findChild<QLineEdit *>();
            const auto pos = w->mapTo(box, static_cast<QMouseEvent *>(event)->pos());
            if (editor && editor->geometry().contains(pos)) {
                if (m_target != box)
                    attachTo(box);
                break;
            }
        }
        if (isVisible()) {
            detach();
            // A tap to dismiss a draft must not also send a remote signal.
            if (w->property("dismissKeypadFirst").toBool())
                return true;
        }
        break;
    }
    case QEvent::KeyPress: {
        if (!m_target || resolveTarget(obj) != m_target)
            break;
        auto *key = static_cast<QKeyEvent *>(event);
        switch (key->key()) {
        case Qt::Key_Escape: detach(); break;
        case Qt::Key_Enter:
        case Qt::Key_Return: commit(); break;
        case Qt::Key_Backspace: backspace(); break;
        case Qt::Key_Delete: clearInput(); break;
        case Qt::Key_Minus: toggleSign(); break;
        case Qt::Key_Period:
        case Qt::Key_Comma: appendText("."); break;
        default:
            if (key->key() < Qt::Key_0 || key->key() > Qt::Key_9)
                return false;
            appendText(QString::number(key->key() - Qt::Key_0));
        }
        return true;
    }
    case QEvent::Hide:
    case QEvent::EnabledChange:
        if (obj == m_target && (event->type() == QEvent::Hide || !m_target->isEnabled()))
            detach();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(obj, event);
}

void NumpadOverlay::attachTo(QAbstractSpinBox *target)
{
    if (auto *d = qobject_cast<QDoubleSpinBox *>(target)) {
        m_minimum = d->minimum();
        m_maximum = d->maximum();
        m_decimals = d->decimals();
    } else if (auto *i = qobject_cast<QSpinBox *>(target)) {
        m_minimum = i->minimum();
        m_maximum = i->maximum();
        m_decimals = 0;
    } else {
        return;
    }
    m_target = target;
    m_buffer = plainValue(target);
    m_replace = true;
    m_originalDisplay = target->text();
    m_signKey->setEnabled(m_minimum < 0 && m_maximum > 0);
    updateDisplay();
    reposition();
    show();
    raise();
}

void NumpadOverlay::detach()
{
    auto target = m_target;
    m_target = nullptr;
    hide();
    if (target)
        target->clearFocus();
}

void NumpadOverlay::appendText(const QString &text)
{
    if (!m_target || (text == "." && !m_dotKey->isEnabled()))
        return;
    if (m_replace)
        clearInput();
    if (text == ".") {
        if (m_buffer.isEmpty() || m_buffer == "-")
            m_buffer += '0';
    } else {
        const auto dot = m_buffer.indexOf('.');
        if (dot >= 0 && m_buffer.size() - dot > m_decimals)
            return;
    }
    if (m_buffer.size() < 16)
        m_buffer += text;
    updateDisplay();
}

void NumpadOverlay::backspace()
{
    if (!m_target || m_buffer.isEmpty())
        return;
    m_replace = false;
    if (m_buffer != "-" || m_maximum > 0)
        m_buffer.chop(1);
    updateDisplay();
}

void NumpadOverlay::clearInput()
{
    m_replace = false;
    m_buffer = m_maximum <= 0 ? "-" : "";
    updateDisplay();
}

void NumpadOverlay::toggleSign()
{
    if (!m_target || !m_signKey->isEnabled())
        return;
    if (m_replace)
        clearInput();
    if (m_buffer.startsWith('-'))
        m_buffer.remove(0, 1);
    else
        m_buffer.prepend('-');
    updateDisplay();
}

void NumpadOverlay::commit()
{
    if (!m_target || !m_doneKey->isEnabled())
        return;
    const double value = m_buffer.toDouble();
    if (auto *d = qobject_cast<QDoubleSpinBox *>(m_target.data()))
        d->setValue(value);
    else if (auto *i = qobject_cast<QSpinBox *>(m_target.data()))
        i->setValue(qRound(value));
    detach();
}

void NumpadOverlay::updateDisplay()
{
    bool parsed = false;
    const double value = m_buffer.toDouble(&parsed);
    const bool valid = parsed && value >= m_minimum && value <= m_maximum;
    m_doneKey->setEnabled(valid);
    m_dotKey->setEnabled(m_decimals > 0 && (m_replace || !m_buffer.contains('.')));
    Theme::setRole(m_newLabel, valid ? "value" : "invalid");
    m_currentLabel->setText(valid ? m_originalDisplay :
        tr("%1 to %2").arg(m_minimum).arg(m_maximum));
    QString shown = m_buffer.isEmpty() ? QStringLiteral("—") : m_buffer;
    if (auto *d = qobject_cast<QDoubleSpinBox *>(m_target.data()))
        shown = d->prefix() + shown + d->suffix();
    else if (auto *i = qobject_cast<QSpinBox *>(m_target.data()))
        shown = i->prefix() + shown + i->suffix();
    m_newLabel->setText(m_newLabel->fontMetrics().elidedText(
        shown, Qt::ElideLeft, m_host->width() / 2 - 15));
}

void NumpadOverlay::reposition()
{
    const int h = static_cast<int>(m_host->height() * kHeightFraction);
    const int bottom = m_target->mapTo(m_host, m_target->rect().bottomLeft()).y();
    const int y = bottom < m_host->height() - h ? m_host->height() - h : 0;
    setGeometry(0, y, m_host->width(), h);
}

void NumpadOverlay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    Motion::slideIn(this, y() ? 40 : -40);
}

} // namespace duality
