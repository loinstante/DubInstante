// CHECK-based test for the time grid of RythmoWidget: character i sits at
// i * charMs(), and that grid must survive what used to move the sync
// (font size, speed round-trips, long typing sessions).

#include "RythmoWidget.h"
#include "check.h"

#include <QApplication>
#include <QEventLoop>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QTimer>

namespace {

void press(RythmoWidget &w, int key, const QString &text = QString()) {
  QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, text);
  QApplication::sendEvent(&w, &event);
}

// The seek is debounced by 200 ms: returns the position it finally asks for,
// or -1 if nothing came. (No QSignalSpy: Qt6::Test is not a project dependency.)
qint64 waitForSeek(RythmoWidget &w) {
  qint64 position = -1;
  QEventLoop loop;
  QObject::connect(&w, &RythmoWidget::seekRequested, &loop, [&](qint64 ms) {
    position = ms;
    loop.quit();
  });
  QTimer::singleShot(1000, &loop, &QEventLoop::quit);
  loop.exec();
  return position;
}

} // namespace

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  RythmoTrackStyle style;
  const double cw16 = QFontMetricsF(style.font).horizontalAdvance('A');
  RythmoTrackStyle big = style;
  big.globalSize = 24;
  big.font.setPointSize(24);
  const double cw24 = QFontMetricsF(big.font).horizontalAdvance('A');
  CHECK(cw16 > 0.0 && cw24 > cw16);

  // --- 1. Empty band: the grid follows font and speed (legacy behaviour) ---
  {
    RythmoWidget w;
    CHECK(w.charMs() == cw16 * 1000.0 / 100);
    w.setTrackStyle(big);
    CHECK(w.charMs() == cw24 * 1000.0 / 100);
    w.setSpeed(200);
    CHECK(qFuzzyCompare(w.charMs(), cw24 * 1000.0 / 200));
  }

  // --- 2. Band with text: a size change no longer moves the sync ---
  {
    RythmoWidget w;
    w.setText("Bonjour");
    const double grid = w.charMs();
    w.setTrackStyle(big);
    CHECK(w.charMs() == grid);
    w.setTrackStyle(style);
    CHECK(w.charMs() == grid);

    // Speed rescales the grid and comes back to it
    w.setSpeed(137);
    CHECK(qFuzzyCompare(w.charMs(), grid * 100 / 137));
    w.setSpeed(100);
    CHECK(qFuzzyCompare(w.charMs(), grid));
  }

  // --- 3. A stored grid wins over the local font metrics; <= 0 derives it ---
  {
    RythmoWidget w;
    w.setText("x");
    w.setCharMs(96.5);
    CHECK(w.charMs() == 96.5);
    w.setCharMs(0.0);
    CHECK(w.charMs() == cw16 * 1000.0 / 100);
  }

  // --- 4. Typing stays on the grid: 108.33 ms cells, 300 characters.
  // Adding a truncated 108 ms per key used to end 100 ms (one cell) early.
  {
    RythmoWidget w;
    w.setCharMs(cw16 * 1000.0 / 120);
    int textChanges = 0;
    QObject::connect(&w, &RythmoWidget::textChanged, &w,
                     [&textChanges]() { ++textChanges; });
    const QString line = QString("abcdefghij").repeated(30);
    for (const QChar c : line)
      press(w, 0, QString(c));
    CHECK(w.text() == line); // no character skipped or swapped
    CHECK(textChanges == line.length());
    CHECK(waitForSeek(w) == qRound64(300 * w.charMs()));

    // Walking back 300 cells lands exactly on 0, then stays there
    for (int i = 0; i < 301; ++i)
      press(w, Qt::Key_Left);
    CHECK(waitForSeek(w) == 0);
  }

  // --- 5. Anti-domino mode (enabled by default): typing consumes spaces ---
  {
    RythmoWidget w;
    CHECK(w.isAntiDominoMode());
    w.setCharMs(100.0);
    w.setText("Hi    World");
    w.sync(200); // index 2 (first space after "Hi")

    int textChanges = 0;
    QObject::connect(&w, &RythmoWidget::textChanged, &w,
                     [&textChanges]() { ++textChanges; });

    // Single printable characters overwrite adjacent spaces without shifting
    press(w, 0, "!");
    CHECK(w.text() == "Hi!   World");
    CHECK(w.text().indexOf("World") == 6);
    press(w, 0, "?");
    CHECK(w.text() == "Hi!?  World");
    CHECK(w.text().indexOf("World") == 6);
    CHECK(waitForSeek(w) == 400);
    CHECK(textChanges == 2);

    // Multi-char input consumes remaining spaces then falls back to insert
    press(w, 0, "XYZ");
    CHECK(w.text() == "Hi!?XYZWorld");
    CHECK(waitForSeek(w) == 700);
    CHECK(textChanges == 3);

    // Typing past end pads with spaces and appends
    w.setText("ab");
    w.sync(500); // index 5
    press(w, 0, "z");
    CHECK(w.text() == "ab   z");
    CHECK(waitForSeek(w) == 600);
  }

  // --- 6. Anti-domino mode: typing in middle of a word inserts (fallback) ---
  {
    RythmoWidget w;
    w.setCharMs(100.0);
    w.setText("Hllo World");
    w.sync(100); // index 1 ('l', non-space)
    press(w, 0, "e");
    CHECK(w.text() == "Hello World");
    CHECK(waitForSeek(w) == 200);
  }

  // --- 7. Anti-domino mode: Backspace replaces in middle, removes at end ---
  {
    RythmoWidget w;
    w.setCharMs(100.0);
    w.setText("abc def");
    w.sync(200); // index 2 (will erase index 1: 'b')

    press(w, Qt::Key_Backspace);
    CHECK(w.text() == "a c def");
    CHECK(w.text().indexOf("def") == 4);
    CHECK(waitForSeek(w) == 100);

    // Backspace at exact end of text removes the last character cleanly
    w.sync(w.text().length() * 100);
    press(w, Qt::Key_Backspace);
    CHECK(w.text() == "a c de");
    CHECK(waitForSeek(w) == 600);

    // Backspace beyond end of text only moves cursor back without changing text
    int textChanges = 0;
    QObject::connect(&w, &RythmoWidget::textChanged, &w,
                     [&textChanges]() { ++textChanges; });
    w.sync(900); // beyond length 6
    press(w, Qt::Key_Backspace);
    CHECK(w.text() == "a c de");
    CHECK(textChanges == 0);
    CHECK(waitForSeek(w) == 800);
  }

  // --- 8. Anti-domino mode: Delete replaces in middle, removes at end ---
  {
    RythmoWidget w;
    w.setCharMs(100.0);
    w.setText("abc def");
    w.sync(100); // index 1 ('b')

    press(w, Qt::Key_Delete);
    CHECK(w.text() == "a c def");
    CHECK(w.text().indexOf("def") == 4);

    // Delete on the last character removes it cleanly
    w.sync((w.text().length() - 1) * 100);
    press(w, Qt::Key_Delete);
    CHECK(w.text() == "a c de");
  }

  // --- 9. Classic mode (anti-domino disabled): insert/remove shift text ---
  {
    RythmoWidget w;
    w.setAntiDominoMode(false);
    CHECK(!w.isAntiDominoMode());
    w.setCharMs(100.0);
    w.setText("Hi  World");

    // Typing over a space inserts and shifts downstream text right
    w.sync(200); // index 2 (' ')
    press(w, 0, "!");
    CHECK(w.text() == "Hi!  World");
    CHECK(w.text().indexOf("World") == 5);
    CHECK(waitForSeek(w) == 300);

    // Backspace in middle removes and shifts downstream text left
    press(w, Qt::Key_Backspace);
    CHECK(w.text() == "Hi  World");
    CHECK(w.text().indexOf("World") == 4);
    CHECK(waitForSeek(w) == 200);

    // Delete in middle removes and shifts downstream text left
    w.sync(100); // index 1 ('i')
    press(w, Qt::Key_Delete);
    CHECK(w.text() == "H  World");
    CHECK(w.text().indexOf("World") == 3);
  }

  return 0;
}
