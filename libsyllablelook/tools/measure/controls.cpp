// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

// Shows Syllable's controls in their states in one window, and behind it others
// to measure the frames of windows (docs/looks/syllable-look.md, "Measuring
// again"). Usage: controls controls|frames|sizes

#include <gui/button.h>
#include <gui/checkbox.h>
#include <gui/checkmenu.h>
#include <gui/dropdownmenu.h>
#include <gui/frameview.h>
#include <gui/listview.h>
#include <gui/menu.h>
#include <gui/progressbar.h>
#include <gui/radiobutton.h>
#include <gui/scrollbar.h>
#include <gui/separator.h>
#include <gui/slider.h>
#include <gui/spinner.h>
#include <gui/splitter.h>
#include <gui/statusbar.h>
#include <gui/stringview.h>
#include <gui/tabview.h>
#include <gui/textview.h>
#include <gui/treeview.h>
#include <gui/window.h>
#include <util/application.h>
#include <util/message.h>

#include <stdio.h>
#include <string.h>

using namespace os;

namespace {

Rect area(float x, float y, float width, float height) {
  // the edges of a rectangle of Syllable are inside it
  return Rect(x, y, x + width - 1, y + height - 1);
}

// The surface below all: in the color of windows, as in Syllable's programs.
class Face : public View {
 public:
  explicit Face(const Rect& frame)
      : View(frame, "face", CF_FOLLOW_ALL, WID_WILL_DRAW) {}
  virtual void Paint(const Rect& update) {
    FillRect(update, get_default_color(COL_NORMAL));
  }
};

ListViewStringRow* row(const char* one, const char* two) {
  ListViewStringRow* made = new ListViewStringRow;
  made->AppendString(one);
  made->AppendString(two);
  return made;
}

TreeViewStringNode* node(const char* text, int indent) {
  TreeViewStringNode* made = new TreeViewStringNode;
  made->AppendString(text);
  made->SetIndent(indent);
  return made;
}

void add_buttons(View* face, Window* window) {
  const char* const names[] = {"Button", "Disabled", "Default", "On", "Off"};
  for (int i = 0; i < 5; i++) {
    Button* button = new Button(area(20 + 100 * i, 40, 80, 24), names[i],
                                names[i], new Message(100 + i), CF_FOLLOW_NONE);
    face->AddChild(button, true);
    button->SetEnable(i != 1);
    if (i >= 3) {
      button->SetInputMode(Button::InputModeToggle);
      button->SetValue(i == 3, false);
    }
    if (i == 2) {
      window->SetDefaultButton(button);
    }
  }
}

void add_marks(View* face) {
  const char* const names[] = {"Off", "On", "Off, disabled", "On, disabled"};
  for (int i = 0; i < 4; i++) {
    CheckBox* box = new CheckBox(area(20 + 120 * i, 80, 110, 20), names[i],
                                 names[i], new Message(200), CF_FOLLOW_NONE);
    face->AddChild(box, true);
    box->SetValue(i % 2 == 1, false);
    box->SetEnable(i < 2);
  }
  // those of one view belong together
  for (int i = 0; i < 4; i++) {
    View* own = new Face(area(20 + 120 * i, 106, 110, 20));
    face->AddChild(own);
    RadioButton* radio = new RadioButton(area(0, 0, 110, 20), names[i],
                                         names[i], new Message(201));
    own->AddChild(radio, true);
    radio->SetValue(i % 2 == 1, false);
    radio->SetEnable(i < 2);
  }
}

void add_fields(View* face) {
  for (int i = 0; i < 3; i++) {
    TextView* field = new TextView(area(20 + 120 * i, 136, 100, 22), "field",
                                   "Text", CF_FOLLOW_NONE);
    face->AddChild(field, true);
    field->SetEnable(i != 1);
    field->SetReadOnly(i == 2);
  }
  for (int i = 0; i < 2; i++) {
    Spinner* spinner = new Spinner(area(380 + 80 * i, 136, 70, 22), "spinner",
                                   3, new Message(202), CF_FOLLOW_NONE);
    face->AddChild(spinner, true);
    spinner->SetEnable(i == 0);
  }
  for (int i = 0; i < 3; i++) {
    DropdownMenu* menu = new DropdownMenu(area(20 + 120 * i, 170, 100, 22),
                                          "drop", CF_FOLLOW_NONE);
    face->AddChild(menu, true);
    menu->AppendItem("Name");
    menu->AppendItem("Size");
    menu->AppendItem("Kind");
    menu->SetSelection(0, false);
    menu->SetReadOnly(i != 2);
    menu->SetEnable(i != 1);
  }
}

void add_sliders(View* face) {
  const Slider::knob_mode knobs[] = {Slider::KNOB_SQUARE, Slider::KNOB_TRIANGLE,
                                     Slider::KNOB_DIAMOND, Slider::KNOB_SQUARE};
  for (int i = 0; i < 4; i++) {
    Slider* slider =
        new Slider(area(20 + 130 * i, 204, 120, 30), "slider", new Message(203),
                   i == 3 ? 0 : Slider::TICKS_BELOW, 5, knobs[i]);
    face->AddChild(slider, true);
    slider->SetValue(0.5F, false);
    slider->SetEnable(i != 3);
  }
  Slider* upright =
      new Slider(area(550, 40, 30, 120), "slider", new Message(203),
                 Slider::TICKS_RIGHT, 5, Slider::KNOB_SQUARE, VERTICAL);
  face->AddChild(upright, true);
  upright->SetValue(0.5F, false);
  const float values[] = {0, 0.5F, 1};
  for (int i = 0; i < 3; i++) {
    ProgressBar* bar = new ProgressBar(area(20 + 130 * i, 246, 120, 18), "bar",
                                       HORIZONTAL, CF_FOLLOW_NONE);
    face->AddChild(bar);
    bar->SetProgress(values[i]);
  }
}

void add_bars(View* face) {
  for (int i = 0; i < 3; i++) {
    ScrollBar* upright = new ScrollBar(area(600 + 30 * i, 40, 16, 200), "bar",
                                       new Message(204), 0, 100);
    face->AddChild(upright, true);
    upright->SetProportion(i == 1 ? 1 : 0.3F);
    upright->SetEnable(i != 2);
    upright->SetValue(i == 0 ? 40 : 0, false);
  }
  ScrollBar* level = new ScrollBar(area(420, 246, 160, 16), "bar",
                                   new Message(204), 0, 100, HORIZONTAL);
  face->AddChild(level, true);
  level->SetProportion(0.3F);
  level->SetValue(40, false);
}

void add_lists(View* face) {
  TabView* tabs = new TabView(area(20, 280, 260, 130), "tabs", CF_FOLLOW_NONE);
  tabs->AppendTab("One", new Face(area(0, 0, 200, 90)));
  tabs->AppendTab("Two", new Face(area(0, 0, 200, 90)));
  tabs->AppendTab("Three", new Face(area(0, 0, 200, 90)));
  tabs->SetSelection(1, false);
  face->AddChild(tabs, true);

  FrameView* group =
      new FrameView(area(300, 280, 140, 100), "group", "Group", CF_FOLLOW_NONE);
  face->AddChild(group);
  face->AddChild(new Separator(area(300, 396, 140, 4), "rule", HORIZONTAL));
  face->AddChild(new Separator(area(450, 280, 4, 120), "rule", VERTICAL));

  ListView* list = new ListView(area(20, 430, 260, 130), "list",
                                ListView::F_RENDER_BORDER, CF_FOLLOW_NONE);
  list->InsertColumn("Name", 130);
  list->InsertColumn("Size", 90);
  face->AddChild(list, true);
  const char* const names[] = {"Alpha", "Beta", "Gamma", "Delta", "Epsilon",
                               "Zeta",  "Eta",  "Theta", "Iota",  "Kappa"};
  for (int i = 0; i < 10; i++) {
    list->InsertRow(row(names[i], "12"));
  }
  list->Select(1);

  TreeView* tree = new TreeView(area(300, 430, 180, 130), "tree",
                                ListView::F_RENDER_BORDER, CF_FOLLOW_NONE);
  tree->InsertColumn("Tree", 150);
  face->AddChild(tree, true);
  tree->InsertNode(node("Root", 1));
  tree->InsertNode(node("Child", 2));
  tree->InsertNode(node("Leaf", 3));
  tree->InsertNode(node("Other", 1));

  View* one = new Face(area(0, 0, 80, 130));
  View* two = new Face(area(0, 0, 80, 130));
  face->AddChild(new Splitter(area(500, 430, 180, 130), "split", one, two,
                              HORIZONTAL, CF_FOLLOW_NONE));

  TextView* text = new TextView(area(500, 290, 180, 110), "text",
                                "Several\nlines\nof\ntext", CF_FOLLOW_NONE);
  text->SetMultiLine();
  face->AddChild(text, true);
}

Menu* make_menu() {
  Menu* bar = new Menu(area(0, 0, 700, 20), "menu", ITEMS_IN_ROW,
                       CF_FOLLOW_LEFT | CF_FOLLOW_TOP);
  Menu* file = new Menu(Rect(0, 0, 0, 0), "File", ITEMS_IN_COLUMN);
  file->AddItem("Open", new Message(300), "Ctrl+O");
  MenuItem* disabled = new MenuItem("Disabled", new Message(301));
  file->AddItem(disabled);
  disabled->SetEnable(false);
  file->AddItem(new MenuSeparator);
  file->AddItem(new CheckMenu("Marked", new Message(302), true));
  file->AddItem(new CheckMenu("Not marked", new Message(303), false));
  Menu* more = new Menu(Rect(0, 0, 0, 0), "More", ITEMS_IN_COLUMN);
  more->AddItem("Another", new Message(304));
  file->AddItem(more);
  bar->AddItem(file);
  Menu* edit = new Menu(Rect(0, 0, 0, 0), "Edit", ITEMS_IN_COLUMN);
  edit->AddItem("Copy", new Message(305));
  bar->AddItem(edit);
  return bar;
}

void show(const Rect& frame, const char* title, uint32 flags, bool focus) {
  Window* window = new Window(frame, "plain", title, flags);
  window->AddChild(new Face(window->GetBounds()));
  window->Show();
  window->MakeFocus(focus);
}

void show_controls() {
  show(area(760, 60, 200, 100), "Behind", 0, false);
  Window* window =
      new Window(area(20, 60, 700, 620), "controls", "Controls", 0);
  Face* face = new Face(window->GetBounds());
  window->AddChild(face);
  Menu* menu = make_menu();
  face->AddChild(menu);
  add_buttons(face, window);
  add_marks(face);
  add_fields(face);
  add_sliders(face);
  add_bars(face);
  add_lists(face);
  StatusBar* status = new StatusBar(area(0, 600, 700, 20), "status",
                                    CF_FOLLOW_LEFT | CF_FOLLOW_TOP);
  status->AddPanel("one", "Status", 200);
  status->AddPanel("two", "More", 0);
  face->AddChild(status);
  window->Show();
  window->MakeFocus();
}

void show_frames() {
  show(area(560, 60, 200, 100), "No sizes", WND_NOT_RESIZABLE, false);
  show(area(560, 220, 200, 100), "No close", WND_NO_CLOSE_BUT, false);
  show(area(560, 380, 200, 100), "No zoom", WND_NO_ZOOM_BUT, false);
  show(area(560, 540, 200, 100), "No title", WND_NO_TITLE, false);
  show(area(60, 380, 120, 60), "A title too long for its window", 0, false);
  show(area(60, 540, 200, 100), "Behind", 0, false);
  show(area(60, 60, 300, 150), "Window title", 0, true);
}

// Adds the size \a view asks for to \a text.
void note(String* text, const char* name, View* view) {
  const Point size = view->GetPreferredSize(false);
  char line[80];
  sprintf(line, "%s %d x %d\n", name, int(size.x) + 1, int(size.y) + 1);
  *text += line;
}

// A window with the sizes the controls ask for, and that of the font.
void show_sizes() {
  Window* window = new Window(area(60, 60, 400, 500), "sizes", "Sizes", 0);
  Face* face = new Face(window->GetBounds());
  window->AddChild(face);
  const Rect any = area(0, 0, 100, 24);
  String text;
  View* const views[] = {new Button(any, "a", "Button", new Message(1)),
                         new CheckBox(any, "b", "Check", new Message(1)),
                         new RadioButton(any, "c", "Radio", new Message(1)),
                         new TextView(any, "d", "Text"),
                         new Spinner(any, "e", 3, new Message(1)),
                         new DropdownMenu(any, "f"),
                         new Slider(any, "g", new Message(1)),
                         new ProgressBar(any, "h"),
                         new ScrollBar(any, "i", new Message(1)),
                         new Separator(any, "j"),
                         make_menu()};
  const char* const names[] = {"button",  "check", "radio",   "text",
                               "spinner", "drop",  "slider",  "progress",
                               "scroll",  "rule",  "menu bar"};
  for (int i = 0; i < 11; i++) {
    face->AddChild(views[i]);
    note(&text, names[i], views[i]);
    views[i]->Hide();
  }
  font_height height;
  face->GetFontHeight(&height);
  char line[120];
  sprintf(line, "font %d above, %d below, %d between\n", int(height.ascender),
          int(height.descender), int(height.line_gap));
  text += line;
  TextView* shown = new TextView(face->GetBounds(), "text", text.c_str());
  shown->SetMultiLine();
  face->AddChild(shown);
  window->Show();
}

}  // namespace

int main(int count, char** words) {
  Application* application =
      new Application("application/x-vnd.NewGUI-measure");
  if (count > 1 && strcmp(words[1], "frames") == 0) {
    show_frames();
  } else if (count > 1 && strcmp(words[1], "sizes") == 0) {
    show_sizes();
  } else {
    show_controls();
  }
  application->Run();
  return 0;
}
