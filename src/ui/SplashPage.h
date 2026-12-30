#pragma once

#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>

namespace duality {

class SplashPage : public QWidget {
    Q_OBJECT
public:
    explicit SplashPage(QWidget *parent = nullptr);

signals:
    void finished();

protected:
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;
    void paintEvent(QPaintEvent *) override;

private:
    QPixmap m_scene;
    QPixmap m_wordmark;
    QVariantAnimation m_boot;
};

} // namespace duality
