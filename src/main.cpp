#include "core/Version.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("DualityRF"));
    // Also becomes the Wayland app_id, so a compositor rule can target the
    // popout, e.g. Hyprland: windowrulev2 = float, class:^(DualityRF)$
    QApplication::setApplicationName(duality::kAppName);
    QApplication::setApplicationVersion(duality::kVersion);
    duality::Theme::apply(app);
    QApplication::setWindowIcon(QIcon(duality::Art::appIcon()));

    // The first page animates independently of device discovery.
    duality::MainWindow window;

    // --kiosk: for unattended appliance boots (e.g. the Pi autostart entry),
    // stay above the desktop panel/notifications instead of windowed.
    if (app.arguments().contains(QStringLiteral("--kiosk"))) {
        window.setWindowFlag(Qt::WindowStaysOnTopHint, true);
        window.showFullScreen();
    } else {
        window.show();
    }
    return app.exec();
}
