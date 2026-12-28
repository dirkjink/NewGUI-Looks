// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows Deepin's controls (DTK 6 with its style "chameleon") in every state and
// writes their sizes and colors: a picture of each and, on the standard
// output, the colors along its middle row and middle column.
// Usage: deepin-measure <light|dark> <directory> [accent as #rrggbb]
//        deepin-measure <light|dark> <window|menu>

#include <DApplication>
#include <DDciIcon>
#include <DGuiApplicationHelper>
#include <DLineEdit>
#include <DMainWindow>
#include <DPalette>
#include <DPaletteHelper>
#include <DSpinBox>
#include <DStyle>
#include <DSuggestButton>
#include <DSwitchButton>
#include <DTitlebar>
#include <DWarningButton>
#include <QtWidgets>
#include <cstdio>
#include <functional>

DWIDGET_USE_NAMESPACE
DGUI_USE_NAMESPACE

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
  for (int i = 0; i < (name.startsWith("check") ? 60 : 12);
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
  const DPalette colors =
      DPaletteHelper::instance()->palette(qApp->activeWindow());
  const QMetaEnum roles = QMetaEnum::fromType<QPalette::ColorRole>();
  for (const auto group :
       {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
    for (int role = 0; role < QPalette::NColorRoles; role++) {
      std::printf("palette %d %s %s\n", group, roles.valueToKey(role),
                  qPrintable(name_of(qApp->palette().color(
                      group, QPalette::ColorRole(role)))));
    }
    for (int type = 1; type < DPalette::NColorTypes; type++) {
      std::printf(
          "dtk %d %s %s\n", group,
          QMetaEnum::fromType<DPalette::ColorType>().valueToKey(type),
          qPrintable(name_of(colors.color(group, DPalette::ColorType(type)))));
    }
  }
}

void controls() {
  every("button", button<QPushButton>("Button"));
  every("button-on", button<QPushButton>("Button", true, true));
  every("button-default", button<DSuggestButton>("Button"));
  every("button-warning", button<DWarningButton>("Button"));
  every("button-flat", [](QWidget* parent) {
    auto* const made = new QToolButton(parent);
    made->setText("Tool");
    made->setAutoRaise(true);
    return made;
  });
  for (const auto on : {Qt::Unchecked, Qt::Checked, Qt::PartiallyChecked}) {
    every(QString("check-%1").arg(int(on)), [on](QWidget* parent) {
      auto* const made = new QCheckBox(parent);
      made->setProperty("DTK_DISABLE_ANIMATION_CHECKBOX", true);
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
    every(QString("switch-%1").arg(on), [on](QWidget* parent) {
      auto* const made = new DSwitchButton(parent);
      made->setChecked(on);
      return made;
    });
  }
  every("field", [](QWidget* parent) { return new QLineEdit(parent); },
        {160, 36});
  show("field-invalid", rest,
       [](QWidget* parent) {
         auto* const made = new DLineEdit(parent);
         made->setAlert(true);
         return made;
       },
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

// A window that stays until it is told to end, for window.sh.
int main_window(bool show_menu) {
  // white below it, to see the shadow
  QWidget below;
  below.setAttribute(Qt::WA_X11NetWmWindowTypeDesktop);
  QPalette white;
  white.setColor(QPalette::Window, Qt::white);
  below.setPalette(white);
  below.setGeometry(0, 0, 1000, 700);
  below.show();
  settle();
  DMainWindow main;
  main.resize(640, 260);
  main.titlebar()->setTitle("Title");
  main.setWindowTitle("Title");
  main.setCentralWidget(new QWidget);
  main.move(200, 150);
  main.show();
  main.activateWindow();
  settle();
  main.resize(641, 260);  // lays the title out
  for (int i = 0; i < 20; i++) {
    settle();
  }
  std::printf("title bar %d radius %d\n", main.titlebar()->height(),
              main.windowRadius());
  for (const QWidget* const child : main.titlebar()->findChildren<QWidget*>()) {
    if (child->isVisible()) {
      const QPoint at = child->mapTo(&main, QPoint{});
      std::printf("  part %s %d,%d %dx%d\n", child->metaObject()->className(),
                  at.x(), at.y(), child->width(), child->height());
    }
  }
  std::fflush(stdout);
  // what lies on the screen by itself: a menu, and a tool tip below it
  QMenu menu;
  menu.addAction("Open");
  menu.addAction("Save");
  if (show_menu) {
    main.hide();
    menu.popup({200, 150});
    QToolTip::showText({400, 400}, "Tool tip");
  }
  return QApplication::exec();
}

// The icons of check boxes and radio buttons, 16 times their size: a check box
// that is on draws nothing without a screen, since its mark is an animation.
void icons() {
  const DDciIconPalette colors(QColor("#505050"), QColor("#ffffff"),
                               QColor("#0081ff"), QColor("#ffffff"));
  for (const char* const name :
       {"checkbox_checked", "checkbox_unchecked", "radio_checked"}) {
    const DDciIcon icon = DDciIcon::fromTheme(name);
    const auto theme = variant == "dark" ? DDciIcon::Dark : DDciIcon::Light;
    icon.pixmap(4, 64, theme, DDciIcon::Normal, colors)
        .save(directory + "/icon-" + name + "-" + variant + ".png");
  }
}

}  // namespace

int main(int count, char** arguments) {
  if (count < 3) {
    return 2;
  }
  qputenv("DTK_DISABLE_ANIMATION_CHECKBOX", "1");
  qputenv("DTK_DISABLE_ANIMATION_RADIOBUTTON", "1");
  std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14);
  DApplication application(count, arguments);
  variant = arguments[1];
  directory = arguments[2];
  auto* const helper = DGuiApplicationHelper::instance();
  helper->setPaletteType(variant == "dark" ? DGuiApplicationHelper::DarkType
                                           : DGuiApplicationHelper::LightType);
  QApplication::setStyle("chameleon");
  // what the desktop's platform theme does
  const auto type = variant == "dark" ? DGuiApplicationHelper::DarkType
                                      : DGuiApplicationHelper::LightType;
  QApplication::setPalette(helper->standardPalette(type));
  if (count > 3) {
    DPalette colors = helper->standardPalette(type);
    const QColor accent(arguments[3]);
    if (!accent.isValid()) {
      std::fprintf(stderr, "no color: %s\n", arguments[3]);
      return 2;
    }
    colors.setColor(QPalette::Highlight, accent);
    helper->setApplicationPalette(colors);
    QApplication::setPalette(colors);
  }
  QFont font("Noto Sans");
  font.setPointSizeF(10.5);  // the default of the desktop's settings
  QApplication::setFont(font);
  QApplication::setEffectEnabled(Qt::UI_AnimateMenu, false);
  std::printf("style %s font %s %g pt, %d px high\n",
              qPrintable(QApplication::style()->metaObject()->className()),
              qPrintable(QApplication::font().family()),
              QApplication::font().pointSizeF(),
              QFontMetrics(QApplication::font()).height());
  if (const QString what = arguments[2]; what == "window" || what == "menu") {
    return main_window(what == "menu");
  }
  palette();
  controls();
  views();
  menus();
  icons();
  std::fflush(stdout);
  return 0;
}
