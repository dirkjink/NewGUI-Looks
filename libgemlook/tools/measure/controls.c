/* SPDX-FileCopyrightText: 2026 The NewGUI Authors
 *
 * SPDX-License-Identifier: MIT
 *
 * Shows the controls and windows of GEM: two windows with all their parts, of
 * which the second is active, a dialog with every kind of object, and a menu.
 * It calls the system without a library, and is linked without relocations
 * (build.sh). */

typedef short word;

/* objects, their flags and their states, as the system numbers them */
enum {
  BOX = 20,
  TEXT,
  BOXTEXT,
  IBOX = 25,
  BUTTON,
  BOXCHAR,
  STRING,
  FTEXT,
  FBOXTEXT,
  TITLE = 32
};
enum {
  SELECTABLE = 1,
  DEFAULT = 2,
  EXIT = 4,
  EDITABLE = 8,
  RADIO = 16,
  LAST = 32
};
enum {
  SELECTED = 1,
  CROSSED = 2,
  CHECKED = 4,
  DISABLED = 8,
  OUTLINED = 16,
  SHADOWED = 32
};

typedef struct {
  word next, head, tail;
  unsigned short type, flags, state;
  long spec;
  word x, y, w, h;
} Object;

typedef struct {
  const char *text, *form, *valid;
  word font, unused1, adjust, color, unused2, border, text_size, form_size;
} Text;

static word control[5], global[15], in[16], out[7];
static long address[3], result[1];
static long block[6];

static word aes(word code, word ins, word outs, word addresses) {
  control[0] = code;
  control[1] = ins;
  control[2] = outs;
  control[3] = addresses;
  control[4] = 0;
  block[0] = (long)control;
  block[1] = (long)global;
  block[2] = (long)in;
  block[3] = (long)out;
  block[4] = (long)address;
  block[5] = (long)result;
  __asm__ volatile("move.l %0,%%d1\n\tmove.w #200,%%d0\n\ttrap #2"
                   :
                   : "g"(block)
                   : "d0", "d1", "d2", "a0", "a1", "a2", "memory", "cc");
  return out[0];
}

static Object tree[64], menu[23], white[1];
static Text texts[8];
static int count, text_count;

/* Adds an object to the dialog, whose first object is the box around it. */
static Object* add(int type, int flags, int state, long spec, int x, int y,
                   int w, int h) {
  Object* object = &tree[count];
  object->next = 0;
  object->head = object->tail = -1;
  object->type = type;
  object->flags = flags;
  object->state = state;
  object->spec = spec;
  object->x = x;
  object->y = y;
  object->w = w;
  object->h = h;
  if (count > 0) {
    if (count == 1) {
      tree[0].head = 1;
    } else {
      tree[count - 1].next = count;
    }
    tree[0].tail = count;
  }
  count++;
  return object;
}

static long text_of(const char* text, const char* form, const char* valid,
                    int size, int border) {
  Text* t = &texts[text_count++];
  t->text = text;
  t->form = form;
  t->valid = valid;
  t->font = 3;
  t->adjust = 0;
  t->color = 0x1180;
  t->border = border;
  t->text_size = t->form_size = size;
  return (long)t;
}

static void item(int i, int next, int head, int tail, int type, int state,
                 long spec, int x, int y, int w, int h) {
  Object* object = &menu[i];
  object->next = next;
  object->head = head;
  object->tail = tail;
  object->type = type;
  object->flags = i == 22 ? LAST : 0;
  object->state = state;
  object->spec = spec;
  object->x = x;
  object->y = y;
  object->w = w;
  object->h = h;
}

static void draw(Object* what, int depth, int x, int y, int w, int h) {
  in[0] = 0;
  in[1] = depth;
  in[2] = x;
  in[3] = y;
  in[4] = w;
  in[5] = h;
  address[0] = (long)what;
  aes(42, 6, 1, 1);
}

static void set(int window, int field, int a, int b) {
  in[0] = window;
  in[1] = field;
  in[2] = a;
  in[3] = b;
  in[4] = in[5] = 0;
  aes(105, 6, 1, 0);
}

static int open(const char* title, const char* info, int x, int y, int w,
                int h) {
  int window;
  in[0] = 0xFFF;
  in[1] = 0;
  in[2] = 19;
  in[3] = 640;
  in[4] = 381;
  window = aes(100, 5, 1, 0);
  set(window, 2, (long)title >> 16, (long)title & 0xFFFF);
  set(window, 3, (long)info >> 16, (long)info & 0xFFFF);
  in[0] = window;
  in[1] = x;
  in[2] = y;
  in[3] = w;
  in[4] = h;
  aes(101, 5, 1, 0);
  set(window, 8, 300, 0);
  set(window, 9, 300, 0);
  set(window, 15, 400, 0);
  set(window, 16, 400, 0);
  /* what the program shows in it: nothing */
  white[0].next = white[0].head = white[0].tail = -1;
  white[0].type = BOX;
  white[0].flags = LAST;
  white[0].state = 0;
  white[0].spec = 0x1100L;
  white[0].x = x + 1;
  white[0].y = y + 37;
  white[0].w = w - 21;
  white[0].h = h - 57;
  draw(white, 0, x + 1, y + 37, w - 21, h - 57);
  return window;
}

static word message[8];
static char typed[12];

