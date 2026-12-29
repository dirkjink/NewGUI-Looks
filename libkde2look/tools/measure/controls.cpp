// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Has KDE 2 draw its controls, menus and windows in every state.
//
// Usage: controls <directory for the pictures>
//
// Runs in the container of the Dockerfile and is built there, with GCC 2.95.
// Takes pictures of the whole screen; names.txt says where each control lies
// on it.

#include <fstream.h>
#include <kaboutdata.h>
#include <kapp.h>
#include <kcmdlineargs.h>
#include <kglobalsettings.h>
#include <kmainwindow.h>
#include <kmenubar.h>
#include <qcheckbox.h>
#include <qcombobox.h>
#include <qcursor.h>
#include <qdatetime.h>
#include <qdialog.h>
#include <qgroupbox.h>
#include <qheader.h>
#include <qlabel.h>
#include <qlineedit.h>
#include <qlistview.h>
#include <qmainwindow.h>
#include <qobjectlist.h>
#include <qpixmap.h>
#include <qpopupmenu.h>
#include <qprogressbar.h>
#include <qpushbutton.h>
#include <qradiobutton.h>
#include <qscrollbar.h>
#include <qslider.h>
#include <qspinbox.h>
#include <qsplitter.h>
#include <qstatusbar.h>
#include <qstyle.h>
#include <qtabbar.h>
#include <qtabwidget.h>
#include <qtoolbar.h>
#include <qtoolbutton.h>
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
  }
}

static void take(const QString& name) {
  kapp->processEvents();
  QPixmap::grabWindow(qt_xrootwin()).save(out + "/" + name + ".png", "PNG");
}

static void say_place(const QWidget* widget) {
  const QPoint at = widget->mapToGlobal(QPoint(0, 0));
  names << widget->name() << ' ' << widget->className() << " wants "
        << widget->sizeHint().width() << ' ' << widget->sizeHint().height()
        << " at " << at.x() << ' ' << at.y() << ' ' << widget->width() << ' '
        << widget->height() << '\n';
}

static QWidget* place(QWidget* widget, int x, int y, int width = 0,
                      int height = 0) {
  const QSize wanted = widget->sizeHint();
  widget->setGeometry(x, y, width ? width : wanted.width(),
                      height ? height : wanted.height());
  return widget;
}

static void say_colors() {
  static const char* const roles[] = {
      "Foreground", "Button", "Light",      "Midlight",       "Dark",
      "Mid",        "Text",   "BrightText", "ButtonText",     "Base",
      "Background", "Shadow", "Highlight",  "HighlightedText"};
  static const char* const groups[] = {"active", "disabled", "inactive"};
  names << "style " << kapp->style().className() << '\n';
  names << "font " << kapp->font().family().latin1() << ' '
        << kapp->font().pointSize() << ", a line "
        << QFontMetrics(kapp->font()).height() << '\n';
  for (int group = 0; group < 3; group++) {
    for (int role = 0; role < 14; role++) {
      names << groups[group] << ' ' << roles[role] << ' '
            << kapp->palette()
                   .color(static_cast<QPalette::ColorGroup>(group),
                          static_cast<QColorGroup::ColorRole>(role))
                   .name()
                   .latin1()
            << '\n';
    }
  }
  names << "activeTitle " << KGlobalSettings::activeTitleColor().name().latin1()
        << ' ' << KGlobalSettings::activeTextColor().name().latin1() << '\n';
  names << "inactiveTitle "
        << KGlobalSettings::inactiveTitleColor().name().latin1() << ' '
        << KGlobalSettings::inactiveTextColor().name().latin1() << '\n';
}

static QPopupMenu* make_menu(KMainWindow* window) {
  QPopupMenu* first = 0;
  static const char* const titles[] = {"File", "Edit"};
  for (int i = 0; i < 2; i++) {
    QPopupMenu* menu = new QPopupMenu(window);
    menu->setCheckable(true);
    menu->insertItem("Open");
    menu->setItemChecked(menu->insertItem("Checked"), true);
    menu->insertSeparator();
    QPopupMenu* more = new QPopupMenu(menu);
    more->insertItem("One");
    menu->insertItem("More", more);
    menu->setItemEnabled(menu->insertItem("Disabled"), false);
    window->menuBar()->insertItem(titles[i], menu);
    first = first ? first : menu;
  }
  return first;
}

