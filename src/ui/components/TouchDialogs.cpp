#include "ui/components/TouchDialogs.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QDialog>
#include <QFileSystemModel>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QScroller>
#include <QVBoxLayout>

namespace duality::TouchDialogs {
namespace {

// Keep the dialog inside the portrait window even on a desktop compositor.
class Sheet : public QDialog {
public:
    Sheet(QWidget *parent, const QString &title, const QString &action)
        : QDialog(parent->window(), Qt::Dialog | Qt::FramelessWindowHint),
          content(new QVBoxLayout), acceptButton(new QPushButton(action, this))
    {
        setWindowTitle(title);
        setObjectName(QStringLiteral("touchDialog"));
        setFixedWidth(Theme::kDialogWidth);
        auto *root = new QVBoxLayout(this);
        auto *heading = new QLabel(title, this);
        Theme::setRole(heading, "section");
        root->addWidget(heading);
        root->addLayout(content, 1);
        auto *row = new QHBoxLayout;
        auto *cancel = new QPushButton(tr("CANCEL"), this);
        cancel->setDefault(true);
        acceptButton->setAutoDefault(false);
        row->addWidget(cancel, 1);
        row->addWidget(acceptButton, 1);
        root->addLayout(row);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
        connect(acceptButton, &QPushButton::clicked, this, &QDialog::accept);
    }

