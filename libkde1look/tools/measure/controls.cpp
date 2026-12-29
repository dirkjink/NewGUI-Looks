// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Has KDE 1 draw its controls, menus and windows in every state.
//
// Usage: controls <directory for the pictures>
//
// Runs in the container of the Dockerfile and is built there, with egcs 1.1.
// Takes pictures of the whole screen; names.txt says where each control lies
// on it.

#include <fstream.h>
#include <kapp.h>
#include <kcombo.h>
#include <kimgio.h>
#include <kmenubar.h>
#include <kprogress.h>
#include <kspinbox.h>
#include <kstatusbar.h>
#include <ktabctl.h>
#include <ktmainwindow.h>
#include <ktoolbar.h>
#include <qchkbox.h>
#include <qcombo.h>
#include <qdatetm.h>
#include <qdialog.h>
#include <qgrpbox.h>
#include <qlabel.h>
#include <qlined.h>
#include <qlistview.h>
#include <qobjcoll.h>
#include <qpixmap.h>
#include <qpopmenu.h>
#include <qprogressbar.h>
#include <qpushbt.h>
#include <qradiobt.h>
#include <qscrbar.h>
#include <qslider.h>
#include <qspinbox.h>
#include <qsplitter.h>
#include <qtooltip.h>
#include <unistd.h>

// X11 last: it defines names that Qt uses
#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#undef Below

static QString out;
static ofstream names;
static const char* const states[] = {"rest", "hover",    "pressed",
                                     "on",   "disabled", "disabledon"};

static void wait_for(int milliseconds) {
  QTime clock;
  clock.start();
  while (clock.elapsed() < milliseconds) {
    kapp->processEvents(10);
    usleep(2000);
  }
}

static void take(const char* name) {
  kapp->processEvents();
  QApplication::syncX();
  if (!QPixmap::grabWindow(qt_xrootwin())
           .save(out + "/" + name + ".png", "PNG")) {
    names << "cannot save " << name << '\n';
  }
}

static void say_place(const QWidget* widget) {
  const QPoint at = widget->mapToGlobal(QPoint(0, 0));
  names << (widget->name() ? widget->name() : "-") << ' ' << widget->className()
        << " wants " << widget->sizeHint().width() << ' '
        << widget->sizeHint().height() << " at " << at.x() << ' ' << at.y()
        << ' ' << widget->width() << ' ' << widget->height() << '\n';
}

static QWidget* place(QWidget* widget, int x, int y, int width = 0,
                      int height = 0) {
  const QSize wanted = widget->sizeHint();
  widget->setGeometry(x, y, width ? width : wanted.width(),
                      height ? height : wanted.height());
  return widget;
}

static void say_color(const char* name, const QColor& color) {
  char text[16];
  sprintf(text, "#%02x%02x%02x", color.red(), color.green(), color.blue());
  names << name << ' ' << text << '\n';
}

static void say_group(const char* name, const QColorGroup& group) {
  names << name << '\n';
  say_color("  foreground", group.foreground());
  say_color("  background", group.background());
  say_color("  light", group.light());
  say_color("  midlight", group.midlight());
  say_color("  dark", group.dark());
  say_color("  mid", group.mid());
  say_color("  text", group.text());
  say_color("  base", group.base());
}

static void say_colors() {
  names << "style " << (kapp->style() == WindowsStyle ? "Windows" : "Motif")
        << '\n';
  names << "font " << kapp->font()->family() << ' ' << kapp->font()->pointSize()
        << ", a line " << QFontMetrics(*kapp->font()).height() << '\n';
  say_group("normal", kapp->palette()->normal());
  say_group("disabled", kapp->palette()->disabled());
  say_color("active title", kapp->activeTitleColor);
  say_color("active text", kapp->activeTextColor);
  say_color("inactive title", kapp->inactiveTitleColor);
  say_color("inactive text", kapp->inactiveTextColor);
  say_color("select", kapp->selectColor);
  say_color("select text", kapp->selectTextColor);
}

static QPopupMenu* make_menu(KMenuBar* bar) {
  QPopupMenu* first = 0;
  static const char* const titles[] = {"File", "Edit"};
  for (int i = 0; i < 2; i++) {
    QPopupMenu* menu = new QPopupMenu;
    menu->setCheckable(true);
    menu->insertItem("Open");
    menu->setItemChecked(menu->insertItem("Checked"), true);
    menu->insertSeparator();
    QPopupMenu* more = new QPopupMenu;
    more->insertItem("One");
    menu->insertItem("More", more);
    menu->setItemEnabled(menu->insertItem("Disabled"), false);
    bar->insertItem(titles[i], menu);
    first = first ? first : menu;
  }
  return first;
}

