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
#include "ui/components/TransmissionNotice.h"
#include "ui/panels/CaptureControlPanel.h"
#include "ui/panels/CapturePanel.h"
#include "ui/panels/PlaybackPanel.h"
#include "ui/panels/SessionList.h"
#include "ui/panels/TransmitPanel.h"
#include "ui/programs/CaptureProgram.h"
#include "ui/programs/DevicesProgram.h"
#include "ui/programs/FobProgram.h"
#include "ui/programs/IdentifierProgram.h"
#include "ui/programs/SessionsProgram.h"
#include "ui/programs/RemoteProgram.h"
#include "ui/widgets/IdentifierScope.h"
#include "ui/widgets/ReceiveDisplay.h"
#include "ui/widgets/WaterfallWidget.h"
#include "ui/widgets/SpectrumWidget.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QJsonDocument>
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

void checkFormFits(QWidget *page)
{
    for (auto *area : page->findChildren<QScrollArea *>()) {
        if (area->isVisible()) {
            QCOMPARE(area->verticalScrollBar()->maximum(), 0);
            auto *view = area->viewport();
            const auto fields = view->findChildren<QAbstractSpinBox *>();
            QVERIFY(!fields.isEmpty());
            for (auto *field : fields)
                if (field->isVisible())
                    QVERIFY(view->rect().contains(QRect(field->mapTo(view, QPoint()), field->size())));
            return;
        }
    }
    QFAIL("Expected a visible form");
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

    void sessionBrowser()
    {
        SessionStore store(m_data.filePath("browser"));
        const QDateTime base(QDate(2026, 8, 24), QTime(13, 47, 21));
        // Include an empty session and two names that only differ in suffix.
        for (int i = 0; i < 9; ++i) {
            const auto time = base.addSecs(i < 2 ? 0 : -i * 18173);
            const auto name = time.toString("'Session_'yyyy-MM-dd_HH-mm-ss")
                              + (i == 0 ? "_001" : "");
            const auto path = QDir(store.sessionsDir()).filePath(name);
            QVERIFY(QDir().mkpath(path));
            QFile info(path + "/session.json");
            QVERIFY(info.open(QIODevice::WriteOnly));
            info.write(QJsonDocument(QJsonObject{{"created", time.toString(Qt::ISODate)}}).toJson());
            info.close();
            auto session = Session::load(path);
            QVERIFY(session);
            for (int j = 0; j < (i + 3) % 8; ++j) {
                RecordingMetadata meta;
                meta.file = QString("recording_00%1.iq").arg(j + 1);
                meta.frequencyHz = j == 2 ? 434.2e6 : 433.8e6;
                meta.sampleRateHz = 2e6;
                meta.durationSec = 0.32 + j * 0.13;
                if (i == 0) {
                    // The opened session needs real IQ for each visible thumbnail.
                    meta.samples = qRound64(meta.sampleRateHz * meta.durationSec);
                    std::vector<Complex> data(meta.samples);
                    for (int k = 0; k < meta.samples; ++k)
                        if ((k / (15000 + j * 5000)) % (j + 3) < 2)
                            data[k] = {0.25f + 0.1f * ((k / 6000) % 6), 0.f};
                    IqFileWriter writer(session->recordingPath(meta));
                    QVERIFY(writer.write(data));
                    QVERIFY(writer.finalize());
                }
                session->addRecording(meta);
            }
        }
        RecordingAnalyzer analyzer;
        auto *page = new SessionsProgram(&store, &analyzer);
        ProgramScreen screen("SESSIONS", page);
        screen.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - Theme::px(20));
        screen.show();
        auto *sessions = page->findChild<SessionList *>();
        QVERIFY(sessions);
        auto *list = sessions->findChild<QListWidget *>();
        QVERIFY(list);
        QTRY_COMPARE(list->count(), 9);
        QCOMPARE(list->horizontalScrollBar()->maximum(), 0);
        if (!Theme::kSpi)
            QTRY_COMPARE(list->verticalScrollBar()->maximum(), 0); // all nine sessions fit
        QVERIFY(list->item(0)->text().contains("001"));
        QVERIFY(list->item(0)->text().contains("3 recordings"));
        QVERIFY(!list->item(1)->text().contains("001"));
        QVERIFY(list->item(5)->text().contains("0 recordings"));
        QTest::qWait(50);
        preview(&screen, "sessions-list");
        QSignalSpy opened(sessions, &SessionList::sessionActivated);
        QSignalSpy waveforms(&analyzer, &RecordingAnalyzer::waveformReady);
        QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier,
                          list->visualItemRect(list->item(0)).center());
        QCOMPARE(opened.count(), 1);
        QCOMPARE(opened.first().first().toString(), store.listSessionDirs().first());
        QTRY_COMPARE(waveforms.size(), 3);
        QTest::qWait(200);
        checkWidth(page);
        preview(&screen, "sessions-detail");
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

    void identifierContrast()
    {
        IdentifierScope dial(nullptr);
        dial.resize(Theme::kDisplayWidth - Theme::px(14), Theme::kDisplayHeight - Theme::px(128));
        dial.show();
        QVERIFY(QTest::qWaitForWindowExposed(&dial));
        const StreamParams band{433.92e6, 2e6};
        dial.setTuning(band, -20.f);
        IdentifierScan scan;
        // Put a single carrier at twelve o’clock. Count the vertical extent
        // of the gold stroke while excluding the separate level meter.
        const auto stroke = [&](float floor, float rise) {
            scan.start(band, -20.f);
            dial.setScan(scan);
            QVector<float> frame(2048, floor);
            frame[1024] += rise;
            scan.observe(frame);
            dial.setScan(scan);
            const auto image = dial.grab().toImage();
            int first = image.height(), last = -1;
            for (int y = 0; y < image.height() / 2; ++y) {
                const QColor pixel = image.pixelColor(image.width() / 2, y);
                if (pixel.red() > 200 && pixel.green() > 150 && pixel.blue() < 150) {
                    first = std::min(first, y);
                    last = y;
                }
            }
            return std::max(0, last - first + 1);
        };
        QCOMPARE(stroke(-42.f, 2.f), 0);
        const int lowGain = stroke(-82.f, 8.f);
        const int highGain = stroke(-42.f, 8.f);
        QVERIFY(highGain >= Theme::px(12));
        QVERIFY(std::abs(lowGain - highGain) <= 1);
        QCOMPARE(scan.state(), IdentifierScan::State::Searching);
        QCOMPARE(scan.peak()->powerDb, -34.f);
        QVERIFY(stroke(-42.f, 32.f) > highGain + Theme::px(8));
        QCOMPARE(scan.state(), IdentifierScan::State::Collecting);
        QCOMPARE(scan.peak()->powerDb, -10.f);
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
        if (!Theme::kSpi) {
            QVERIFY(pad.height() <= 280);
            auto *key = button(&pad, "8");
            QVERIFY(key && key->height() >= 48);
        }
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
        page.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - Theme::kBarHeight - 26);
        page.show();
        QVERIFY(QTest::qWaitForWindowExposed(&page));
        auto *dc = button(&page, "Remove DC offset");
        auto *iq = button(&page, "Balance I/Q");
        auto *shift = button(&page, "Offset tuning");
        QVERIFY(dc && iq && shift);
        QVERIFY(dc->isChecked() && !iq->isChecked() && !shift->isChecked());
        for (auto *key : {dc, iq, shift}) {
            QVERIFY(page.rect().contains(QRect(key->mapTo(&page, QPoint()), key->size())));
            tap(key, key->rect().center());
            QVERIFY(!QApplication::activeModalWidget());
        }
        DevicesProgram restored(&manager);
        for (auto *view : {&page, &restored}) {
            QVERIFY(!view->rxCorrections().removeDc);
            QVERIFY(view->rxCorrections().balanceIq && view->rxCorrections().offsetTuning);
        }
        QSettings().remove("devices");
    }

    void fobReceive()
    {
        using State = ReceiveDisplay::State;
        SessionStore store(m_data.path());
        auto *page = new FobProgram(&store);
        ProgramScreen screen("FOB", page);
        screen.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - (Theme::kSpi ? 20 : 26));
        screen.show();
        QVERIFY(QTest::qWaitForWindowExposed(&screen));

        auto *display = page->receiveDisplay();
        auto *notice = page->findChild<TransmissionNotice *>();
        QVERIFY(notice && notice->isVisible());
        QCOMPARE(notice->focusPolicy(), Qt::NoFocus);
        QVERIFY(notice->testAttribute(Qt::WA_TransparentForMouseEvents));
        QCOMPARE(notice->accessibleName(), "No transmitter selected · REPLAY OFF");
        auto *panel = page->capturePanel();
        auto *monitor = button(page, "MONITOR");
        auto *record = button(page, "RECORD");
        auto *locked = button(page, "TX LOCKED");
        QVERIFY(locked && !locked->isEnabled());
        QVERIFY(monitor && record && !monitor->isEnabled() && !record->isEnabled());
        QVERIFY(!button(page, "STOP"));
        QVERIFY(!page->transmitPanel()->isEnabled());
        QVERIFY(!panel->transmitOptions()->isEnabled());
        QCOMPARE(display->state(), State::NoReceiver);
        locked->click();
        QVERIFY(display->isVisible());
        screen.setRxName("RTL-SDR Blog V3");
        page->setDevicesAvailable(true, false);
        QVERIFY(monitor->isEnabled() && record->isEnabled() && !locked->isEnabled());
        QVERIFY(!panel->replayMode());
        QCOMPARE(display->state(), State::Ready);
        QTest::qWait(50);
        QVERIFY(monitor->height() >= (Theme::kSpi ? 44 : 60));
        auto *plotTabs = page->findChild<QWidget *>("vizSwitchRow");
        QVERIFY(plotTabs);
        const auto gap = [page](QWidget *upper, QWidget *lower) {
            return lower->mapTo(page, QPoint()).y() - upper->mapTo(page, QPoint()).y()
                   - upper->height();
        };
        const int pad = gap(display, monitor);
        QCOMPARE(pad, Theme::kSpi ? 6 : 10);
        QCOMPARE(gap(monitor, notice), pad);
        QCOMPARE(gap(notice, plotTabs), pad);
        const int plotHeight = page->spectrumView()->height();
        QVERIFY(plotHeight >= (Theme::kSpi ? 120 : 260));
        preview(&screen, "fob-ready");

        // Render synthetic warning states on the read-only widget alone.
        using Tx = TransmissionNotice::Tx;
        notice->setState(Tx::Enabled, false);
        QCOMPARE(notice->accessibleName(), "Radio may transmit · REPLAY OFF");
        const auto warning = notice->grab().toImage();
        notice->setState(Tx::Off, true);
        QCOMPARE(notice->accessibleName(), "Radio may transmit · REPLAY ON");
        QVERIFY(warning != notice->grab().toImage());
        preview(notice, "fob-warning");
        QVERIFY(!panel->replayMode() && !page->transmitPanel()->transmitEnabled());
        page->setDevicesAvailable(true, false);
        QCOMPARE(notice->accessibleName(), "No transmitter selected · REPLAY OFF");
        QCOMPARE(page->spectrumView()->height(), plotHeight);

        // Start requests alone must not show a live stream, e.g. if open fails.
        QSignalSpy monitored(page, &FobProgram::monitorRequested);
        QSignalSpy recorded(page, &FobProgram::recordRequested);
        QSignalSpy stopped(page, &FobProgram::stopRequested);
        tap(monitor);
        QCOMPARE(monitored.size(), 1);
        QCOMPARE(display->state(), State::Ready);
        panel->setRunning(true);
        QTest::qWait(100);
        QCOMPARE(display->state(), State::Monitoring);
        QCOMPARE(page->spectrumView()->height(), plotHeight);
        QVERIFY(!monitor->isVisible() && !record->isVisible());
        auto *stop = button(page, "STOP");
        QVERIFY(stop && stop->isEnabled());
        QCOMPARE(gap(display, stop), pad);
        QCOMPARE(gap(stop, notice), pad);
        QCOMPARE(gap(notice, plotTabs), pad);
        const auto first = display->grab().toImage();
        display->showSaved(0.42);
        QVERIFY(!display->showingReceipt());
        display->setSpectrum({-80.f, -34.f, -60.f});
        QTest::qWait(140);
        QVERIFY(first != display->grab().toImage());
        preview(&screen, "fob-monitor");
        for (const auto *tab : {"TUNING", "SESSIONS"}) {
            tap(button(page, tab));
            QVERIFY(!display->isVisible());
            QVERIFY(stop->isVisible() && stop->isEnabled());
            QVERIFY(screen.rect().contains(QRect(stop->mapTo(&screen, QPoint()), stop->size())));
            checkWidth(page);
        }
        tap(stop, stop->rect().center());
        QCOMPARE(stopped.size(), 1);
        panel->setRunning(false);
        QCOMPARE(display->state(), State::Ready);
        tap(button(page, "LIVE"));
        QVERIFY(monitor->isVisible() && record->isVisible());
        tap(record);
        QCOMPARE(recorded.size(), 1);
        panel->setRunning(true);
        QCOMPARE(display->state(), State::Recording);
        QTest::qWait(100);
        display->setSpectrum({-60.f, -22.f, -80.f});
        preview(&screen, "fob-listening");
        QVERIFY(!display->showingReceipt());
        display->showSaved(0.38);
        QVERIFY(display->showingReceipt());
        QTest::qWait(200);
        preview(&screen, "fob-saved");
        panel->setRunning(false);
        QVERIFY(!display->showingReceipt());
        QCOMPARE(display->state(), State::Ready);
        QVERIFY(!stop->isVisible());

        // Losing a selected transmitter while its tab is open returns to Live.
        page->setDevicesAvailable(true, true);
        QCOMPARE(notice->accessibleName(), "Transmission off · REPLAY OFF");
        QVERIFY(locked->isEnabled());
        tap(locked);
        QVERIFY(page->transmitPanel()->isVisible());
        QVERIFY(panel->transmitOptions()->isVisible());
        const auto options = panel->transmitOptions()->findChildren<QCheckBox *>();
        QVERIFY(!options.isEmpty());
        QVERIFY(!panel->replayMode());
        checkWidth(page);
        page->setDevicesAvailable(true, false);
        QVERIFY(button(page, "LIVE")->isChecked());
        QVERIFY(!locked->isEnabled() && !page->transmitPanel()->isEnabled());
        QCOMPARE(notice->accessibleName(), "No transmitter selected · REPLAY OFF");
        for (auto *option : options)
            QVERIFY(!option->isEnabled());
        QVERIFY(!panel->transmitOptions()->isEnabled() && !panel->replayMode());
        QVERIFY(!page->transmitPanel()->transmitEnabled());
        QCOMPARE(display->state(), State::Ready);
    }

    void deviceDiscovery()
    {
        // Drive the discovery signals without starting a hardware scan.
        DeviceManager manager;
        auto *page = new DevicesProgram(&manager);
        ProgramScreen screen("DEVICES", page);
        screen.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight - (Theme::kSpi ? 20 : 26));
        connect(page, &DevicesProgram::selectionChanged, &screen, [&] {
            screen.setRxName(page->selectedRx() ? page->selectedRx()->displayName() : QString());
            screen.setTxName(page->selectedTx() ? page->selectedTx()->displayName() : QString());
        });
        screen.show();
        QVERIFY(QTest::qWaitForWindowExposed(&screen));
        auto *scan = page->findChild<QPushButton *>("deviceScan");
        auto *sweep = page->findChild<QWidget *>("radioSweep");
        auto *rx = page->findChild<QWidget *>("receivers");
        auto *tx = page->findChild<QWidget *>("transmitters");
        auto *scroll = page->findChild<QScrollArea *>();
        QVERIFY(scan && sweep && rx && tx && scroll);
        QVERIFY(!scroll->isVisible());
        emit manager.scanStarted();
        QVERIFY(!scan->isEnabled());
        const auto first = sweep->grab().toImage();
        QTest::qWait(150);
        QVERIFY(first != sweep->grab().toImage());
        preview(&screen, "devices-scanning");
        screen.hide();
        QVERIFY(!sweep->findChild<QTimer *>()->isActive());
        screen.show();
        QVERIFY(sweep->findChild<QTimer *>()->isActive());
        emit manager.devicesChanged({});
        QTest::qWait(80);
        QVERIFY(scan->isEnabled() && !scroll->isVisible());
        auto *timer = sweep->findChild<QTimer *>();
        QVERIFY(timer && timer->isActive());
        QTRY_VERIFY_WITH_TIMEOUT(!timer->isActive(), 2000);
        const auto idle = sweep->grab().toImage();
        QTest::qWait(80);
        QCOMPARE(idle, sweep->grab().toImage());
        preview(&screen, "devices-empty");

        const DeviceInfo rtl{"rtlsdr", "RTL-SDR Blog V3", "00000001", true, false, {}};
        const DeviceInfo hack{"hackrf", "HackRF One", "0000000000000000a81c64dc312c5e1b",
                              true, true, {}};
        emit manager.devicesChanged({rtl, hack});
        QTest::qWait(230);
        QVERIFY(scroll->isVisible());
        QVERIFY(!page->selectedRx() && !page->selectedTx());
        QVERIFY(button(rx, rtl.label) && !button(tx, rtl.label));
        QVERIFY(button(rx, hack.label) && button(tx, hack.label));
        preview(&screen, "devices-found");
        checkWidth(page);
        auto *receiver = button(rx, rtl.label);
        const auto unselected = receiver->grab().toImage();
        tap(receiver, receiver->rect().center());
        QVERIFY(receiver->isChecked() && receiver->grab().toImage() != unselected);
        QVERIFY(page->selectedRx() && !page->selectedTx());
        page->focusTransmitter();
        auto *transmitter = button(tx, hack.label);
        tap(transmitter, transmitter->rect().center());
        QVERIFY(transmitter->isChecked() && !button(rx, hack.label)->isChecked());
        QVERIFY(page->selectedRx() && page->selectedTx());
        QCOMPARE(page->selectedRx()->serial, rtl.serial);
        QCOMPARE(page->selectedTx()->serial, hack.serial);
        preview(&screen, "devices-selected");

        emit manager.scanStarted();
        QVERIFY(!receiver->isEnabled() && !scan->isEnabled());
        preview(&screen, "devices-rescan");
        DeviceInfo duplicate = rtl;
        duplicate.serial = "00000002";
        emit manager.devicesChanged({hack, duplicate, rtl});
        QTest::qWait(50);
        QVERIFY(page->selectedRx() && page->selectedTx());
        QCOMPARE(page->selectedRx()->serial, rtl.serial);
        QCOMPARE(page->selectedTx()->serial, hack.serial);
        page->focusTransmitter();
        tap(button(tx, "CLEAR"));
        QVERIFY(page->selectedRx() && !page->selectedTx());
        emit manager.devicesChanged({duplicate});
        QTest::qWait(230);
        QVERIFY(!page->selectedRx() && !page->selectedTx());
        preview(&screen, "devices-rx-only");

        DeviceInfo other{"test", QString(96, 'W'), QString(90, '7'), false, true, {}};
        QVector<DeviceInfo> many(15, rtl);
        many.append(other);
        emit manager.devicesChanged(many);
        QTest::qWait(80);
        checkWidth(page);
        QVERIFY(page->selectedRx() && !page->selectedTx());
        QVERIFY(button(tx, other.label) && !button(rx, other.label));
        const auto position = button(page, "Balance I/Q")->mapTo(page, QPoint());
        page->focusTransmitter();
        QVERIFY(scroll->verticalScrollBar()->value() > 0);
        auto *last = button(tx, other.label);
        QVERIFY(scroll->viewport()->rect().contains(last->mapTo(scroll->viewport(), last->rect().center())));
        QCOMPARE(button(page, "Balance I/Q")->mapTo(page, QPoint()), position);
        page->focusReceiver();
        QCOMPARE(scroll->verticalScrollBar()->value(), 0);
        emit manager.devicesChanged({});
        QVERIFY(!page->selectedRx() && !page->selectedTx());
        QSettings().remove("devices");
    }

    void launcherOverflow()
    {
        HomePage home;
        home.setFixedSize(Theme::kDisplayWidth, Theme::kDisplayHeight);
        QList<QAbstractButton *> tiles;
        for (int i = 0; i < 9; ++i)
            tiles.append(home.addProgram(QString::number(i + 1), Art::Glyph::Capture));
        home.show();
        QVERIFY(QTest::qWaitForWindowExposed(&home));
        auto *scroll = home.findChild<QScrollArea *>("launcherScroll");
        QVERIFY(scroll);
        auto *viewport = scroll->viewport();
        const auto first = tiles.front()->geometry();
        const int gap = tiles[1]->x() - first.right() - 1;
        QCOMPARE(gap, Theme::kSpi ? 4 : 8);
        QCOMPARE(tiles[4]->y() - first.bottom() - 1, gap);
        QCOMPARE(tiles[8]->y() - tiles[4]->geometry().bottom() - 1, gap);
        for (int i = 9; i < 16; ++i)
            tiles.append(home.addProgram(QString::number(i + 1), Art::Glyph::Capture));
        QTRY_VERIFY(tiles.last()->isVisible());
        QCOMPARE(tiles.front()->geometry(), first);
        QCOMPARE(scroll->verticalScrollBar()->maximum(), 0);
        for (int i = 0; i < tiles.size(); ++i) {
            QCOMPARE(tiles[i]->x(), tiles[i % 4]->x());
            if (i >= 4)
                QCOMPARE(tiles[i]->y() - tiles[i - 4]->geometry().bottom() - 1, gap);
            if (i % 4)
                QCOMPARE(tiles[i]->x() - tiles[i - 1]->geometry().right() - 1, gap);
            QVERIFY(qAbs(tiles[i]->height() - first.height()) <= 1);
            QVERIFY(viewport->rect().contains(tiles[i]->geometry()));
        }
        preview(&home, "full-grid");

        home.addProgram("17", Art::Glyph::Capture);
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        QVERIFY(qAbs(tiles.front()->height() - first.height()) <= 1);
        auto *settings = button(&home, "SETTINGS");
        QVERIFY(settings);
        const auto before = settings->geometry();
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
        QCOMPARE(settings->geometry(), before);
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
        const QStringList programs{"DEVICES", "FOB", "CAPTURE", "REMOTE", "LOOKING",
                                   "JAM", "MORSE", "REPEATER", "IDENTIFIER"};
        QCOMPARE(tiles.size(), programs.size());
        for (const auto &name : programs)
            QVERIFY2(button(home, name), qPrintable(name));
        auto *scroll = home->findChild<QScrollArea *>("launcherScroll");
        QVERIFY(scroll);
        QCOMPARE(scroll->verticalScrollBar()->maximum(), 0);
        QCOMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QCOMPARE(tiles[0]->y(), tiles[3]->y());
        QCOMPARE(tiles[0]->x(), tiles[4]->x());
        QCOMPARE(tiles[0]->x(), tiles[8]->x());
        QVERIFY(tiles[4]->y() > tiles[3]->y());
        auto *viewport = scroll->viewport();
        for (auto *tile : tiles) {
            const auto mapped = tile->mapTo(viewport, QPoint());
            QVERIFY(viewport->rect().contains(QRect(mapped, tile->size())));
            for (auto *other : tiles)
                if (other != tile)
                    QVERIFY(!tile->geometry().intersects(other->geometry()));
        }

        auto *settingsKey = button(home, "SETTINGS");
        auto *exitKey = button(home, "EXIT");
        QVERIFY(settingsKey && exitKey);
        QVERIFY(settingsKey->height() >= Theme::kControlHeight);
        QCOMPARE(settingsKey->height(), exitKey->height());
        QVERIFY(!settingsKey->geometry().intersects(exitKey->geometry()));
        tap(settingsKey, settingsKey->rect().center());
        auto *settings = qobject_cast<ProgramScreen *>(stack->currentWidget());
        QVERIFY(settings);
        QCOMPARE(settings->findChild<QLabel *>("programTitle")->text(), "SETTINGS");
        QCOMPARE(settings->findChild<QWidget *>("programBar")->height(), Theme::kSpi ? 40 : 46);
        QVERIFY(!window.statusBar()->isVisible());
        checkWidth(settings);
        preview(&window, "settings");
        auto routes = tiles;
        for (const auto *name : {"SESSIONS", "DEBUG", "ABOUT"}) {
            auto *row = button(settings, name);
            QVERIFY(row && row->height() >= Theme::px(48));
            QVERIFY(settings->rect().contains(QRect(row->mapTo(settings, QPoint()), row->size())));
            routes.append(row);
        }
        tap(settings->findChild<DeviceBadge *>());
        QVERIFY(stack->currentWidget()->findChild<DevicesProgram *>());
        tap(stack->currentWidget()->findChild<QToolButton *>("backButton"));
        QCOMPARE(stack->currentWidget(), settings);
        tap(settings->findChild<QToolButton *>("backButton"));
        QCOMPARE(stack->currentWidget(), home);

        auto *device = QTest::createTouchDevice();
        for (auto *tile : routes) {
            const bool nested = settings->isAncestorOf(tile);
            if (nested) {
                tap(settingsKey);
                QCOMPARE(stack->currentWidget(), settings);
            }
            if (tile->text() == "REMOTE") {
                // A short touch in the same scroll area must still open a program.
                const auto center = tile->mapTo(viewport, tile->rect().center());
                QTest::touchEvent(viewport, device).press(0, center, viewport);
                QTest::touchEvent(viewport, device).release(0, center, viewport);
                QTRY_VERIFY(stack->currentWidget() != home);
                QTest::qWait(200);
            } else {
                tap(tile, nested ? tile->rect().center() : QPoint(10, 8));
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
                        QVERIFY2(b->height() >= Theme::kControlHeight, qPrintable(b->text()));
                }
                for (auto *box : page->findChildren<QAbstractSpinBox *>()) {
                    if (!box->isVisible())
                        continue;
                    auto *editor = box->findChild<QLineEdit *>();
                    QVERIFY(editor && box->height() >= Theme::kControlHeight);
                    QVERIFY2(editor->fontMetrics().horizontalAdvance(box->text()) <= editor->width(),
                             qPrintable(box->text()));
                }
            }
            for (auto *badge : page->findChildren<DeviceBadge *>())
                QVERIFY(page->rect().contains(badge->mapTo(page, badge->rect().bottomRight())));
            page->setRxName({});
            page->setTxName({});
            if (auto *identifier = page->findChild<IdentifierProgram *>()) {
                using namespace std::chrono_literals;
                auto *band = identifier->findChild<QComboBox *>();
                auto *gate = identifier->findChild<QSpinBox *>();
                auto *dial = identifier->findChild<QWidget *>("identifierScope");
                QVERIFY(band && gate && dial);
                QCOMPARE(identifier->streamParams().frequencyHz, 433.92e6);
                QCOMPARE(identifier->thresholdDb(), -20.f);
                const auto idle = dial->grab().toImage();
                band->setCurrentIndex(4);
                gate->setValue(-46);
                QCOMPARE(identifier->streamParams().sampleRateHz, 10e6);
                QVERIFY(idle != dial->grab().toImage());
                preview(&window, "identifier-wide");
                band->setCurrentIndex(1);
                gate->setValue(-20);

                IdentifierScan scan;
                QSignalSpy start(identifier, &IdentifierProgram::startRequested);
                tap(button(page, "START"));
                QCOMPARE(start.count(), 1);
                QVERIFY(button(page, "START")); // hardware-free launch, no receiver selected
                scan.start(identifier->streamParams(), identifier->thresholdDb());
                identifier->setScan(scan);
                QVERIFY(!band->isVisible() && !gate->isVisible());
                QVERIFY(button(page, "STOP") && !button(page, "RESET"));
                window.statusBar()->showMessage("Scanning 433.920 MHz  ·  2 MS/s");
                const auto t = IdentifierScan::Clock::now();
                QVector<float> noise(2048);
                for (int j = 0; j < noise.size(); ++j)
                    noise[j] = -87.f + float((j * 47 + j * j) % 17) - (j % 9);
                for (const int bin : {303, 891, 1458}) {
                    for (int d = -45; d <= 45; ++d)
                        noise[bin + d] += (bin == 891 ? 41 : 26) * (1.f - std::abs(d) / 46.f);
                }
                noise[891] = -28.f;
                scan.observe(noise, t);
                identifier->setScan(scan);
                QTest::qWait(70);
                const auto first = dial->grab().toImage();
                QTest::qWait(90);
                QVERIFY(first != dial->grab().toImage()); // live sweep
                preview(&window, "identifier-search");
                auto burst = noise;
                burst[891] = -11.f;
                scan.observe(burst, t + 200ms);
                identifier->setScan(scan);
                window.statusBar()->showMessage("Measuring signal…");
                QTest::qWait(80);
                preview(&window, "identifier-burst");
                scan.observe(noise, t + 420ms);
                identifier->setScan(scan);
                window.statusBar()->showMessage("Identified 433.7901 MHz (-11.0 dB)");
                QTest::qWait(550);
                const auto locked = dial->grab().toImage();
                QTest::qWait(70);
                QCOMPARE(locked, dial->grab().toImage());
                preview(&window, "identifier-lock");
                QSignalSpy reset(identifier, &IdentifierProgram::resetRequested);
                tap(button(page, "RESET"));
                QCOMPARE(reset.count(), 1);
                scan.reset();
                identifier->setScan(scan);
                QVERIFY(!button(page, "RESET"));
                tap(button(page, "STOP"));
                QVERIFY(button(page, "START"));
                QCOMPARE(idle, dial->grab().toImage());
            }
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
            if (!Theme::kSpi && tile->text() == "LOOKING") {
                auto *plot = page->findChild<SpectrumWidget *>();
                auto *toggle = button(page, "Peak detection");
                QVERIFY(plot && toggle);
                const int initial = plot->height();
                tap(toggle, QPoint(10, toggle->height() / 2));
                QVERIFY(plot->height() < initial);
                tap(toggle, QPoint(10, toggle->height() / 2));
                QCOMPARE(plot->height(), initial);
            }
            if (tile->text() == "FOB") {
                auto *locked = button(page, "TX LOCKED");
                QVERIFY(locked && !locked->isEnabled());
                QVERIFY(button(page, "LIVE")->isChecked());
                tap(button(page, "TUNING"));
                if (!Theme::kSpi)
                    checkFormFits(page);
                preview(&window, "fob-tuning");
                checkWidth(page);
            }
            if (page->findChild<CaptureProgram *>()) {
                tap(page->findChild<DeviceBadge *>());
                QVERIFY(stack->currentWidget()->findChild<DevicesProgram *>());
                tap(stack->currentWidget()->findChild<QToolButton *>("backButton"));
                QCOMPARE(stack->currentWidget(), page);
                auto *fields = page->findChild<CaptureProgram *>();
                auto *mode = fields->findChild<QComboBox *>();
                const int manualHeight = fields->spectrumView()->height();
                mode->setCurrentIndex(1);
                QTest::qWait(50);
                if (!Theme::kSpi) {
                    checkFormFits(page);
                    QVERIFY(fields->spectrumView()->height() >= 180);
                    QVERIFY(manualHeight > fields->spectrumView()->height() + 100);
                    mode->setCurrentIndex(0);
                    QTRY_COMPARE(fields->spectrumView()->height(), manualHeight);
                    mode->setCurrentIndex(1);
                    QTRY_VERIFY(fields->spectrumView()->height() < manualHeight);
                }
                preview(&window, "capture-auto");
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
            }
            if (tile->text() == "FOB" || page->findChild<CaptureProgram *>()) {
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
            if (nested) {
                QCOMPARE(stack->currentWidget(), settings);
                tap(settings->findChild<QToolButton *>("backButton"));
            }
            QCOMPARE(stack->currentWidget(), home);
            QVERIFY(!window.statusBar()->isVisible());
        }
    }

private:
    QTemporaryDir m_data;
};

QTEST_MAIN(UiTest)
#include "UiTest.moc"