    QVBoxLayout *content;
    QPushButton *acceptButton;
};
} // namespace

bool editText(QLineEdit *field, const QString &title)
{
    Sheet sheet(field, title, QObject::tr("OK"));
    Theme::setRole(sheet.acceptButton, "primary");
    auto *edit = new QLineEdit(field->text(), &sheet);
    edit->setMaxLength(field->maxLength());
    edit->setClearButtonEnabled(true);
    sheet.content->addWidget(edit);
    auto *keys = new QGridLayout;
    keys->setSpacing(Theme::px(3));
    sheet.content->addLayout(keys);
    const auto key = [&](const QString &text, int row, int col, int span = 1) {
        auto *b = new QPushButton(text, &sheet);
        b->setFocusPolicy(Qt::NoFocus);
        b->setAutoDefault(false);
        b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        keys->addWidget(b, row, col, 1, span);
        return b;
    };
    // Only offer characters supported by the Morse encoder.
    const QString chars = QStringLiteral("ABCDEFGHIJKLMNOPQRSTUVWXYZ.,1234567890?/@=+-");
    for (int i = 0; i < chars.size(); ++i) {
        const QString letter(chars[i]);
        QObject::connect(key(letter, i / 7, i % 7), &QPushButton::clicked,
                         edit, [edit, letter] { edit->insert(letter); });
    }
    QObject::connect(key(QObject::tr("SPACE"), 6, 2, 3), &QPushButton::clicked,
                     edit, [edit] { edit->insert(" "); });
    auto *del = key(QObject::tr("DEL"), 6, 5, 2);
    del->setAutoRepeat(true);
    QObject::connect(del, &QPushButton::clicked, edit, &QLineEdit::backspace);
    edit->setFocus();
    edit->selectAll();
    if (sheet.exec() != QDialog::Accepted)
        return false;
    field->setText(edit->text());
    return true;
}

bool editRxCorrections(QWidget *parent, RxCorrections &settings)
{
    Sheet sheet(parent, QObject::tr("RX CORRECTIONS"), QObject::tr("SAVE"));
    Theme::setRole(sheet.acceptButton, "primary");
    const auto note = [&](const QString &text) {
        auto *label = new QLabel(text, &sheet);
        label->setWordWrap(true);
        Theme::setRole(label, "muted");
        sheet.content->addWidget(label);
    };
    const auto option = [&](const QString &title, bool enabled, const QString &hint) {
        auto *box = new QCheckBox(title, &sheet);
        box->setMinimumHeight(34);
        box->setChecked(enabled);
        sheet.content->addWidget(box);
        note(hint);
        return box;
    };
    auto *dc = option(QObject::tr("Remove DC offset"), settings.removeDc,
                      QObject::tr("Suppress the spike at the tuner centre."));
    auto *iq = option(QObject::tr("Balance I/Q"), settings.balanceIq,
                      QObject::tr("Reduce mirrored signals caused by gain or phase mismatch."));
    auto *offset = option(QObject::tr("Offset tuning"), settings.offsetTuning,
                          QObject::tr("Protect signals at the centre by shifting the tuner. "
                                      "The outer edges of the span roll off."));
    sheet.content->addSpacing(6);
    note(QObject::tr("Applies to all receivers and recordings on next start. "
                     "Switch all three off for uncorrected IQ."));
    if (sheet.exec() != QDialog::Accepted)
        return false;
    settings = {dc->isChecked(), iq->isChecked(), offset->isChecked()};
    return true;
}

static bool confirm(QWidget *parent, const QString &title, const QString &message,
                    const QString &action)
{
    Sheet sheet(parent, title, action);
    Theme::setRole(sheet.acceptButton, "danger");
    auto *text = new QLabel(message, &sheet);
    text->setTextFormat(Qt::PlainText);
    text->setWordWrap(true);
    text->setMinimumHeight(72);
    sheet.content->addWidget(text);
    return sheet.exec() == QDialog::Accepted;
}

bool confirmDelete(QWidget *parent, const QString &title, const QString &message)
{
    return confirm(parent, title, message, QObject::tr("DELETE"));
}

bool confirmReplace(QWidget *parent, const QString &message)
{
    return confirm(parent, QObject::tr("REPLACE SIGNAL"), message, QObject::tr("REPLACE"));
}

QString chooseIqFile(QWidget *parent, const QString &currentPath)
{
    Sheet sheet(parent, QObject::tr("SELECT IQ FILE"), QObject::tr("OPEN"));
    sheet.setFixedHeight(Theme::kDialogHeight);
    Theme::setRole(sheet.acceptButton, "primary");
    sheet.acceptButton->setEnabled(false);

    auto *nav = new QHBoxLayout;
    auto *up = new QPushButton(QObject::tr("UP"), &sheet);
    auto *home = new QPushButton(QObject::tr("HOME"), &sheet);
    auto *all = new QPushButton(QObject::tr("ALL FILES"), &sheet);
    all->setCheckable(true);
    for (auto *key : {up, home, all})
        nav->addWidget(key);
    sheet.content->addLayout(nav);
    auto *location = new QLabel(&sheet);
    location->setTextFormat(Qt::PlainText);
    Theme::setRole(location, "muted");
    sheet.content->addWidget(location);

    // QFileSystemModel delivers directory entries in the background.
    auto *model = new QFileSystemModel(&sheet);
    model->setReadOnly(true);
    const auto filters = QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot;
    model->setFilter(filters);
    model->setNameFilterDisables(false);
    model->setOption(QFileSystemModel::DontUseCustomDirectoryIcons);
    const QStringList iqFilters{"*.iq", "*.C16", "*.c16", "*.cf32"};
    model->setNameFilters(iqFilters);
    auto *files = new QListView(&sheet);
    files->setObjectName(QStringLiteral("touchFiles"));
    files->setModel(model);
    files->setAlternatingRowColors(true);
    files->setUniformItemSizes(true);
    files->setTextElideMode(Qt::ElideMiddle);
    files->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    files->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    QScroller::grabGesture(files->viewport(), QScroller::TouchGesture);
    sheet.content->addWidget(files, 1);
    auto *selection = new QLabel(&sheet);
    selection->setTextFormat(Qt::PlainText);
    sheet.content->addWidget(selection);

    const auto select = [=, open = sheet.acceptButton](const QModelIndex &index) {
        const auto info = model->fileInfo(index);
        const bool valid = index.isValid() && info.isFile() && info.isReadable();
        selection->setText(valid ? selection->fontMetrics().elidedText(info.fileName(), Qt::ElideMiddle, Theme::kDialogWidth - 34)
                                 : QObject::tr("Select a file"));
        open->setEnabled(valid);
    };
    const auto navigate = [=](const QDir &dir) {
        files->setRootIndex(model->setRootPath(dir.absolutePath()));
        files->setCurrentIndex({});
        select({});
        up->setEnabled(!dir.isRoot());
        location->setText(location->fontMetrics().elidedText(dir.absolutePath(), Qt::ElideLeft, Theme::kDialogWidth - 34));
    };
    QObject::connect(files->selectionModel(), &QItemSelectionModel::currentChanged, &sheet, select);
    QObject::connect(files, &QListView::clicked, &sheet, [=](const QModelIndex &index) {
        if (model->isDir(index))
            navigate(QDir(model->filePath(index)));
    });
    QObject::connect(home, &QPushButton::clicked, &sheet, [=] { navigate(QDir::home()); });
    QObject::connect(up, &QPushButton::clicked, &sheet, [=] {
        auto dir = model->rootDirectory();
        if (dir.cdUp())
            navigate(dir);
    });
    QObject::connect(all, &QPushButton::toggled, &sheet, [=](bool enabled) {
        // Include hidden directories so XDG data folders remain accessible.
        model->setFilter(enabled ? filters | QDir::Hidden : filters);
        model->setNameFilters(enabled ? QStringList{"*"} : iqFilters);
        navigate(model->rootDirectory());
    });
    const QFileInfo current(currentPath);
    navigate(current.exists() ? current.absoluteDir() : QDir::current());
    if (sheet.exec() == QDialog::Accepted && files->currentIndex().isValid()) {
        const auto info = model->fileInfo(files->currentIndex());
        if (info.isFile() && info.isReadable())
            return info.absoluteFilePath();
    }
    return {};
}

} // namespace duality::TouchDialogs