static QToolButton* make_tools(QMainWindow* window) {
  QToolBar* bar = new QToolBar(window);
  QToolButton* first = 0;
  static const char* const titles[] = {"A", "B"};
  for (int i = 0; i < 2; i++) {
    QToolButton* tool = new QToolButton(bar, "tool");
    tool->setText(titles[i]);
    tool->setAutoRaise(true);
    first = first ? first : tool;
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
        QPushButton* button = new QPushButton("OK", box, name.latin1());
        button->setToggleButton(on);
        button->setOn(on);
        widget = button;
      } else if (kind == 1) {
        QCheckBox* check = new QCheckBox("Check", box, name.latin1());
        check->setChecked(on);
        widget = check;
      } else {
        QRadioButton* radio = new QRadioButton("Radio", box, name.latin1());
        radio->setChecked(on);
        widget = radio;
      }
      place(widget, 10 + (100 * i), rows[kind], 80);
      widget->setDown(i == 2);
      widget->setEnabled(i < 4);
      made.of[kind][i] = widget;
    }
  }
  QPushButton* chosen = new QPushButton("OK", box, "default");
  chosen->setAutoDefault(true);
  chosen->setDefault(true);
  place(chosen, 610, 10, 80);
  QCheckBox* mixed = new QCheckBox("Mix", box, "mixed");
  mixed->setTristate();
  mixed->setNoChange();
  place(mixed, 610, 45, 80);
  // higher ones: how long the gradient is
  static const int places[][4] = {{600, 245, 60, 30},
                                  {670, 245, 60, 40},
                                  {620, 385, 60, 50},
                                  {690, 385, 60, 80}};
  for (int i = 0; i < 4; i++) {
    QPushButton* high = new QPushButton("OK", box, "high");
    place(high, places[i][0], places[i][1], places[i][2], places[i][3]);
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
};

