#include "storage/IqFileWriter.h"
#include "storage/SessionStore.h"
#include "ui/HomePage.h"
#include "ui/MainWindow.h"
#include "ui/ProgramScreen.h"
#include "ui/SplashPage.h"
#include "ui/Theme.h"
#include "ui/components/DeviceBadge.h"
#include "ui/components/NumpadOverlay.h"
#include "ui/components/TouchDialogs.h"
#include "ui/panels/CaptureControlPanel.h"
#include "ui/panels/CapturePanel.h"
#include "ui/panels/PlaybackPanel.h"
#include "ui/panels/SessionList.h"
#include "ui/programs/CaptureProgram.h"
#include "ui/programs/DevicesProgram.h"
#include "ui/programs/SessionsProgram.h"
#include "ui/widgets/WaterfallWidget.h"

#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileSystemModel>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QThread>
#include <QTimer>

using namespace duality;

namespace {
QAbstractButton *button(QWidget *parent, const QString &text)
{
    for (auto *b : parent->findChildren<QAbstractButton *>())
        if (b->text() == text && b->isVisible())
            return b;
    return nullptr;
}

void tap(QWidget *widget, QPoint position = {})
{
    QVERIFY(widget);
    QVERIFY(widget->isVisible());
    if (position.isNull()) {
        QTest::mouseClick(widget, Qt::LeftButton);
    } else {
        // Let Qt pick the control at the screen position, as it does for the stylus.
        auto *window = widget->window();
        QTest::mouseClick(window->windowHandle(), Qt::LeftButton, Qt::NoModifier,
                          widget->mapTo(window, position));
    }
    QTest::qWait(200); // let the outgoing page finish animating
}

void checkWidth(QWidget *page)
{
    for (auto *area : page->findChildren<QScrollArea *>()) {
        if (area->isVisible())
            QCOMPARE(area->horizontalScrollBar()->maximum(), 0);
    }
}
} // namespace

class UiTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_data.isValid());
        qputenv("XDG_DATA_HOME", m_data.path().toUtf8());
        qputenv("XDG_CONFIG_HOME", m_data.path().toUtf8());
        QApplication::setOrganizationName("DualityTests");
        QApplication::setApplicationName("DualityTests");
        Theme::apply(*qApp);
    }

    void sessionsDoNotOverwrite()
    {
        SessionStore store(m_data.filePath("storage"));
        auto first = store.createSession();
        QVERIFY(first);
        RecordingMetadata meta;
        meta.file = "recording_001.iq";
        first->addRecording(meta);
        for (int i = 0; i < 3; ++i) {
            auto next = store.createSession();
            QVERIFY(next);
            QVERIFY(next->dir() != first->dir());
        }
        QCOMPARE(store.listSessionDirs().size(), 4);
        QCOMPARE(Session::load(first->dir())->recordings().size(), 1);
    }

    void offlineAnalysis()
    {
        SessionStore store(m_data.filePath("offline"));
        auto session = store.createSession();
        QVERIFY(session);
        RecordingMetadata meta;
        meta.sampleRateHz = 1e6;
        meta.frequencyHz = 100e6;
        meta.file = "recording_001.iq";
        QFile file(session->recordingPath(meta));
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(QByteArray(4096 * 4 * 3, '\0')), 4096 * 4 * 3);
        file.close();
        session->addRecording(meta);
        RecordingAnalyzer analyzer;
        int replies = 0;
        connect(&analyzer, &RecordingAnalyzer::comparisonReady, this,
                [&](const RecordingAnalysis &a, const RecordingAnalysis &b,
                    const QVector<QVector<float>> &rows) {
                    QCOMPARE(QThread::currentThread(), qApp->thread());
                    QCOMPARE(a.spectrumDb.size(), 4096);
                    QCOMPARE(a.spectrumDb, b.spectrumDb);
                    QCOMPARE(rows.size(), 3);
                    ++replies;
                });
        analyzer.cacheRecording(*session, meta);
        analyzer.compare(*session, 0, 0);
        analyzer.cancelComparison();
        analyzer.compare(*session, 0, 0);
        QTRY_COMPARE(replies, 1);
        QVERIFY(session->fftCache().lookup(meta.file).has_value());
        QFile cache(session->dir() + "/fft.cache");
        QVERIFY(cache.resize(12));
        QVERIFY(!session->fftCache().lookup(meta.file).has_value());
    }

    void recordingWaveforms()
    {
        SessionStore store(m_data.filePath("waveforms"));
        auto session = store.createSession();
        QVERIFY(session);
        RecordingMetadata meta;
        meta.frequencyHz = 433.8e6;
        meta.sampleRateHz = 1e6;
        meta.durationSec = 2.7;
        meta.file = "recording_001.iq";
        IqFileWriter writer(session->recordingPath(meta));
        const Complex pulse[] = {{}, {0, 0.5f}, {}, {0.25f, 0}};
        QVERIFY(writer.write(pulse));
        QVERIFY(writer.finalize());
        session->addRecording(meta);

        meta.format = SampleFormat::Cf32;
        meta.file = "recording_002.iq";
        QFile capture(session->recordingPath(meta));
        QVERIFY(capture.open(QIODevice::WriteOnly));
        // A sparse file larger than the preview budget with a pulse at the very end.
        QVERIFY(capture.seek(1000000 * sizeof(Complex)));
        const Complex tail(0, 1);
        QCOMPARE(capture.write(reinterpret_cast<const char *>(&tail), sizeof(tail)), 8);
        capture.close();
        session->addRecording(meta);
        for (int i = 3; i <= 5; ++i) {
            meta.file = QString("recording_00%1.iq").arg(i);
            QFile empty(session->recordingPath(meta));
            QVERIFY(empty.open(QIODevice::WriteOnly));
            session->addRecording(meta);
        }

        RecordingAnalyzer analyzer;
        QSignalSpy previews(&analyzer, &RecordingAnalyzer::waveformReady);
        SessionsProgram page(&store, &analyzer);
        page.setFixedSize(320, 420);
        page.show();
        // An obsolete request must never populate the newly opened list.
        analyzer.requestWaveform(*session, 4);
        page.openSession(session->dir());
        auto *list = page.findChild<QListWidget *>("recordings");
        QVERIFY(list);
        QTRY_COMPARE(previews.size(), 3);
        QCOMPARE(previews[0][0].toInt(), 0);
        QCOMPARE(previews[0][1].value<QVector<float>>(), QVector<float>({0, 1, 0, 0.5f}));
        const auto longClip = previews[1][1].value<QVector<float>>();
        QVERIFY(!longClip.isEmpty());
        QCOMPARE(longClip.first(), 0.f);
        QCOMPARE(longClip.last(), 1.f);
        QVERIFY(previews[2][1].value<QVector<float>>().isEmpty());
        QCOMPARE(list->height(), 140);
        QVERIFY(!page.playbackPanel()->isVisible());
        const QRect row = list->visualItemRect(list->item(0));
        QCOMPARE(row.height(), list->fontMetrics().height() * 2 + 16);
        const auto image = list->viewport()->grab().toImage();
        int tracePixels = 0;
        for (int x = row.right() - 72; x < row.right(); ++x)
            if (image.pixelColor(x, row.center().y() - 6) == Theme::rx)
                ++tracePixels;
        QVERIFY(tracePixels > 0);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier,
                          QPoint(row.right() - 20, row.center().y()));
        QCOMPARE(page.playbackPanel()->recordingMetadata().file, "recording_001.iq");
        QTRY_COMPARE(list->height(), 140); // allow the outer scroll area to relayout
        checkWidth(&page);
        list->verticalScrollBar()->setValue(list->verticalScrollBar()->maximum());
        QTRY_COMPARE(previews.last()[0].toInt(), 4);
        list->verticalScrollBar()->setValue(0);
        QCOMPARE(previews.size(), 5);
    }

    void waterfall()
    {
        WaterfallWidget view;
        view.resize(320, 512);
        // Distinguish the two ends of the buffer and both sides of the wrap.
        for (int row = 0; row < 513; ++row)
            view.addRow({float(-100 + row % 90)});
        const auto image = view.grab().toImage();
        for (int y : {0, 1, 200, 511}) {
            const float db = -100 + (512 - y) % 90;
            QCOMPARE(image.pixel(0, y), Theme::spectrumColor(Theme::normalizeDb(db)));
        }
        QVector<float> narrow(4096, -110.f);
        narrow[7] = 0.f;
        view.setRows({narrow});
        const auto peak = view.grab().toImage();
        QCOMPARE(peak.pixel(0, 0), Theme::spectrumColor(1));
        QCOMPARE(peak.pixel(1, 0), Theme::spectrumColor(0));
    }

    void filePicker()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        QFile iq(folder.filePath("sample.C16"));
        QVERIFY(iq.open(QIODevice::WriteOnly));
        iq.close();
        QFile txt(folder.filePath("sample.TXT"));
        QVERIFY(txt.open(QIODevice::WriteOnly));
        txt.close();
        QWidget host;
        host.setFixedSize(320, 480);
        host.show();
        QTimer::singleShot(0, &host, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QTimer::singleShot(5000, dialog, &QDialog::reject);
            QCOMPARE(dialog->size(), QSize(300, 440));
            auto *view = dialog->findChild<QListView *>("touchFiles");
            auto *model = dialog->findChild<QFileSystemModel *>();
            QVERIFY(view && model);
            QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(view->rootIndex()), 1, 1500);
            auto *open = button(dialog, "OPEN");
            QVERIFY(open && !open->isEnabled());
            tap(button(dialog, "ALL FILES"));
            QTRY_COMPARE_WITH_TIMEOUT(model->rowCount(view->rootIndex()), 2, 1500);
            const auto index = model->index(iq.fileName());
            QVERIFY(index.isValid());
            QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier,
                              view->visualRect(index).center());
            QVERIFY(open->isEnabled());
            open->click();
        });
        QCOMPARE(TouchDialogs::chooseIqFile(&host, iq.fileName()), iq.fileName());
    }

    void autoCaptureDelay()
    {
        QSettings prefs;
        const auto fobKey = QStringLiteral("capture/hangTimeMs");
        const auto captureKey = QStringLiteral("captureProg/hangTimeMs");
        QCOMPARE(CapturePanel().hangTimeMs(), 250.);
        QCOMPARE(CaptureControlPanel().hangTimeMs(), 250.);
        prefs.setValue(fobKey, 350);
        prefs.setValue(captureKey, 700);
        QCOMPARE(CapturePanel().hangTimeMs(), 350.);
        QCOMPARE(CaptureControlPanel().hangTimeMs(), 700.);
        prefs.remove(fobKey);
        prefs.remove(captureKey);
    }

    void receiverSettings()
    {
        DeviceManager manager;
        DevicesProgram page(&manager);
        page.setFixedSize(320, 400);
        page.show();
        auto *open = page.findChild<QPushButton *>("rxCorrections");
        QVERIFY(open);
        QVERIFY(page.rxCorrections().removeDc);
        QVERIFY(!page.rxCorrections().balanceIq && !page.rxCorrections().offsetTuning);

        for (const bool save : {false, true}) {
            QTimer::singleShot(0, &page, [save] {
                auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                QVERIFY(dialog);
                QTimer::singleShot(3000, dialog, &QDialog::reject);
                QVERIFY(dialog->width() <= 320 && dialog->height() <= 480);
                auto *dc = button(dialog, "Remove DC offset");
                auto *iq = button(dialog, "Balance I/Q");
                auto *shift = button(dialog, "Offset tuning");
                QVERIFY(dc && iq && shift);
                QVERIFY(dc->isChecked() && !iq->isChecked() && !shift->isChecked());
                iq->click();
                shift->click();
                auto *action = button(dialog, save ? "SAVE" : "CANCEL");
                QVERIFY(action && dialog->rect().contains(action->geometry()));
                action->click();
            });
            tap(open);
            QCOMPARE(page.rxCorrections().balanceIq, save);
            QCOMPARE(page.rxCorrections().offsetTuning, save);
        }
        checkWidth(&page);
        QVERIFY(open->sizeHint().width() <= open->width());
        DevicesProgram restored(&manager);
        QVERIFY(restored.rxCorrections().removeDc && restored.rxCorrections().balanceIq &&
                restored.rxCorrections().offsetTuning);
    }

    void navigation()
    {
        // Skip hardware enumeration. Never open a radio or send a waveform.
        SessionStore store;
        auto session = store.createSession();
        QVERIFY(session);
        MainWindow window(false);
        window.show();
        auto *stack = qobject_cast<QStackedWidget *>(window.centralWidget());
        QVERIFY(stack);
        QCOMPARE(window.size(), QSize(320, 480));
        QCOMPARE(window.minimumSize(), window.maximumSize());
        auto *home = window.findChild<HomePage *>();
        QVERIFY(home);
        QVERIFY(qobject_cast<SplashPage *>(stack->currentWidget()));
        const auto first = window.grab().toImage();
        QTest::qWait(500);
        QVERIFY(window.grab().toImage() != first);
        QTRY_COMPARE_WITH_TIMEOUT(stack->currentWidget(), home, 3500);
        QTest::qWait(200);
        const auto tiles = home->findChildren<QAbstractButton *>("programKey");
        QCOMPARE(tiles.size(), 12);
        QVERIFY(button(home, "MORSE"));
        for (auto *tile : tiles) {
            QVERIFY(home->rect().contains(tile->geometry()));
            for (auto *other : tiles)
                if (other != tile)
                    QVERIFY(!tile->geometry().intersects(other->geometry()));
            tap(tile, QPoint(10, 8)); // top of the printed number
            auto *page = qobject_cast<ProgramScreen *>(stack->currentWidget());
            QVERIFY(page);
            QCOMPARE(page->findChild<QLabel *>("programTitle")->text(), tile->text());
            QVERIFY(window.statusBar()->isVisible());
            page->setRxName("Very long receiver name including serial number");
            page->setTxName("Very long transmitter name including serial number");
            QCoreApplication::processEvents();
            checkWidth(page);
            for (auto *badge : page->findChildren<DeviceBadge *>())
                QVERIFY(page->rect().contains(badge->mapTo(page, badge->rect().bottomRight())));
            if (tile->text() == "FOB") {
                tap(button(page, "CONCURRENT TX"));
                checkWidth(page);
                tap(button(page, "SESSIONS"));
                checkWidth(page);
                auto *list = page->findChild<SessionList *>();
                QVERIFY(list && list->isVisible());
                auto *rows = list->findChild<QListWidget *>();
                QVERIFY(rows && rows->isVisible());
                QCOMPARE(rows->count(), 1);
                QTest::mouseClick(rows->viewport(), Qt::LeftButton, Qt::NoModifier,
                                  rows->visualItemRect(rows->item(0)).center());
                QTest::qWait(200);
                QVERIFY(stack->currentWidget()->findChild<SessionsProgram *>());
                QVERIFY(button(stack->currentWidget(), "‹ Sessions"));
                tap(stack->currentWidget()->findChild<QToolButton *>("backButton"));
                QCOMPARE(stack->currentWidget(), page);
                QVERIFY(rows->isVisible());
            }
            if (page->findChild<CaptureProgram *>()) {
                tap(page->findChild<DeviceBadge *>());
                QVERIFY(stack->currentWidget()->findChild<DevicesProgram *>());
                tap(stack->currentWidget()->findChild<QToolButton *>("backButton"));
                QCOMPARE(stack->currentWidget(), page);
                auto *fields = page->findChild<CaptureProgram *>();
                fields->findChild<QComboBox *>()->setCurrentIndex(1);
                QTest::qWait(50);
                checkWidth(page);
                auto *spin = fields->findChild<QDoubleSpinBox *>();
                QVERIFY(spin);
                spin->setFocus(Qt::MouseFocusReason);
                auto *pad = window.findChild<NumpadOverlay *>();
                QVERIFY(pad && pad->isVisible());
                QTest::qWait(200);
                QVERIFY(window.rect().contains(pad->geometry()));
                tap(button(pad, "C"));
                tap(button(pad, "2"));
                tap(button(pad, "DEL"));
                tap(button(pad, "7"));
                tap(button(pad, "OK"));
                QVERIFY(!pad->isVisible());
                QCOMPARE(spin->value(), 7.);
                tap(button(page, "WATERFALL"));
                QVERIFY(page->findChild<WaterfallWidget *>()->isVisible());
                tap(button(page, "SESSIONS"));
                checkWidth(page);
            }
            if (page->findChild<SessionsProgram *>()) {
                tap(button(page, "NEW SESSION"));
                auto *list = page->findChild<SessionList *>();
                QVERIFY(list);
                auto *rows = list->findChild<QListWidget *>();
                QVERIFY(rows && rows->isVisible());
                QCOMPARE(rows->count(), 2);
                QTimer::singleShot(0, &window, [] {
                    auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                    QVERIFY(dialog);
                    QTimer::singleShot(3000, dialog, &QDialog::reject);
                    QVERIFY(dialog->width() <= 320 && dialog->height() <= 480);
                    auto *cancel = button(dialog, "CANCEL");
                    QVERIFY(cancel);
                    cancel->click();
                });
                tap(button(page, "DELETE ALL"));
                QCOMPARE(store.listSessionDirs().size(), 2);
                QTest::mouseClick(rows->viewport(), Qt::LeftButton, Qt::NoModifier,
                                  rows->visualItemRect(rows->item(0)).center());
                QTest::qWait(200);
                checkWidth(page);
                tap(button(page, "‹ Sessions"));
            }
            tap(page->findChild<QToolButton *>("backButton"), QPoint(19, 9));
            QCOMPARE(stack->currentWidget(), home);
            QVERIFY(!window.statusBar()->isVisible());
        }
    }

private:
    QTemporaryDir m_data;
};

QTEST_MAIN(UiTest)
#include "UiTest.moc"
