#include "storage/IqFileWriter.h"
#include "storage/RemoteStore.h"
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
#include "ui/programs/RemoteProgram.h"
#include "ui/widgets/WaterfallWidget.h"
#include "ui/widgets/SpectrumWidget.h"

#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileSystemModel>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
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

void preview(QWidget *widget, const QString &name)
{
    const auto dir = qEnvironmentVariable("DUALITYRF_PREVIEW_DIR");
    if (!dir.isEmpty())
        QVERIFY(widget->grab().save(dir + "/" + name + ".png"));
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
        page.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - Theme::px(60));
        page.show();
        // An obsolete request must never populate the newly opened list.
        analyzer.requestWaveform(*session, 4);
        page.openSession(session->dir());
        auto *list = page.findChild<QListWidget *>("recordings");
        QVERIFY(list);
        QTRY_COMPARE(previews.size(), 3);
        QTest::qWait(200);
        preview(&page, "recordings");
        QCOMPARE(previews[0][0].toInt(), 0);
        QCOMPARE(previews[0][1].value<QVector<float>>(), QVector<float>({0, 1, 0, 0.5f}));
        const auto longClip = previews[1][1].value<QVector<float>>();
        QVERIFY(!longClip.isEmpty());
        QCOMPARE(longClip.first(), 0.f);
        QCOMPARE(longClip.last(), 1.f);
        QVERIFY(previews[2][1].value<QVector<float>>().isEmpty());
        const int paneHeight = list->height();
        if (Theme::kSpi)
            QCOMPARE(paneHeight, 140);
        else
            QCOMPARE(list->viewport()->height(), 3 * list->item(0)->sizeHint().height());
        QVERIFY(!page.playbackPanel()->isVisible());
        const QRect row = list->visualItemRect(list->item(0));
        QCOMPARE(row.height(), list->fontMetrics().height() * 2 + Theme::px(16));
        const auto image = list->viewport()->grab().toImage();
        int tracePixels = 0;
        for (int x = row.right() - 72; x < row.right(); ++x)
            if (image.pixelColor(x, row.center().y() - 6) == Theme::rx)
                ++tracePixels;
        QVERIFY(tracePixels > 0);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier,
                          QPoint(row.right() - 20, row.center().y()));
        QCOMPARE(page.playbackPanel()->recordingMetadata().file, "recording_001.iq");
        QTRY_COMPARE(list->height(), paneHeight); // allow the outer scroll area to relayout
        checkWidth(&page);
        list->verticalScrollBar()->setValue(list->verticalScrollBar()->maximum());
        QTRY_COMPARE(previews.last()[0].toInt(), 4);
        list->verticalScrollBar()->setValue(0);
        QCOMPARE(previews.size(), 5);
    }

    void spectrumTouch()
    {
        if (Theme::kSpi)
            QSKIP("The resistive SPI panel has no multi-touch.");
        SpectrumWidget spectrum;
        spectrum.resize(480, 200);
        spectrum.setAxis(433.8e6, 2e6);
        spectrum.show();
        QVERIFY(QTest::qWaitForWindowExposed(&spectrum));
        const auto initial = spectrum.grab().toImage();
        auto *screen = QTest::createTouchDevice();
        auto touch = QTest::touchEvent(&spectrum, screen, false);
        touch.press(0, {190, 80}, &spectrum).press(1, {290, 80}, &spectrum).commit();
        for (int step = 1; step <= 8; ++step) {
            touch.move(0, {190 - step * 6, 80}, &spectrum)
                 .move(1, {290 + step * 6, 80}, &spectrum).commit();
        }
        touch.release(0, {142, 80}, &spectrum).release(1, {338, 80}, &spectrum).commit();
        const auto zoomed = spectrum.grab().toImage();
        QVERIFY(zoomed != initial);
        touch.press(0, {240, 80}, &spectrum).commit();
        touch.move(0, {180, 80}, &spectrum).commit();
        touch.release(0, {180, 80}, &spectrum).commit();
        QVERIFY(spectrum.grab().toImage() != zoomed);
        QTest::mouseDClick(&spectrum, Qt::LeftButton);
        QCOMPARE(spectrum.grab().toImage(), initial);
    }

    void waterfall()
    {
        WaterfallWidget view;
        view.resize(Theme::kDisplayWidth, 512);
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

    void numericEntry()
    {
        QWidget host;
        host.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight);
        QDoubleSpinBox frequency(&host);
        frequency.setRange(0.1, 7500);
        frequency.setDecimals(3);
        frequency.setSuffix(" MHz");
        frequency.setValue(433.8);
        frequency.setGeometry(20, 20, host.width() - 40, Theme::px(36));
        QSpinBox level(&host);
        level.setRange(-110, 0);
        level.setGeometry(20, host.height() - 80, host.width() - 40, Theme::px(36));
        NumpadOverlay pad(&host);
        host.show();
        QTest::qWait(50);
        QVERIFY(!pad.isVisible());
        const auto press = [&](const QString &text) {
            auto *key = button(&pad, text);
            QVERIFY(key && key->isEnabled());
            QTest::mouseClick(key, Qt::LeftButton);
        };
        QSignalSpy changes(&frequency, &QDoubleSpinBox::valueChanged);
        tap(&frequency, frequency.rect().center());
        QVERIFY(pad.isVisible() && pad.y() > frequency.geometry().bottom());
        press("8");
        press("6");
        press("8");
        press(".");
        press("3");
        QCOMPARE(changes.size(), 0);
        press("CANCEL");
        QVERIFY(!pad.isVisible());
        QCOMPARE(frequency.value(), 433.8);
        tap(&frequency, frequency.rect().center());
        for (int i = 0; i < 4; ++i)
            press("9");
        QVERIFY(!button(&pad, "OK")->isEnabled());
        QCOMPARE(changes.size(), 0);
        press("C");
        QTest::keyClicks(&frequency, "868,125");
        QTest::keyClick(&frequency, Qt::Key_Return);
        QCOMPARE(changes.size(), 1);
        QCOMPARE(frequency.value(), 868.125);
        QVERIFY(!pad.isVisible());

        const QPoint plus(frequency.width() - 10, frequency.height() / 2);
        tap(&frequency, plus);
        QVERIFY(!pad.isVisible());
        QCOMPARE(frequency.value(), 869.125);

        tap(&level, level.rect().center());
        QVERIFY(pad.isVisible() && pad.geometry().bottom() < level.y());
        QVERIFY(!button(&pad, ".")->isEnabled());
        press("4");
        press("5");
        QCOMPARE(level.value(), 0);
        press("OK");
        QCOMPARE(level.value(), -45);
        tap(&level, level.rect().center());
        press("8");
        QTest::keyClick(&level, Qt::Key_Escape);
        QCOMPARE(level.value(), -45);
        QVERIFY(!pad.isVisible());
        tap(&level, level.rect().center());
        press("7");
        tap(&host, QPoint(host.width() / 2, host.height() / 2));
        QCOMPARE(level.value(), -45);
        QVERIFY(!pad.isVisible());

        level.setRange(-120, 20);
        tap(&level, level.rect().center());
        press("±");
        press("6");
        press("2");
        press("OK");
        QCOMPARE(level.value(), -62);
    }

    void morseKeyboard()
    {
        QLineEdit field("CQ");
        field.setMaxLength(120);
        field.show();
        for (bool accept : {false, true}) {
            QTimer::singleShot(0, &field, [accept] {
                auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                QVERIFY(dialog);
                QTimer::singleShot(2000, dialog, &QDialog::reject);
                QVERIFY(dialog->width() <= Theme::kDisplayWidth);
                QVERIFY(dialog->height() <= Theme::kDisplayHeight);
                auto *draft = dialog->findChild<QLineEdit *>();
                QVERIFY(draft);
                draft->selectAll();
                for (auto *key : {"A", "B", "SPACE", "1", "DEL", "2"}) {
                    auto *b = button(dialog, key);
                    QVERIFY(b && b->width() >= Theme::px(28));
                    QTest::mouseClick(b, Qt::LeftButton);
                }
                QCOMPARE(draft->text(), "AB 2");
                preview(dialog, "morse-keyboard");
                button(dialog, accept ? "OK" : "CANCEL")->click();
            });
            TouchDialogs::editText(&field, tr("MORSE MESSAGE"));
            QCOMPARE(field.text(), accept ? "AB 2" : "CQ");
        }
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
        host.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight);
        host.show();
        QTimer::singleShot(0, &host, [&] {
            auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            QTimer::singleShot(5000, dialog, &QDialog::reject);
            QCOMPARE(dialog->size(), QSize(Theme::kDialogWidth, Theme::kDialogHeight));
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
            preview(dialog, "file-picker");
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
        page.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - Theme::px(80));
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
                QVERIFY(dialog->width() <= Theme::kDisplayWidth && dialog->height() <= Theme::kDisplayHeight);
                preview(dialog, "corrections");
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
        RemoteStore remote;
        const QStringList names{"DESK LAMP", "FAN", "LIGHTS OFF"};
        for (int i = 0; i < names.size(); ++i) {
            const QString path = remote.nextPath(i);
            RecordingMetadata meta;
            meta.file = QFileInfo(path).fileName();
            meta.sampleRateHz = 2e6;
            meta.frequencyHz = i == 1 ? 434.2e6 : 433.8e6;
            meta.samples = 1024;
            {
                IqFileWriter writer(path);
                QVERIFY(writer.write(std::vector<Complex>(meta.samples)));
                QVERIFY(writer.finalize());
            }
            QVERIFY(remote.save(i, names[i], meta));
        }
        MainWindow window(false);
        window.show();
        auto *stack = qobject_cast<QStackedWidget *>(window.centralWidget());
        QVERIFY(stack);
        QCOMPARE(window.size(), Theme::kSpi ? QSize(320, 480) : QSize(480, 800));
        QCOMPARE(window.minimumSize(), window.maximumSize());
        auto *home = window.findChild<HomePage *>();
        QVERIFY(home);
        QVERIFY(qobject_cast<SplashPage *>(stack->currentWidget()));
        const auto first = window.grab().toImage();
        QTest::qWait(500);
        QVERIFY(window.grab().toImage() != first);
        preview(&window, "boot");
        QTRY_COMPARE_WITH_TIMEOUT(stack->currentWidget(), home, 3500);
        QTest::qWait(200);
        preview(&window, "home");
        const auto tiles = home->findChildren<QAbstractButton *>("programKey");
        QCOMPARE(tiles.size(), 13);
        QVERIFY(button(home, "MORSE") && button(home, "REMOTE"));
        auto *scroll = home->findChild<QScrollArea *>("launcherScroll");
        QVERIFY(scroll && scroll->verticalScrollBar()->maximum() > 0);
        QCOMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QCOMPARE(tiles[0]->y(), tiles[2]->y());
        QCOMPARE(tiles[0]->x(), tiles[3]->x());
        auto *viewport = scroll->viewport();
        const int start = viewport->height() * 3 / 4;
        auto *device = QTest::createTouchDevice();
        auto swipe = QTest::touchEvent(viewport, device, false);
        swipe.press(0, {60, start}, viewport).commit();
        for (int n = 1; n <= 6; ++n) {
            QTest::qWait(18);
            swipe.move(0, {60, start - 24 * n}, viewport).commit();
        }
        swipe.release(0, {60, start - 144}, viewport).commit();
        QTRY_VERIFY(scroll->verticalScrollBar()->value() > 0);
        QScroller::scroller(viewport)->stop();
        QCOMPARE(stack->currentWidget(), home);
        scroll->verticalScrollBar()->setValue(0);
        for (auto *tile : tiles) {
            scroll->ensureWidgetVisible(tile, 0, 0);
            QCoreApplication::processEvents();
            const auto mapped = tile->mapTo(viewport, QPoint());
            QVERIFY(viewport->rect().contains(QRect(mapped, tile->size())));
            if (tile == tiles.last())
                preview(&window, "more");
            for (auto *other : tiles)
                if (other != tile)
                    QVERIFY(!tile->geometry().intersects(other->geometry()));
            if (tile->text() == "REMOTE") {
                // A short touch in the same scroll area must still open a program.
                const auto center = tile->mapTo(viewport, tile->rect().center());
                QTest::touchEvent(viewport, device).press(0, center, viewport);
                QTest::touchEvent(viewport, device).release(0, center, viewport);
                QTRY_VERIFY(stack->currentWidget() != home);
                QTest::qWait(200);
            } else {
                tap(tile, QPoint(10, 8)); // top of the printed number
            }
            auto *page = qobject_cast<ProgramScreen *>(stack->currentWidget());
            QVERIFY(page);
            QCOMPARE(page->findChild<QLabel *>("programTitle")->text(), tile->text());
            QVERIFY(window.statusBar()->isVisible());
            preview(&window, tile->text());
            page->setRxName("Very long receiver name including serial number");
            page->setTxName("Very long transmitter name including serial number");
            QCoreApplication::processEvents();
            checkWidth(page);
            if (!Theme::kSpi) {
                for (auto *b : page->findChildren<QAbstractButton *>()) {
                    if (b->isVisible() && !b->text().isEmpty())
                        QVERIFY2(b->height() >= 48, qPrintable(b->text()));
                }
                for (auto *box : page->findChildren<QAbstractSpinBox *>()) {
                    if (!box->isVisible())
                        continue;
                    auto *editor = box->findChild<QLineEdit *>();
                    QVERIFY(editor && box->height() >= 48);
                    QVERIFY2(editor->fontMetrics().horizontalAdvance(box->text()) <= editor->width(),
                             qPrintable(box->text()));
                }
            }
            for (auto *badge : page->findChildren<DeviceBadge *>())
                QVERIFY(page->rect().contains(badge->mapTo(page, badge->rect().bottomRight())));
            page->setRxName({});
            page->setTxName({});
            if (auto *program = page->findChild<RemoteProgram *>()) {
                auto *back = page->findChild<QToolButton *>("backButton");
                QSignalSpy play(program, &RemoteProgram::playRequested);
                QSignalSpy learn(program, &RemoteProgram::learnRequested);
                auto *empty = program->findChild<QAbstractButton *>("remoteKey4");
                auto *saved = button(page, "DESK LAMP");
                QVERIFY(empty && saved && back);
                tap(empty);
                checkWidth(page);
                preview(&window, "remote-setup");
                QCOMPARE(program->controls()->trigger(), "auto");
                QVERIFY(program->controls()->captureRangeHz() > 0);
                QVERIFY(button(page, "AUTO CAPTURE"));
                tap(button(page, "AUTO CAPTURE"));
                QCOMPARE(learn.count(), 1);
                QCOMPARE(learn.first()[0].toInt(), 3);
                QCOMPARE(play.count(), 0);
                tap(back);
                QCOMPARE(stack->currentWidget(), page);
                auto *gain = program->findChild<QDoubleSpinBox *>("remoteGain");
                auto *pad = window.findChild<NumpadOverlay *>();
                auto *lower = button(page, "LIGHTS OFF");
                QVERIFY(gain && pad && lower);
                gain->setFocus(Qt::MouseFocusReason);
                QTRY_VERIFY(pad->isVisible());
                tap(lower, lower->rect().center());
                QVERIFY(!pad->isVisible());
                QCOMPARE(play.count(), 0);
                tap(saved, saved->rect().center());
                QCOMPARE(play.count(), 1);
                QCOMPARE(play.first()[0].toInt(), 0);
                tap(button(page, "EDIT KEYS"));
                tap(saved);
                QCOMPARE(play.count(), 1);
                QVERIFY(button(page, "REPLACE SIGNAL"));
                QTimer::singleShot(0, &window, [] {
                    auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                    QVERIFY(dialog);
                    QTimer::singleShot(3000, dialog, &QDialog::reject);
                    auto *name = dialog->findChild<QLineEdit *>();
                    QVERIFY(name);
                    name->setText("TABLE LAMP");
                    dialog->accept();
                });
                tap(button(page, "NAME"));
                QVERIFY(remote.load(0));
                QCOMPARE(remote.load(0)->name, "TABLE LAMP");
                for (const QString &action : {QString("REPLACE SIGNAL"), QString("DELETE")}) {
                    QTimer::singleShot(0, &window, [] {
                        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                        QVERIFY(dialog);
                        dialog->reject();
                    });
                    tap(button(page, action));
                    QVERIFY(remote.load(0));
                    QCOMPARE(learn.count(), 1);
                }
                tap(back);
                QVERIFY(button(page, "EDIT KEYS"));
                QVERIFY(button(page, "TABLE LAMP"));
                QCOMPARE(store.listSessionDirs().size(), 1);
            }
            if (tile->text() == "FOB") {
                tap(button(page, "CONCURRENT TX"));
                preview(&window, "concurrent");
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
                preview(&window, "keypad");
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
                    QVERIFY(dialog->width() <= Theme::kDisplayWidth && dialog->height() <= Theme::kDisplayHeight);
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
