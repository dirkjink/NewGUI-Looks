// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

import java.awt.Color;
import java.awt.Component;
import java.awt.Container;
import java.awt.Dimension;
import java.awt.Font;
import java.awt.Graphics2D;
import java.awt.Insets;
import java.awt.image.BufferedImage;
import java.io.File;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import javax.imageio.ImageIO;
import javax.swing.AbstractButton;
import javax.swing.BorderFactory;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JCheckBoxMenuItem;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JDesktopPane;
import javax.swing.JFrame;
import javax.swing.JInternalFrame;
import javax.swing.JLabel;
import javax.swing.JList;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.JPasswordField;
import javax.swing.JPopupMenu;
import javax.swing.JProgressBar;
import javax.swing.JRadioButton;
import javax.swing.JRadioButtonMenuItem;
import javax.swing.JScrollBar;
import javax.swing.JScrollPane;
import javax.swing.JSlider;
import javax.swing.JSpinner;
import javax.swing.JSplitPane;
import javax.swing.JTabbedPane;
import javax.swing.JTable;
import javax.swing.JTextField;
import javax.swing.JToggleButton;
import javax.swing.JToolBar;
import javax.swing.JToolTip;
import javax.swing.JTree;
import javax.swing.Painter;
import javax.swing.SwingConstants;
import javax.swing.SwingUtilities;
import javax.swing.UIManager;
import javax.swing.plaf.nimbus.NimbusLookAndFeel;

/** Draws Nimbus' controls at fixed places, and every painter it has a name for, into pictures. */
public final class Controls {
  private static final int WIDTH = 760;
  private static final int HEIGHT = 720;
  private static final JPanel PANEL = new JPanel(null);

  private Controls() {}

  private static void put(JComponent control, int x, int y, int width, int height) {
    Dimension size = control.getPreferredSize();
    control.setBounds(x, y, width > 0 ? width : size.width, height > 0 ? height : size.height);
    PANEL.add(control);
    System.out.printf("%s at %d, %d wants %d x %d%n",
        control.getClass().getSimpleName(), x, y, size.width, size.height);
  }

  private static <T extends JComponent> T disabled(T control) {
    control.setEnabled(false);
    return control;
  }

  /** The columns: at rest, under the mouse, pressed, on, disabled, disabled and on, default. */
  private static void putButtons(JFrame frame) {
    for (int column = 0; column < 7; column++) {
      List<AbstractButton> buttons = List.of(new JButton("Button"), new JToggleButton("Toggle"),
          new JCheckBox("Check"), new JRadioButton("Radio"));
      for (int row = 0; row < buttons.size(); row++) {
        AbstractButton button = buttons.get(row);
        button.getModel().setRollover(column == 1);
        button.getModel().setArmed(column == 2);
        button.getModel().setPressed(column == 2);
        button.getModel().setSelected(row > 0 && (column == 3 || column == 5));
        button.setEnabled(column != 4 && column != 5);
        put(button, 10 + column * 100, 10 + row * 36, 0, 0);
      }
      if (column == 6) {
        frame.getRootPane().setDefaultButton((JButton) buttons.get(0));
      }
    }
  }

  private static void putFields() {
    String[] names = {"Name", "Size"};
    put(new JTextField("Text", 8), 10, 160, 0, 0);
    put(disabled(new JTextField("Text", 8)), 120, 160, 0, 0);
    put(new JPasswordField("Text", 8), 230, 160, 0, 0);
    JComboBox<String> open = new JComboBox<>(names);
    open.setEditable(true);
    put(new JComboBox<>(names), 10, 196, 100, 0);
    put(disabled(new JComboBox<>(names)), 120, 196, 100, 0);
    put(open, 230, 196, 100, 0);
    put(new JSpinner(), 340, 196, 60, 0);
    put(disabled(new JSpinner()), 410, 196, 60, 0);
  }

  private static JProgressBar progress(int value) {
    JProgressBar bar = new JProgressBar();
    bar.setValue(value);
    return bar;
  }

  private static void putBars() {
    JSlider ticks = new JSlider(0, 100, 40);
    ticks.setMajorTickSpacing(20);
    ticks.setMinorTickSpacing(10);
    ticks.setPaintTicks(true);
    put(new JSlider(0, 100, 40), 10, 236, 150, 0);
    put(disabled(new JSlider(0, 100, 40)), 170, 236, 150, 0);
    put(ticks, 330, 236, 150, 0);
    put(new JSlider(SwingConstants.VERTICAL, 0, 100, 40), 500, 160, 0, 110);
    put(progress(40), 10, 280, 150, 0);
    put(progress(100), 170, 280, 150, 0);
    put(disabled(progress(40)), 330, 280, 150, 0);
    put(new JScrollBar(SwingConstants.VERTICAL, 20, 40, 0, 100), 560, 160, 0, 120);
    put(new JScrollBar(SwingConstants.HORIZONTAL, 20, 40, 0, 100), 590, 160, 120, 0);
    put(disabled(new JScrollBar(SwingConstants.VERTICAL, 0, 40, 0, 100)), 620, 185, 0, 95);
  }