// The buttons of each kind in the order of the states
struct Buttons {
  QButton* of[3][6];
};

static Buttons make_buttons(QWidget* box) {
  Buttons made;
  static const char* const kinds[] = {"button", "check", "radio"};
  static const int rows[] = {10, 45, 70};
  for (int kind = 0; kind < 3; kind++) {
    for (int i = 0; i < 6; i++) {
      const QString name = QString(kinds[kind]) + "-" + states[i];
      const bool on = i == 3 || i == 5;
      QButton* widget = 0;
      if (kind == 0) {
        QPushButton* button = new QPushButton("OK", box, name);
        button->setToggleButton(on);
        button->setOn(on);
        widget = button;
      } else if (kind == 1) {
        QCheckBox* check = new QCheckBox("Check", box, name);
        check->setChecked(on);
        widget = check;
      } else {
        QRadioButton* radio = new QRadioButton("Radio", box, name);
        radio->setChecked(on);
        widget = radio;
      }
      place(widget, 10 + (100 * i), rows[kind], 80);
      widget->setEnabled(i < 4);
      made.of[kind][i] = widget;
    }
  }
  return made;
}

// The first of each kind is at rest, the second gets the focus or is
// different, and the third is disabled
struct Fields {
  QWidget* edit[3];
  QWidget* combo[3];
  QWidget* field[3];
  QWidget* spin[3];
  QWidget* slider[3];
  QWidget* bar[3];
  QWidget* level[3];
};

static Fields make_fields(QWidget* box) {
  Fields made;
  static const int done[] = {40, 100, 0};
  for (int i = 0; i < 3; i++) {
    const int x = 10 + (100 * i);
    QLineEdit* edit = new QLineEdit(box, "edit");
    edit->setText("Text");
    made.edit[i] = place(edit, x, 100, 80, 24);
    QComboBox* combo = new QComboBox(false, box, "combo");
    combo->insertItem("Name");
    made.combo[i] = place(combo, 300 + x, 100, 80, 26);
    QComboBox* field = new QComboBox(true, box, "field");
    field->insertItem("Name");
    made.field[i] = place(field, 500 + x, 340, 80, 26);
    QSpinBox* spin = new QSpinBox(box, "spin");
    spin->setValue(5);
    made.spin[i] = place(spin, 590 + (85 * i), 100, 60, 24);
    KProgress* progress =
        new KProgress(0, 100, done[i], KProgress::Horizontal, box, "progress");
    place(progress, x, 135, 90, 20);
    QSlider* slider =
        new QSlider(0, 100, 10, 40, QSlider::Horizontal, box, "slider");
    if (i == 1) {
      slider->setTickmarks(QSlider::Below);
      slider->setTickInterval(20);
    }
    made.slider[i] = place(slider, 10 + (130 * i), 170, 120);
    place(new QSlider(0, 100, 10, 40, QSlider::Vertical, box, "upright"),
          620 + (40 * i), 140, 0, 100);
    QScrollBar* bar =
        new QScrollBar(0, 100, 5, 40, 40, QScrollBar::Vertical, box, "bar");
    made.bar[i] = place(bar, 750 + (25 * i), 140, 0, 150);
    QScrollBar* level =
        new QScrollBar(0, 100, 5, 40, 40, QScrollBar::Horizontal, box, "level");
    made.level[i] = place(level, 10 + (170 * i), 205, 150);
    if (i == 2) {
      edit->setEnabled(false);
      combo->setEnabled(false);
      field->setEnabled(false);
      spin->setEnabled(false);
      slider->setEnabled(false);
      level->setEnabled(false);
      bar->setRange(0, 0);
    }
  }
  // KDE's own spin box, and the progress bar of Qt
  KNumericSpinBox* number = new KNumericSpinBox(box, "number");
  number->setRange(0, 9);
  number->setValue(5);
  number->setGeometry(600, 440, 60, 24);
  QProgressBar* blocks = new QProgressBar(100, box, "blocks");
  blocks->setProgress(40);
  blocks->setGeometry(690, 440, 100, 20);
  KProgress* pieces =
      new KProgress(0, 100, 40, KProgress::Horizontal, box, "pieces");
  pieces->setBarStyle(KProgress::Blocked);
  pieces->setGeometry(600, 475, 90, 20);
  return made;
}