static Fields make_fields(QWidget* box) {
  Fields made;
  static const int done[] = {40, 100, 0};
  for (int i = 0; i < 3; i++) {
    const int x = 10 + (100 * i);
    QLineEdit* edit = new QLineEdit("Text", box, "edit");
    made.edit[i] = place(edit, x, 100, 80);
    QComboBox* combo = new QComboBox(false, box, "combo");
    combo->insertItem("Name");
    made.combo[i] = place(combo, 300 + x, 100, 80);
    QComboBox* field = new QComboBox(true, box, "field");
    field->insertItem("Name");
    made.field[i] = place(field, 500 + x, 340, 80);
    QSpinBox* spin = new QSpinBox(box, "spin");
    spin->setValue(5);
    made.spin[i] = place(spin, 590 + (85 * i), 100, 60);
    QProgressBar* progress = new QProgressBar(100, box, "progress");
    progress->setProgress(done[i]);
    place(progress, x, 135, 90);
    QSlider* slider =
        new QSlider(0, 100, 10, 40, Qt::Horizontal, box, "slider");
    if (i == 1) {
      slider->setTickmarks(QSlider::Below);
      slider->setTickInterval(20);
    }
    made.slider[i] = place(slider, 10 + (130 * i), 170, 120);
    place(new QSlider(0, 100, 10, 40, Qt::Vertical, box, "upright"),
          620 + (40 * i), 140, 0, 100);
    QScrollBar* bar =
        new QScrollBar(0, 100, 5, 40, 40, Qt::Vertical, box, "bar");
    made.bar[i] = place(bar, 750 + (25 * i), 140, 0, 150);
    QScrollBar* level =
        new QScrollBar(0, 100, 5, 40, 40, Qt::Horizontal, box, "level");
    place(level, 10 + (170 * i), 205, 150);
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
  return made;
}

struct Views {
  QWidget* tabs;
  QListView* list;
  QWidget* handle;
};

static Views make_views(QWidget* box) {
  Views made;
  for (int i = 0; i < 2; i++) {
    QTabWidget* tabs = new QTabWidget(box, "tabs");
    tabs->setTabPosition(i == 0 ? QTabWidget::Top : QTabWidget::Bottom);
    tabs->addTab(new QWidget(tabs), "One");
    QWidget* two = new QWidget(tabs);
    tabs->addTab(two, "Two");
    tabs->addTab(new QWidget(tabs), "Three");
    tabs->showPage(two);
    tabs->setGeometry(10 + (220 * i), 240, 200, 90);
    if (i == 0) {
      made.tabs = tabs;
    }
  }
  QListView* list = new QListView(box, "list");
  list->addColumn("Name");
  list->addColumn("Size");
  list->setColumnWidth(0, 110);
  list->setRootIsDecorated(true);
  list->setShowSortIndicator(true);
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
    (new QFrame(splitter))->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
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
  wait_for(250);
}

static void leave() { move_to(1100, 700); }

static void hover(const QString& name, const QWidget* widget, int x, int y) {
  const QPoint at = widget->mapToGlobal(QPoint(x, y));
  move_to(at.x(), at.y());
  take("hover-" + name);
}

// A real press, also for the window manager; moving away first undoes it
static void press_at(const QString& name, int x, int y) {
  move_to(x, y);
  XTestFakeButtonEvent(qt_xdisplay(), 1, True, 0);
  XFlush(qt_xdisplay());
  wait_for(200);
  take("press-" + name);
  leave();
  XTestFakeButtonEvent(qt_xdisplay(), 1, False, 0);
  XFlush(qt_xdisplay());
  wait_for(100);
}

static void press(const QString& name, const QWidget* widget, int x, int y) {
  const QPoint at = widget->mapToGlobal(QPoint(x, y));
  press_at(name, at.x(), at.y());
}

static void focus(const QString& name, QWidget* widget) {
  widget->setFocusPolicy(QWidget::StrongFocus);
  widget->setFocus();
  wait_for(120);
  take("focus-" + name);
}

int main(int count, char** arguments) {
  KAboutData about("controls", "Controls", "1");
  out = arguments[1];
  KCmdLineArgs::init(1, arguments, &about);
  KApplication app;
  names.open((out + "/names.txt").latin1());
  say_colors();

  QMainWindow behind(0, "behind");
  behind.setCaption("Behind");
  behind.setGeometry(945, 60, 230, 100);
  behind.show();
  QDialog dialog(0, "dialog");
  dialog.setCaption("Dialog");
  dialog.setGeometry(945, 220, 230, 100);
  dialog.show();
  wait_for(300);
  KMainWindow window(0, "main");
  window.setCaption("Controls");
  QWidget* box = new QWidget(&window, "box");
  window.setCentralWidget(box);
  QPopupMenu* menu = make_menu(&window);
  QToolButton* tool = make_tools(&window);
  window.statusBar()->message("Status");
  const Buttons buttons = make_buttons(box);
  const Fields fields = make_fields(box);
  const Views views = make_views(box);
  app.setMainWidget(&window);
  window.setGeometry(44, 64, 860, 560);
  window.show();
  wait_for(1200);
  window.setActiveWindow();
  window.raise();
  box->setFocusPolicy(QWidget::StrongFocus);
  box->setFocus();
  leave();
  wait_for(300);
  QWidget* const windows[] = {&window, &behind, &dialog};
  for (int i = 0; i < 3; i++) {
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

  QHeader* header = views.list->header();
  QWidget* tab_bar = static_cast<QWidget*>(views.tabs->child(0, "QTabBar"));
  hover("button", buttons.of[0][1], 40, 10);
  hover("check", buttons.of[1][1], 6, 8);
  hover("radio", buttons.of[2][1], 6, 8);
  hover("edit", fields.edit[0], 40, 10);
  hover("combo", fields.combo[0], 40, 10);
  hover("spin", fields.spin[0], 52, 6);
  hover("slider", fields.slider[0], 50, 10);
  hover("bar", fields.bar[0], 8, 65);
  hover("bar-button", fields.bar[0], 8, 5);
  hover("tab", tab_bar, 20, 14);
  hover("tool", tool, 8, 8);
  hover("title", header, 30, 10);
  hover("menubar", window.menuBar(), 15, 8);
  leave();
  press("button", buttons.of[0][0], 40, 10);
  press("check", buttons.of[1][0], 6, 8);
  press("radio", buttons.of[2][0], 6, 8);
  press("bar", fields.bar[0], 8, 65);
  press("bar-button", fields.bar[0], 8, 5);
  press("spin", fields.spin[0], 52, 6);
  press("slider", fields.slider[0], 50, 10);
  press("tool", tool, 8, 8);
  press("title", header, 30, 10);
  focus("button", buttons.of[0][0]);
  focus("check", buttons.of[1][0]);
  focus("radio", buttons.of[2][0]);
  focus("edit", fields.edit[1]);
  focus("combo", fields.combo[1]);
  focus("spin", fields.spin[1]);
  focus("slider", fields.slider[1]);
  focus("list", views.list);
  focus("tab", tab_bar);
  box->setFocus();

  menu->popup(QPoint(300, 680));
  wait_for(200);
  take("menu-rest");
  move_to(320, 680 + 32);
  take("menu");
  move_to(320, 680 + 60);
  wait_for(300);
  take("menu-more");
  menu->hide();
  leave();
  press("menubar", window.menuBar(), 15, 8);
  wait_for(200);
  // the buttons in the title bar
  const QRect frame = window.frameGeometry();
  const int top = frame.y() + ((window.geometry().y() - frame.y()) / 2) + 1;
  static const int from_right[] = {12, 32, 50};
  for (int i = 0; i < 3; i++) {
    move_to(frame.x() + frame.width() - from_right[i], top);
    take(QString("hover-window-%1").arg(i));
  }
  for (int i = 0; i < 3; i++) {
    press_at(QString("window-%1").arg(i),
             frame.x() + frame.width() - from_right[i], top);
  }
  names.close();
  _exit(0);
}