  private static void putContainers() {
    int[] sides = {SwingConstants.TOP, SwingConstants.BOTTOM, SwingConstants.LEFT, SwingConstants.RIGHT};
    for (int i = 0; i < sides.length; i++) {
      JTabbedPane tabs = new JTabbedPane(sides[i]);
      tabs.add("One", new JPanel());
      tabs.add("Two", new JPanel());
      tabs.add("Three", new JPanel());
      tabs.setSelectedIndex(1);
      put(tabs, 10 + 185 * i, 310, 175, 100);
    }
    JTable table = new JTable(new String[][] {{"a", "1"}, {"b", "2"}, {"c", "3"}}, new String[] {"Name", "Size"});
    table.setAutoCreateRowSorter(true);
    table.getRowSorter().toggleSortOrder(0);
    table.setRowSelectionInterval(1, 1);
    put(new JScrollPane(table), 10, 420, 170, 100);
    JTree tree = new JTree();
    tree.expandRow(1);
    tree.setSelectionRow(1);
    put(new JScrollPane(tree), 190, 420, 160, 100);
    JList<String> list = new JList<>(new String[] {"One", "Two", "Three"});
    list.setSelectedIndex(1);
    put(new JScrollPane(list), 360, 420, 80, 100);
    JSplitPane split = new JSplitPane(JSplitPane.HORIZONTAL_SPLIT, new JPanel(), new JPanel());
    split.setDividerLocation(50);
    put(split, 450, 420, 120, 100);
    JPanel group = new JPanel();
    group.setBorder(BorderFactory.createTitledBorder("Group"));
    put(group, 580, 420, 120, 100);
    JToolBar tools = new JToolBar();
    tools.add(new JButton("A"));
    JButton over = new JButton("B");
    over.getModel().setRollover(true);
    tools.add(over);
    JToggleButton on = new JToggleButton("C", true);
    tools.add(on);
    put(tools, 10, 530, 200, 0);
    put(new JLabel("Label"), 230, 535, 0, 0);
    put(disabled(new JLabel("Label")), 280, 535, 0, 0);
    JToolTip tip = new JToolTip();
    tip.setTipText("Tip");
    put(tip, 330, 535, 0, 0);

    JMenuBar bar = new JMenuBar();
    JMenu file = new JMenu("File");
    file.getModel().setSelected(true);
    bar.add(file);
    bar.add(new JMenu("Edit"));
    put(bar, 10, 570, 200, 0);
    // a menu that needs no window of its own
    JPopupMenu menu = new JPopupMenu() {
      @Override
      public boolean isVisible() {
        return true;
      }
    };
    menu.add(new JMenuItem("Open"));
    JMenuItem chosen = new JMenuItem("Chosen");
    chosen.getModel().setArmed(true);
    menu.add(chosen);
    menu.add(disabled(new JMenuItem("Never")));
    menu.addSeparator();
    menu.add(new JCheckBoxMenuItem("Check", true));
    menu.add(new JCheckBoxMenuItem("Off"));
    menu.add(new JRadioButtonMenuItem("Radio", true));
    menu.add(new JMenu("More"));
    put(menu, 10, 595, 120, 0);

    JDesktopPane desktop = new JDesktopPane();
    for (int i = 0; i < 2; i++) {
      JInternalFrame window = new JInternalFrame(i == 0 ? "Active" : "Behind", true, true, true, true);
      window.setBounds(10 + 220 * i, 10, 210, 120);
      window.setVisible(true);
      desktop.add(window);
    }
    put(desktop, 230, 570, 450, 140);
    SwingUtilities.invokeLater(() -> {
      try {
        desktop.getAllFrames()[0].setSelected(false);
        for (JInternalFrame window : desktop.getAllFrames()) {
          window.setSelected(window.getTitle().equals("Active"));
        }
      } catch (java.beans.PropertyVetoException error) {
        throw new IllegalStateException(error);
      }
    });
  }

  private static void draw(Component from, int width, int height, int scale, File file) throws Exception {
    BufferedImage image = new BufferedImage(width * scale, height * scale, BufferedImage.TYPE_INT_RGB);
    Graphics2D canvas = image.createGraphics();
    canvas.scale(scale, scale);
    from.paint(canvas);
    canvas.dispose();
    ImageIO.write(image, "png", file);
  }