// Makes the protected function that turns the pages public
class Tabs : public KTabCtl {
 public:
  Tabs(QWidget* parent, const char* name) : KTabCtl(parent, name) {}
  void turn_to(int page) { showTab(page); }
};

struct Views {
  Tabs* tabs;
  QListView* list;
};

static Views make_views(QWidget* box) {
  Views made;
  for (int i = 0; i < 2; i++) {
    Tabs* tabs = new Tabs(box, "tabs");
    tabs->setShape(i == 0 ? QTabBar::RoundedAbove : QTabBar::RoundedBelow);
    static const char* const titles[] = {"One", "Two", "Three"};
    for (int page = 0; page < 3; page++) {
      tabs->addTab(new QWidget(tabs), titles[page]);
    }
    tabs->setGeometry(10 + (220 * i), 240, 200, 90);
    tabs->turn_to(1);
    if (i == 0) {
      made.tabs = tabs;
    }
  }
  QListView* list = new QListView(box, "list");
  list->addColumn("Name");
  list->addColumn("Size");
  list->setColumnWidth(0, 110);
  list->setRootIsDecorated(true);
  list->setGeometry(10, 340, 200, 110);
  QListViewItem* first = new QListViewItem(list, "Alpha", "1");
  new QListViewItem(first, "Child", "2");
  new QListViewItem(new QListViewItem(list, "Beta", "3"), "Child", "4");
  first->setOpen(true);
  list->setCurrentItem(first);
  list->setSelected(first, true);
  made.list = list;
  QGroupBox* group = new QGroupBox("Group", box, "group");
  group->setGeometry(230, 340, 120, 80);
  QSplitter* splitter = new QSplitter(box, "splitter");
  for (int pane = 0; pane < 2; pane++) {
    (new QFrame(splitter))->setFrameStyle(QFrame::WinPanel | QFrame::Sunken);
  }
  splitter->setGeometry(370, 340, 120, 80);
  QFrame* line = new QFrame(box, "line");
  line->setFrameStyle(QFrame::HLine | QFrame::Sunken);
  line->setGeometry(510, 380, 100, 4);
  place(new QLabel("Label", box, "label"), 510, 390);
  QLabel* off = new QLabel("Label", box, "label-off");
  off->setEnabled(false);
  place(off, 560, 390);
  return made;
}

static void move_to(int x, int y) {
  XTestFakeMotionEvent(qt_xdisplay(), -1, x, y, 0);
  XFlush(qt_xdisplay());
  wait_for(200);
}

static void leave() { move_to(1100, 800); }

static void hover(const char* name, const QWidget* widget, int x, int y) {
  const QPoint at = widget->mapToGlobal(QPoint(x, y));
  move_to(at.x(), at.y());
  take(QString("hover-") + name);
}

// A real press, also for the window manager; moving away first undoes it
static void press_at(const char* name, int x, int y) {
  move_to(x, y);
  XTestFakeButtonEvent(qt_xdisplay(), 1, True, 0);
  XFlush(qt_xdisplay());
  wait_for(200);
  take(QString("press-") + name);
  leave();
  XTestFakeButtonEvent(qt_xdisplay(), 1, False, 0);
  XFlush(qt_xdisplay());
  wait_for(100);
}

static void press(const char* name, const QWidget* widget, int x, int y) {
  const QPoint at = widget->mapToGlobal(QPoint(x, y));
  press_at(name, at.x(), at.y());
}

// Makes the protected function for the focus public
class Focus : public QWidget {
 public:
  static void on(QWidget* widget) {
    static_cast<Focus*>(widget)->setFocusPolicy(QWidget::StrongFocus);
    widget->setFocus();
  }
};

static void focus(const char* name, QWidget* widget) {
  Focus::on(widget);
  wait_for(120);
  take(QString("focus-") + name);
}