void run(void) {
  int i;
  aes(10, 0, 1, 0);
  in[0] = 0; /* the arrow instead of the busy bee */
  address[0] = 0;
  aes(78, 1, 1, 1);

  item(0, -1, 1, 6, IBOX, 0, 0, 0, 0, 640, 400);
  item(1, 6, 2, 2, BOX, 0, 0x1100L, 0, 0, 640, 18);
  item(2, 1, 3, 5, IBOX, 0, 0, 16, 0, 144, 19);
  item(3, 4, -1, -1, TITLE, 0, (long)" Desk ", 0, 0, 48, 18);
  item(4, 5, -1, -1, TITLE, 0, (long)" File ", 48, 0, 48, 18);
  item(5, 2, -1, -1, TITLE, DISABLED, (long)" View ", 96, 0, 48, 18);
  item(6, 0, 7, 21, IBOX, 0, 0, 0, 19, 640, 380);
  /* the first menu has room for six accessories, as the system wants it */
  item(7, 16, 8, 15, BOX, 0, 0xFF1100L, 16, 0, 160, 128);
  for (i = 0; i < 8; i++) {
    item(8 + i, i < 7 ? 9 + i : 7, -1, -1, STRING, i == 1 ? DISABLED : 0,
         (long)(i == 0   ? "  About"
                : i == 1 ? "--------------------"
                         : "  Accessory"),
         0, i * 16, 160, 16);
  }
  item(16, 21, 17, 20, BOX, 0, 0xFF1100L, 64, 0, 160, 64);
  item(17, 18, -1, -1, STRING, 0, (long)"  Open", 0, 0, 160, 16);
  item(18, 19, -1, -1, STRING, CHECKED, (long)"  Show icons", 0, 16, 160, 16);
  item(19, 20, -1, -1, STRING, DISABLED, (long)"--------------------", 0, 32,
       160, 16);
  item(20, 16, -1, -1, STRING, 0, (long)"  Quit", 0, 48, 160, 16);
  item(21, 6, 22, 22, BOX, 0, 0xFF1100L, 112, 0, 160, 16);
  item(22, 21, -1, -1, STRING, 0, (long)"  Icons", 0, 0, 160, 16);
  in[0] = 1;
  address[0] = (long)menu;
  aes(30, 1, 1, 1);

  open(" Behind ", " a line of information", 8, 30, 260, 150);
  open(" Active ", " a line of information", 290, 30, 340, 150);

  add(BOX, 0, OUTLINED, 0x21100L, 12, 200, 616, 190);
  add(BUTTON, SELECTABLE, 0, (long)"Normal", 16, 16, 80, 16);
  add(BUTTON, SELECTABLE, SELECTED, (long)"Chosen", 112, 16, 80, 16);
  add(BUTTON, SELECTABLE | EXIT, 0, (long)"Exit", 208, 16, 80, 16);
  add(BUTTON, SELECTABLE | EXIT | DEFAULT, 0, (long)"OK", 304, 16, 80, 16);
  add(BUTTON, SELECTABLE | EXIT | DEFAULT, SELECTED, (long)"OK", 400, 16, 80,
      16);
  add(BUTTON, SELECTABLE, DISABLED, (long)"Never", 496, 16, 80, 16);
  add(BUTTON, SELECTABLE | RADIO, SELECTED, (long)"One", 16, 48, 48, 16);
  add(BUTTON, SELECTABLE | RADIO, 0, (long)"Two", 72, 48, 48, 16);
  for (i = 0; i < 10; i++) {
    typed[i] = i < 5 ? "Hello"[i] : 0;
  }
  add(FTEXT, EDITABLE, 0,
      text_of(typed, "Name: __________", "XXXXXXXXXX", 17, 0), 144, 48, 128,
      16);
  add(FTEXT, EDITABLE, DISABLED,
      text_of(typed, "Name: __________", "XXXXXXXXXX", 17, 0), 304, 48, 128,
      16);
  add(FBOXTEXT, EDITABLE, 0, text_of(typed, "__________", "XXXXXXXXXX", 11, -1),
      464, 48, 100, 18);
  for (i = 0; i < 8; i++) {
    add(BOX, 0, 0, 0x11101L | (long)i << 4, 16 + (i * 40), 80, 32, 24);
  }
  add(BOX, 0, SHADOWED, 0xFF1100L, 344, 80, 40, 24);
  add(BOX, 0, OUTLINED, 0x11100L, 400, 80, 40, 24);
  add(BOX, 0, CROSSED, 0x11100L, 456, 80, 24, 24);
  add(BOX, 0, CHECKED, 0x11100L, 496, 80, 24, 24);
  add(BOX, 0, SELECTED, 0x11100L, 536, 80, 24, 24);
  for (i = 1; i < 8; i++) {
    add(BOXCHAR, 0, 0, (long)i << 24 | 0x11100L, 16 + (i * 24), 120, 19, 19);
  }
  add(BOXCHAR, 0, SELECTED, 0x01011100L, 208, 120, 19, 19);
  add(BOXCHAR, 0, DISABLED, 0x01011100L, 232, 120, 19, 19);
  add(STRING, 0, 0, (long)"Label", 264, 120, 40, 16);
  add(STRING, 0, DISABLED, (long)"Label", 320, 120, 40, 16);
  add(STRING, 0, SELECTED, (long)"Label", 376, 120, 40, 16);
  add(BOX, 0, 0, 0x21100L, 440, 120, 40, 24);
  add(BOX, 0, 0, 0xFE1100L, 496, 120, 40, 24);
  tree[count - 1].flags |= LAST;
  draw(tree, 8, 0, 0, 640, 400);
  /* the text cursor, behind the text */
  in[0] = 9;
  in[1] = 0;
  in[2] = 0;
  in[3] = 1;
  address[0] = (long)tree;
  aes(46, 4, 2, 1);

  for (;;) {
    address[0] = (long)message;
    aes(23, 0, 1, 1);
  }
}