  /** The size a painter is drawn at: that of the control it belongs to. */
  private static Dimension sizeOf(String name) {
    Object[][] sizes = {
        {"ScrollBarThumb", 48, 15}, {"ScrollBarTrack", 48, 15}, {"\"ScrollBar.button\"", 25, 15},
        {"SliderThumb", 17, 17}, {"SliderTrack", 48, 17}, {"CheckBox", 18, 18}, {"RadioButton", 18, 18},
        {"Spinner.nextButton", 20, 14}, {"Spinner.previousButton", 20, 14}, {"arrowButton", 20, 24},
        {"titlePane.", 19, 18}, {"InternalFrameTitlePane", 100, 25}, {"InternalFrame", 100, 60},
        {"TabbedPaneTabArea", 60, 28}, {"TabbedPaneTab", 48, 24}, {"TableHeader", 48, 20},
        {"SplitPane", 10, 48}, {"ProgressBar", 48, 19}, {"MenuItem", 48, 20}, {"Icon", 16, 16}, {"Arrow", 16, 16}};
    for (Object[] size : sizes) {
      if (name.contains((String) size[0])) {
        return new Dimension((Integer) size[1], (Integer) size[2]);
      }
    }
    return new Dimension(48, 28);
  }

  @SuppressWarnings("unchecked")
  private static void drawPainters(File directory, String scheme) throws Exception {
    Map<String, Object> painters = new TreeMap<>();
    for (Object key : UIManager.getLookAndFeelDefaults().keySet()) {
      if (key instanceof String name && name.endsWith("Painter")) {
        painters.put(name, UIManager.get(key));
      }
    }
    int columns = 10;
    int scale = 4;
    BufferedImage image = new BufferedImage(110 * columns, 70 * (painters.size() / columns + 1),
        BufferedImage.TYPE_INT_RGB);
    BufferedImage large = new BufferedImage(image.getWidth() * scale, image.getHeight() * scale,
        BufferedImage.TYPE_INT_RGB);
    int i = 0;
    for (Map.Entry<String, Object> entry : painters.entrySet()) {
      int x = i % columns * 110 + 5;
      int y = i / columns * 70 + 5;
      Dimension size = sizeOf(entry.getKey());
      for (BufferedImage target : List.of(image, large)) {
        Graphics2D canvas = target.createGraphics();
        if (target == large) {
          canvas.scale(scale, scale);
        }
        canvas.setColor(new Color(UIManager.getColor("control").getRGB()));
        canvas.fillRect(x - 5, y - 5, 110, 70);
        canvas.translate(x, y);
        ((Painter<JComponent>) entry.getValue()).paint(canvas, new JButton(), size.width, size.height);
        canvas.dispose();
      }
      System.out.printf("painter %s at %d, %d size %d x %d%n", entry.getKey(), x, y, size.width, size.height);
      i++;
    }
    ImageIO.write(image, "png", new File(directory, scheme + "-painters.png"));
    ImageIO.write(large, "png", new File(directory, scheme + "-painters-large.png"));
  }

  private static void printNames() {
    Map<String, String> names = new TreeMap<>();
    for (Object key : UIManager.getLookAndFeelDefaults().keySet()) {
      Object value = UIManager.get(key);
      if (value instanceof Color color) {
        names.put(key.toString(), String.format("%08X", color.getRGB()));
      } else if (value instanceof Insets || value instanceof Integer || value instanceof Font
          || value instanceof Dimension || value instanceof Boolean) {
        names.put(key.toString(), value.toString());
      }
    }
    names.forEach((name, value) -> System.out.println(name + " = " + value));
  }

  public static void main(String[] arguments) throws Exception {
    File directory = new File(arguments[0]);
    String scheme = arguments[1];
    // the colors every other one is made from
    for (int i = 2; i < arguments.length; i++) {
      String[] color = arguments[i].split("=");
      UIManager.put(color[0], new Color(Integer.parseInt(color[1], 16)));
    }
    UIManager.setLookAndFeel(new NimbusLookAndFeel());
    SwingUtilities.invokeAndWait(() -> {
      JFrame frame = new JFrame();
      PANEL.setPreferredSize(new Dimension(WIDTH, HEIGHT));
      frame.setContentPane(PANEL);
      putButtons(frame);
      putFields();
      putBars();
      putContainers();
      frame.setUndecorated(true);
      frame.pack();
      frame.setVisible(true);
    });
    Thread.sleep(1500);
    SwingUtilities.invokeAndWait(() -> {
      try {
        draw(PANEL, WIDTH, HEIGHT, 1, new File(directory, scheme + ".png"));
        draw(PANEL, WIDTH, HEIGHT, 4, new File(directory, scheme + "-large.png"));
        drawPainters(directory, scheme);
      } catch (Exception error) {
        throw new IllegalStateException(error);
      }
      printNames();
    });
    System.exit(0);
  }
}
