#include "ui/programs/InfoProgram.h"

#include "core/Version.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"
#include "ui/panels/ProgramLayout.h"

#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

namespace duality {

namespace {
constexpr const char *kRepositoryUrl =
    "https://github.com/Forsrobin/DualityRF";

QLabel *makeHeading(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    Theme::setRole(label, "section");
    return label;
}

QLabel *makeBody(const QString &html, QWidget *parent)
{
    auto *label = new QLabel(html, parent);
    label->setWordWrap(true);
    label->setTextFormat(Qt::RichText);
    label->setOpenExternalLinks(true);
    label->setTextInteractionFlags(Qt::TextBrowserInteraction);
    return label;
}

QString link(const QString &url, const QString &text)
{
    return QStringLiteral("<a href=\"%1\" style=\"color:%3;\">%2</a>")
        .arg(url, text, Theme::rx.name());
}
} // namespace

InfoProgram::InfoProgram(QWidget *parent)
    : QWidget(parent)
{
    auto *content = new QWidget;
    auto *column = new QVBoxLayout(content);
    column->setSpacing(6);
    column->setContentsMargins(12, 12, 12, 12);

    auto *banner = new QLabel(content);
    banner->setPixmap(Art::banner().scaledToWidth(Theme::px(282), Qt::SmoothTransformation));
    column->addWidget(banner, 0, Qt::AlignHCenter);
    column->addWidget(makeHeading(tr("DUALITY RF   /   v%1").arg(QLatin1String(kVersion)), content));
    column->addWidget(makeBody(
        tr("Record, view and replay IQ samples from SoapySDR radios such as "
           "RTL-SDR, HackRF, ADALM-PLUTO, LimeSDR and bladeRF. "
           "Recordings and metadata stay on this device."), content));

    column->addWidget(makeHeading(tr("HIGHLIGHTS"), content));
    column->addWidget(makeBody(
        tr("&bull; Live FFT spectrum and waterfall, processed off the UI "
           "thread<br>"
           "&bull; Manual and auto-triggered capture with per-"
           "transmission segments<br>"
           "&bull; Optional concurrent TX (noise, CW, offset sine or custom "
           "IQ) while capturing<br>"
           "&bull; Structured sessions with metadata and an FFT cache<br>"
           "&bull; Playback of any recording through a selected "
           "transmitter<br>"
           "&bull; A/B debug workspace: overlaid FFTs, offline waterfall and "
           "signal measurements"),
        content));

    column->addWidget(makeHeading(tr("PROJECT INFO"), content));
    column->addWidget(makeBody(
        tr("Built with Qt %1, C++20, SoapySDR and FFTW.<br>"
           "%2")
            .arg(QLatin1String(qVersion()),
                 link(QLatin1String(kRepositoryUrl),
                      tr("Source on GitHub"))),
        content));

    column->addWidget(makeHeading(tr("CONTRIBUTING"), content));
    column->addWidget(makeBody(
        tr("Contributions are welcome — bug reports, hardware compatibility "
           "notes, features and documentation alike.<br><br>"
           "&bull; Report bugs or request features at %1<br>"
           "&bull; To contribute, fork the repository, create a feature "
           "branch, and open a pull request<br>"
           "&bull; Build instructions and the development environment are "
           "described in the %2<br>"
           "&bull; Design documents live in the repository under "
           "<i>docs/</i>")
            .arg(link(QLatin1String(kRepositoryUrl) + QLatin1String("/issues"),
                      tr("issue tracker")),
                 link(QLatin1String(kRepositoryUrl) +
                          QLatin1String("#getting-started"),
                      tr("README"))),
        content));

    column->addStretch(1);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(ProgramLayout::scroll(content));
}

} // namespace duality
