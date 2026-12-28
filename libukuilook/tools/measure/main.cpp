// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows UKUI's controls (Qt 6 with the style "ukui") in every state and
// writes their sizes and colors: a picture of each and, on the standard
// output, the colors along its middle row and middle column.
// Usage: ukui-measure <light|dark> <directory>
//        ukui-measure <light|dark> <window|menu|inactive>

#include <QtWidgets>
#include <cstdio>
#include <functional>

namespace {

QString directory;
QString variant;
constexpr int room = 12;

QString name_of(const QColor& color) {
  return color.alpha() == 255 ? color.name().toUpper()
                              : color.name(QColor::HexArgb).toUpper();
}

// The colors along a line of the picture: where each begins.
void profile(const QImage& image, bool across, int at) {
  std::printf("  %s%d", across ? "H" : "V", at);
  QRgb last = 0;
  std::fflush(stdout);
  const int length = across ? image.width() : image.height();
  for (int i = 0; i < length; i++) {
    const QRgb pixel = across ? image.pixel(i, at) : image.pixel(at, i);
    if (i == 0 || pixel != last) {
      std::printf(" %d:%s", i - room,
                  qPrintable(name_of(QColor::fromRgba(pixel))));
    }
    last = pixel;
  }
  std::printf("\n");
}

void settle() {
  for (int i = 0; i < 4; i++) {
    QCoreApplication::sendPostedEvents();
    QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  }
}

struct State {
  const char* name;
  bool hover = false;
  bool pressed = false;
  bool focus = false;
  bool enabled = true;
};
constexpr State rest{.name = "rest"};
constexpr State hover{.name = "hover", .hover = true};
constexpr State pressed{.name = "pressed", .hover = true, .pressed = true};
constexpr State focus{.name = "focus", .focus = true};
constexpr State disabled{.name = "disabled", .enabled = false};

using Make = std::function<QWidget*(QWidget*)>;

void hover_at(QWidget* widget, const QPoint& where) {
  widget->setAttribute(Qt::WA_UnderMouse);
  QEnterEvent enter(where, where, widget->mapToGlobal(where));
  QCoreApplication::sendEvent(widget, &enter);
  QHoverEvent over(QEvent::HoverEnter, where, widget->mapToGlobal(where),
                   {-1, -1});
  QCoreApplication::sendEvent(widget, &over);
  QHoverEvent move(QEvent::HoverMove, where, widget->mapToGlobal(where),
                   {-1, -1});
  QCoreApplication::sendEvent(widget, &move);
}

void show(const QString& name, const State& state, const Make& make,
          QSize size = {}) {
  QWidget window;
  window.setFocusPolicy(Qt::StrongFocus);
  QWidget* const widget = make(&window);
  const QSize hint = widget->sizeHint();
  widget->resize(size.isValid() ? size : hint);
  widget->move(room, room);
  widget->setEnabled(state.enabled);
  window.resize(widget->width() + 2 * room, widget->height() + 2 * room);
  window.show();
  window.activateWindow();
  settle();
  if (state.focus) {
    widget->setFocus(Qt::TabFocusReason);
  } else {
    window.setFocus();
  }
  if (state.hover) {
    hover_at(widget, widget->rect().center());
  }
  if (state.pressed) {
    const QPointF where = widget->rect().center();
    QMouseEvent press(QEvent::MouseButtonPress, where,
                      widget->mapToGlobal(where), Qt::LeftButton,
                      Qt::LeftButton, {});
    QCoreApplication::sendEvent(widget, &press);
  }
  settle();
  for (int i = 0;
       i < (name.startsWith("check") || name.startsWith("radio") ? 60 : 12);
       i++) {  // animations
    settle();
    QThread::msleep(10);
  }
  settle();
  const QImage image =
      window.grab().toImage().convertToFormat(QImage::Format_ARGB32);
  const QString title = name + "-" + state.name;
  image.save(directory + "/" + title + "-" + variant + ".png");
  std::printf("%s hint %dx%d size %dx%d\n", qPrintable(title), hint.width(),
              hint.height(), widget->width(), widget->height());
  profile(image, true, image.height() / 2);
  profile(image, false, image.width() / 2);
}

void every(const QString& name, const Make& make, QSize size = {}) {
  for (const State& state : {rest, hover, pressed, focus, disabled}) {
    show(name, state, make, size);
  }
}

void report(QWidget& window, const QString& title) {
  const QImage image =
      window.grab().toImage().convertToFormat(QImage::Format_ARGB32);
  image.save(directory + "/" + title + "-" + variant + ".png");
  std::printf("%s size %dx%d\n", qPrintable(title), window.width(),
              window.height());
  profile(image, true, image.height() / 2);
  profile(image, false, image.width() / 2);
}

// A scroll bar fades away unless its view always wants one.
void scroll_bar(const QString& name, const State& state, Qt::Orientation way) {
  const bool across = way == Qt::Horizontal;
  QScrollArea area;
  area.setFrameShape(QFrame::NoFrame);
  auto* const inside = new QWidget;
  inside->resize(across ? QSize{400, 50} : QSize{50, 400});
  area.setWidget(inside);
  area.setHorizontalScrollBarPolicy(across ? Qt::ScrollBarAlwaysOn
                                           : Qt::ScrollBarAlwaysOff);
  area.setVerticalScrollBarPolicy(across ? Qt::ScrollBarAlwaysOff
                                         : Qt::ScrollBarAlwaysOn);
  area.resize(across ? QSize{200, 80} : QSize{80, 200});
  area.show();
  area.activateWindow();
  settle();
  QScrollBar* const bar =
      across ? area.horizontalScrollBar() : area.verticalScrollBar();
  bar->setValue(bar->maximum() / 2);
  bar->setEnabled(state.enabled);
  if (state.hover) {
    hover_at(bar, bar->rect().center());
  }
  bar->setSliderDown(state.pressed);
  for (int i = 0; i < 20; i++) {
    settle();
    QThread::msleep(10);
  }
  report(area, name + "-" + state.name);
  const QImage image = area.grab().toImage();
  profile(image, across, (across ? image.height() : image.width()) - 6);
  std::printf("  bar %dx%d at %d,%d\n", bar->width(), bar->height(),
              bar->parentWidget()->x(), bar->parentWidget()->y());
}

template <class Button>
Make button(const QString& text, bool checkable = false, bool on = false) {
  return [=](QWidget* parent) {
    auto* const made = new Button(parent);
    made->setText(text);
    made->setCheckable(checkable);
    made->setChecked(on);
    return made;
  };
}

void palette() {
  const QMetaEnum roles = QMetaEnum::fromType<QPalette::ColorRole>();
  for (const auto group :
       {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
    for (int role = 0; role < QPalette::NColorRoles; role++) {
      std::printf("palette %d %s %s\n", group, roles.valueToKey(role),
                  qPrintable(name_of(QApplication::palette().color(
                      group, QPalette::ColorRole(role)))));
    }
  }
}

void controls() {
  every("button", button<QPushButton>("Button"));
  every("button-on", button<QPushButton>("Button", true, true));
  every("button-default", [](QWidget* parent) {
    auto* const made = new QPushButton("Button", parent);
    made->setDefault(true);
    return made;
  });
  every("button-important", [](QWidget* parent) {
    auto* const made = new QPushButton("Button", parent);
    made->setProperty("isImportant", true);
    return made;
  });
  every("button-flat", [](QWidget* parent) {
    auto* const made = new QToolButton(parent);
    made->setText("Tool");
    made->setAutoRaise(true);
    return made;
  });
  for (const auto on : {Qt::Unchecked, Qt::Checked, Qt::PartiallyChecked}) {
    every(QString("check-%1").arg(int(on)), [on](QWidget* parent) {
      auto* const made = new QCheckBox(parent);
      made->setTristate(on == Qt::PartiallyChecked);
      QTimer::singleShot(30, made, [made, on] { made->setCheckState(on); });
      return made;
    });
  }
  for (const bool on : {false, true}) {
    every(QString("radio-%1").arg(on), [on](QWidget* parent) {
      auto* const made = new QRadioButton(parent);
      made->setChecked(on);
      return made;
    });
  }
  every("field", [](QWidget* parent) { return new QLineEdit(parent); },
        {160, 36});
  every("drop-down",
        [](QWidget* parent) {
          auto* const made = new QComboBox(parent);
          made->addItems({"Name", "Size"});
          return made;
        },
        {160, 36});
  every("spinner", [](QWidget* parent) { return new QSpinBox(parent); },
        {120, 36});
  for (const auto way : {Qt::Horizontal, Qt::Vertical}) {
    const QString side = way == Qt::Horizontal ? "h" : "v";
    every(
        "slider-" + side,
        [way](QWidget* parent) {
          auto* const made = new QSlider(way, parent);
          made->setRange(0, 100);
          made->setValue(40);
          return made;
        },
        way == Qt::Horizontal ? QSize{200, 40} : QSize{40, 200});
    for (const State& state : {rest, hover, pressed, disabled}) {
      scroll_bar("scroll-" + side, state, way);
    }
  }
  show("progress", rest, [](QWidget* parent) {
    auto* const made = new QProgressBar(parent);
    made->setValue(40);
    made->setTextVisible(false);
    return made;
  });
  show("progress-disabled", disabled, [](QWidget* parent) {
    auto* const made = new QProgressBar(parent);
    made->setValue(40);
    made->setTextVisible(false);
    return made;
  });
  show("group", rest,
       [](QWidget* parent) { return new QGroupBox("Group", parent); },
       {200, 100});
  show("link", rest, [](QWidget* parent) {
    return new QLabel("<a href='x'>Link</a>", parent);
  });
  for (const auto side : {QTabWidget::North, QTabWidget::West}) {
    show(QString("tabs-%1").arg(int(side)), rest,
         [side](QWidget* parent) {
           auto* const made = new QTabWidget(parent);
           made->setTabPosition(side);
           for (const char* title : {"General", "Look", "Sharing"}) {
             made->addTab(new QWidget, title);
           }
           made->setCurrentIndex(1);
           return made;
         },
         {320, 160});
  }
}

void views() {
  for (const State& state : {rest, focus, disabled}) {
    show("list", state,
         [](QWidget* parent) {
           auto* const made = new QListWidget(parent);
           for (const char* text : {"One", "Two", "Three", "Four"}) {
             made->addItem(text);
           }
           made->setCurrentRow(1);
           hover_at(made->viewport(),
                    {40, made->visualItemRect(made->item(2)).center().y()});
           return made;
         },
         {200, 180});
    show("table", state,
         [](QWidget* parent) {
           auto* const made = new QTreeWidget(parent);
           made->setHeaderLabels({"Name", "Size"});
           for (const char* text : {"One", "Two", "Three"}) {
             auto* const item = new QTreeWidgetItem(made, {text, "1"});
             new QTreeWidgetItem(item, {"Child", "2"});
           }
           made->topLevelItem(0)->setExpanded(true);
           made->setCurrentItem(made->topLevelItem(1));
           return made;
         },
         {260, 220});
  }
}

void window_of(QWidget& window, const QString& name) {
  window.show();
  window.activateWindow();
  settle();
  report(window, name);
}

void menus() {
  QMenu menu;
  menu.addAction("Open");
  QAction* const chosen = menu.addAction("Save");
  menu.addSeparator();
  QAction* const mark = menu.addAction("Mark");
  mark->setCheckable(true);
  mark->setChecked(true);
  menu.addAction("Off")->setEnabled(false);
  menu.addMenu("More");
  menu.setActiveAction(chosen);
  window_of(menu, "menu");
  for (const QAction* action : menu.actions()) {
    const QRect at = menu.actionGeometry(const_cast<QAction*>(action));
    std::printf("  item %d,%d %dx%d\n", at.x(), at.y(), at.width(),
                at.height());
  }
  QMenuBar bar;
  QMenu* const file = bar.addMenu("File");
  bar.addMenu("Edit");
  bar.show();
  settle();
  bar.setActiveAction(file->menuAction());
  settle();
  file->hide();
  report(bar, "menu-bar");
}

// A window that stays until it is told to end, for window.sh: on white, to see
// its shadow; "menu" opens a menu over it, "inactive" a small window that takes
// the focus.
int main_window(const QString& what) {
  QWidget below;
  below.setWindowFlag(Qt::FramelessWindowHint);
  QPalette white;
  white.setColor(QPalette::Window, Qt::white);
  below.setPalette(white);
  below.resize(1100, 800);
  below.showMaximized();
  settle();
  QThread::msleep(500);
  QMainWindow main;
  main.resize(640, 260);
  main.setWindowTitle("Title");
  main.setCentralWidget(new QWidget);
  main.show();
  settle();
  QThread::msleep(500);
  settle();
  QMenu menu;
  menu.addAction("Open");
  menu.addAction("Save");
  QWidget other;
  other.resize(100, 40);
  if (what == "menu") {
    menu.popup(main.mapToGlobal(QPoint{100, 60}));
  } else if (what == "inactive") {
    other.show();
  }
  return QApplication::exec();
}

}  // namespace

int main(int count, char** arguments) {
  if (count < 3) {
    return 2;
  }
  std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14);
  QApplication application(count, arguments);
  variant = arguments[1];
  directory = arguments[2];
  QApplication::setEffectEnabled(Qt::UI_AnimateMenu, false);
  // what the desktop's platform theme does with a running settings service
  QApplication::setPalette(QApplication::style()->standardPalette());
  std::printf("style %s font %s %g pt, %d px high\n",
              qPrintable(QApplication::style()->metaObject()->className()),
              qPrintable(QApplication::font().family()),
              QApplication::font().pointSizeF(),
              QFontMetrics(QApplication::font()).height());
  if (const QString what = arguments[2];
      what == "window" || what == "menu" || what == "inactive") {
    return main_window(what);
  }
  palette();
  controls();
  views();
  menus();
  std::fflush(stdout);
  return 0;
}