int main(int count, char** arguments) {
  out = arguments[1];
  KApplication app(count, arguments, "controls");
  kimgioRegister();
  names.open(out + "/names.txt");
  say_colors();

  KTMainWindow behind("behind");
  behind.setCaption("Behind");
  behind.setGeometry(945, 60, 230, 100);
  behind.show();
  QDialog dialog(0, "dialog");
  dialog.setCaption("Dialog");
  dialog.setGeometry(945, 220, 230, 100);
  // only dialogs show which button is the default one
  QPushButton* chosen = new QPushButton("OK", &dialog, "dialog-default");
  chosen->setDefault(true);
  place(chosen, 10, 10, 80);
  QPushButton* other = new QPushButton("Cancel", &dialog, "dialog-other");
  other->setAutoDefault(false);
  place(other, 110, 10, 80);
  QToolTip::add(other, "Tip");
  dialog.show();
  QDialog fixed(0, "fixed");
  fixed.setCaption("Fixed");
  fixed.setFixedSize(230, 100);
  fixed.show();
  wait_for(300);
  // the window manager asks for the place itself when it is new
  fixed.move(945, 380);
  wait_for(200);
  KTMainWindow window("main");
  window.setCaption("Controls");
  KMenuBar menus(&window, "menus");
  QPopupMenu* menu = make_menu(&menus);
  window.setMenu(&menus);
  KToolBar tools(&window, "tools");
  QPixmap picture(16, 16);
  picture.fill(QColor(255, 0, 0));
  tools.insertButton(picture, 1);
  tools.insertButton(picture, 2);
  tools.insertSeparator();
  tools.insertButton(picture, 3, false);
  window.addToolBar(&tools);
  KStatusBar status(&window, "status");
  status.insertItem("Status", 1);
  window.setStatusBar(&status);
  QWidget* box = new QWidget(&window, "box");
  window.setView(box, false);
  const Buttons buttons = make_buttons(box);
  const Fields fields = make_fields(box);
  const Views views = make_views(box);
  app.setMainWidget(&window);
  window.setGeometry(44, 64, 860, 620);
  window.show();
  wait_for(1200);
  window.setActiveWindow();
  window.raise();
  Focus::on(box);
  leave();
  // both are on only in the picture of their state
  buttons.of[0][2]->setText("OK");
  wait_for(300);
  QWidget* const windows[] = {&window, &behind, &dialog, &fixed};
  for (int i = 0; i < 4; i++) {
    const QRect frame = windows[i]->frameGeometry();
    names << "frame " << frame.x() << ' ' << frame.y() << ' ' << frame.width()
          << ' ' << frame.height() << ' ';
    say_place(windows[i]);
  }
  QObjectList* all = window.queryList("QWidget");
  for (QObject* one = all->first(); one != 0; one = all->next()) {
    say_place(static_cast<QWidget*>(one));
  }
  delete all;
  take("plain");

  hover("button", buttons.of[0][1], 40, 10);
  hover("bar", fields.bar[0], 8, 65);
  hover("tool", &tools, 24, 12);
  hover("menubar", &menus, 25, 10);
  hover("other", other, 20, 10);
  hover("other", other, 24, 12);
  wait_for(2000);
  take("tip");
  leave();
  press("button", buttons.of[0][0], 40, 10);
  press("check", buttons.of[1][0], 6, 8);
  press("radio", buttons.of[2][0], 6, 8);
  press("bar", fields.bar[0], 8, 65);
  press("bar-button", fields.bar[0], 8, 5);
  press("spin", fields.spin[0], 52, 6);
  press("number", box, 652, 446);
  press("slider", fields.slider[0], 50, 10);
  press("tool", &tools, 24, 12);
  press("title", views.list, 30, 10);
  focus("button", buttons.of[0][0]);
  focus("check", buttons.of[1][0]);
  focus("radio", buttons.of[2][0]);
  focus("edit", fields.edit[1]);
  focus("combo", fields.combo[1]);
  focus("field", fields.field[1]);
  focus("spin", fields.spin[1]);
  focus("slider", fields.slider[1]);
  focus("bar", fields.bar[1]);
  focus("list", views.list);
  Focus::on(box);

  menu->popup(QPoint(300, 740));
  wait_for(200);
  take("menu-rest");
  move_to(320, 740 + 12);
  move_to(322, 740 + 34);
  take("menu");
  move_to(320, 740 + 62);
  wait_for(400);
  take("menu-more");
  menu->hide();
  leave();
  press("menubar", &menus, 25, 10);
  wait_for(200);
  // the buttons in the title bar: from the left and from the right
  const QRect frame = window.frameGeometry();
  names << "frame now " << frame.x() << ' ' << frame.y() << ' ' << frame.width()
        << ' ' << frame.height() << '\n';
  const int top = frame.y() + ((window.geometry().y() - frame.y()) / 2) + 1;
  static const int from_right[] = {14, 34, 54};
  for (int i = 0; i < 3; i++) {
    QString name;
    name.sprintf("window-%d", i);
    const int x = frame.x() + frame.width() - from_right[i];
    move_to(x, top);
    take(QString("hover-") + name);
    press_at(name, x, top);
  }
  move_to(frame.x() + 14, top);
  take("hover-window-left");
  names.close();
  _exit(0);
}
