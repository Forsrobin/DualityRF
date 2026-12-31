#include "ui/components/ProgramInfo.h"

#include "ui/Theme.h"
#include "ui/components/Artwork.h"
#include "ui/panels/ProgramLayout.h"

#include <QDialog>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

namespace duality {

ProgramInfo::ProgramInfo(QWidget *parent) : QToolButton(parent) {
  setIcon(Art::icon(Art::Glyph::About, Theme::px(18), Theme::accent));
  setIconSize(QSize(Theme::px(18), Theme::px(18)));
  setCursor(Qt::PointingHandCursor);
  setToolTip(tr("About this program"));
  setAccessibleName(toolTip());
  const int side = Theme::kSpi ? 30 : 48;
  setFixedSize(side, side);
  hide();
  connect(this, &QToolButton::clicked, this, &ProgramInfo::openDialog);
}

void ProgramInfo::setInfo(const QString &title, const QString &body) {
  m_title = title;
  m_body = body;
  setVisible(!body.isEmpty());
}

void ProgramInfo::openDialog() {
  if (m_body.isEmpty())
    return;

  // Frameless modal sized to sit inside the fixed portrait popout, centered on
  // the window. The global stylesheet already themes the scroll area/bars.
  QDialog dlg(window());
  dlg.setModal(true);
  dlg.setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
  dlg.setFixedSize(Theme::kDialogWidth, Theme::kDialogHeight);
  dlg.setObjectName(QStringLiteral("programHelp"));

  auto *root = new QVBoxLayout(&dlg);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  auto *header = new QWidget(&dlg);
  header->setObjectName(QStringLiteral("infoHeader"));
  header->setFixedHeight(Theme::px(42));
  auto *headerRow = new QHBoxLayout(header);
  headerRow->setContentsMargins(8, 2, 4, 2);
  auto *heading = new QLabel(m_title, header);
  headerRow->addWidget(heading);
  headerRow->addStretch(1);
  auto *close = new QToolButton(header);
  close->setText(QStringLiteral("×"));
  close->setCursor(Qt::PointingHandCursor);
  close->setAccessibleName(tr("Close"));
  close->setFixedSize(Theme::px(34), Theme::px(32));
  connect(close, &QToolButton::clicked, &dlg, &QDialog::accept);
  headerRow->addWidget(close);
  root->addWidget(header);

  // Scrollable body: rich text that wraps and grows; the scroll bar appears
  // only when the content overflows.
  auto *body = new QLabel(m_body);
  body->setObjectName(QStringLiteral("helpBody"));
  body->setTextFormat(Qt::RichText);
  body->setWordWrap(true);
  body->setAlignment(Qt::AlignTop | Qt::AlignLeft);
  body->setTextInteractionFlags(Qt::TextSelectableByMouse);
  body->setContentsMargins(10, 10, 10, 10);
  root->addWidget(ProgramLayout::scroll(body), 1);

  dlg.exec();
}

} // namespace duality
