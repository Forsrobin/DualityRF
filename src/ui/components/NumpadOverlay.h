#pragma once

#include <QPointer>
#include <QWidget>

class QLabel;
class QPushButton;
class QAbstractSpinBox;

namespace duality {

// A draft numeric edit stays separate from the live radio settings until OK.
// The pad docks opposite the field and its buttons leave focus on the field.
class NumpadOverlay : public QWidget {
    Q_OBJECT
public:
    explicit NumpadOverlay(QWidget *host);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    // Resolve the editable spin box behind a freshly focused object, or nullptr
    // if it is not a numeric field we drive (also unwraps a spin box's internal
    // line edit).
    QAbstractSpinBox *resolveTarget(QObject *obj) const;

    void attachTo(QAbstractSpinBox *target);
    void detach();

    void appendText(const QString &text); // a digit or decimal separator
    void backspace();
    void clearInput();
    void toggleSign();

    void commit();
    void updateDisplay(); // refresh the current / new header labels
    void reposition();

    QPushButton *makeKey(const QString &label);

    QWidget *m_host;                     // window we overlay
    QPointer<QAbstractSpinBox> m_target; // field being edited, if any
    QString m_buffer;                    // edit text, '.' as the decimal point
    QString m_originalDisplay;           // field's shown text when editing began

    QLabel *m_currentLabel;
    QLabel *m_newLabel;
    double m_minimum = 0;
    double m_maximum = 0;
    int m_decimals = 0;
    bool m_replace = true;

    QPushButton *m_dotKey;
    QPushButton *m_doneKey;
    QPushButton *m_signKey; // enabled only when the field allows negatives
};

} // namespace duality
