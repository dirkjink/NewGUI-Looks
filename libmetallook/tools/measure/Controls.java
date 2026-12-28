// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

import java.awt.Color;
import java.awt.Dimension;
import java.awt.Insets;
import java.util.Collection;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import javax.swing.AbstractButton;
import javax.swing.BorderFactory;
import javax.swing.ButtonModel;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JCheckBoxMenuItem;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JDialog;
import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.JList;
import javax.swing.JMenu;
import javax.swing.JMenuBar;
import javax.swing.JMenuItem;
import javax.swing.JPanel;
import javax.swing.JProgressBar;
import javax.swing.JRadioButton;
import javax.swing.JRadioButtonMenuItem;
import javax.swing.JRootPane;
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
import javax.swing.SwingConstants;
import javax.swing.SwingUtilities;
import javax.swing.UIManager;
import javax.swing.plaf.metal.MetalLookAndFeel;
import javax.swing.plaf.metal.OceanTheme;

/** Shows the controls of Metal in their states at fixed places, and prints the names and values of its colors. */
public final class Controls {
  private static final JPanel PANEL = new JPanel(null);

  private Controls() {}

  /** Puts a control at a place, as large as it wants to be where a size is 0. */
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

  /** The columns: at rest, under the mouse, pressed, on, disabled and on, default. */
  private static void putButtons(JFrame frame) {
    for (int column = 0; column < 6; column++) {
      List<AbstractButton> buttons = List.of(new JButton("Button"), new JToggleButton("Toggle"),
          new JCheckBox("Check"), new JRadioButton("Radio"));
      for (int row = 0; row < buttons.size(); row++) {
        AbstractButton button = buttons.get(row);
        ButtonModel model = button.getModel();
        button.setRolloverEnabled(true);
        model.setRollover(column == 1);
        model.setArmed(column == 2);
        model.setPressed(column == 2);
        model.setSelected(row > 0 && (column == 3 || column == 4));
        button.setEnabled(column != 4);
        put(button, 10 + column * 100, 10 + row * 32, 0, 0);
      }
      if (column == 5) {
        frame.getRootPane().setDefaultButton((JButton) buttons.get(0));
      }
      if (column == 3) {
        SwingUtilities.invokeLater(buttons.get(0)::requestFocusInWindow);
      }
    }
  }

  private static void putFields() {
    String[] names = {"Name", "Size"};
    JTextField fixed = new JTextField("Text", 8);
    fixed.setEditable(false);
    put(new JTextField("Text", 8), 10, 140, 0, 0);
    put(disabled(new JTextField("Text", 8)), 120, 140, 0, 0);
    put(fixed, 230, 140, 0, 0);
    JComboBox<String> open = new JComboBox<>(names);
    open.setEditable(true);
    put(new JComboBox<>(names), 10, 170, 100, 0);
    put(disabled(new JComboBox<>(names)), 120, 170, 100, 0);
    put(open, 230, 170, 100, 0);
    put(new JSpinner(), 340, 170, 60, 0);
    put(disabled(new JSpinner()), 410, 170, 60, 0);
  }

  private static void putBars() {
    JSlider ticks = new JSlider(0, 100, 40);
    ticks.setMajorTickSpacing(20);
    ticks.setMinorTickSpacing(10);
    ticks.setPaintTicks(true);
    put(new JSlider(0, 100, 40), 10, 210, 150, 0);
    put(disabled(new JSlider(0, 100, 40)), 170, 210, 150, 0);
    put(ticks, 330, 210, 150, 0);
    put(new JSlider(SwingConstants.VERTICAL, 0, 100, 40), 500, 140, 0, 110);
    JProgressBar plain = new JProgressBar();
    plain.setValue(40);
    put(plain, 10, 260, 150, 0);
    put(new JScrollBar(SwingConstants.VERTICAL, 20, 40, 0, 100), 560, 140, 0, 120);
    put(new JScrollBar(SwingConstants.HORIZONTAL, 20, 40, 0, 100), 590, 140, 120, 0);
    put(disabled(new JScrollBar(SwingConstants.VERTICAL, 0, 40, 0, 100)), 620, 165, 0, 95);
  }

  private static void putContainers() {
    int[] sides = {SwingConstants.TOP, SwingConstants.BOTTOM, SwingConstants.LEFT, SwingConstants.RIGHT};
    for (int i = 0; i < sides.length; i++) {
      JTabbedPane tabs = new JTabbedPane(sides[i]);
      tabs.add("One", new JPanel());
      tabs.add("Two", new JPanel());
      tabs.setSelectedIndex(1);
      put(tabs, 10 + 170 * i, 290, 160, 100);
    }
    JTable table = new JTable(new String[][] {{"a", "1"}, {"b", "2"}}, new String[] {"Name", "Size"});
    table.setAutoCreateRowSorter(true);
    table.getRowSorter().toggleSortOrder(0);
    put(new JScrollPane(table), 10, 400, 170, 90);
    JTree tree = new JTree();
    tree.expandRow(1);
    tree.setSelectionRow(1);
    put(new JScrollPane(tree), 190, 400, 160, 90);
    JList<String> list = new JList<>(new String[] {"One", "Two", "Three"});
    list.setSelectedIndex(1);
    put(list, 360, 400, 80, 90);
    JSplitPane split = new JSplitPane(JSplitPane.HORIZONTAL_SPLIT, new JPanel(), new JPanel());
    split.setDividerLocation(50);
    put(split, 450, 400, 120, 90);
    JPanel group = new JPanel();
    group.setBorder(BorderFactory.createTitledBorder("Group"));
    put(group, 580, 400, 120, 90);
    JToolBar tools = new JToolBar();
    tools.add(new JButton("A"));
    put(tools, 10, 500, 200, 0);
    put(disabled(new JLabel("Label")), 230, 500, 0, 0);
    JToolTip tip = new JToolTip();
    tip.setTipText("Tip");
    put(tip, 350, 500, 0, 0);
    int x = 400;
    // the signs of the buttons of windows
    for (String sign : List.of("iconify", "maximize", "minimize", "close")) {
      for (boolean pressed : new boolean[] {false, true}) {
        JButton button = new JButton(UIManager.getIcon("InternalFrame." + sign + "Icon"));
        button.setBorder(null);
        button.setContentAreaFilled(false);
        button.setFocusPainted(false);
        button.setBackground(MetalLookAndFeel.getPrimaryControl());
        button.setOpaque(true);
        button.getModel().setArmed(pressed);
        button.getModel().setPressed(pressed);
        put(button, x, pressed ? 535 : 505, 0, 0);
      }
      x += 30;
    }
  }

  private static JMenuBar menus() {
    JMenu more = new JMenu("More");
    more.add(new JMenuItem("Item"));
    JMenu file = new JMenu("File");
    file.add(new JMenuItem("Open"));
    file.add(disabled(new JMenuItem("Never")));
    file.addSeparator();
    file.add(new JCheckBoxMenuItem("Check", true));
    file.add(new JRadioButtonMenuItem("Radio", true));
    file.add(more);
    JMenuBar bar = new JMenuBar();
    bar.add(file);
    bar.add(new JMenu("Edit"));
    return bar;
  }

  private static void show() {
    try {
      MetalLookAndFeel.setCurrentTheme(new OceanTheme());
      UIManager.setLookAndFeel(new MetalLookAndFeel());
    } catch (Exception error) {
      throw new IllegalStateException(error);
    }
    // the frame of Metal, not that of a window manager
    JFrame.setDefaultLookAndFeelDecorated(true);
    JFrame frame = new JFrame("Controls");
    frame.setJMenuBar(menus());
    PANEL.setPreferredSize(new Dimension(760, 620));
    frame.setContentPane(PANEL);
    putButtons(frame);
    putFields();
    putBars();
    putContainers();
    frame.pack();
    frame.setLocation(20, 20);
    frame.setVisible(true);

    JFrame behind = new JFrame("Behind");
    behind.setBounds(830, 20, 220, 120);
    behind.setFocusableWindowState(false);
    behind.setVisible(true);
    JDialog dialog = new JDialog(frame, "Dialog");
    dialog.setUndecorated(true);
    dialog.getRootPane().setWindowDecorationStyle(JRootPane.PLAIN_DIALOG);
    dialog.setBounds(830, 160, 220, 120);
    dialog.setFocusableWindowState(false);
    dialog.setVisible(true);
  }

  private static void printNames() {
    Map<String, String> names = new TreeMap<>();
    for (Object key : UIManager.getLookAndFeelDefaults().keySet()) {
      Object value = UIManager.get(key);
      if (value instanceof Color color) {
        names.put(key.toString(), String.format("%06X", color.getRGB() & 0xFFFFFF));
      } else if (value instanceof Insets || value instanceof Integer || value instanceof Collection) {
        names.put(key.toString(), value.toString());
      }
    }
    names.forEach((name, value) -> System.out.println(name + " = " + value));
  }

  public static void main(String[] arguments) {
    SwingUtilities.invokeLater(() -> {
      show();
      printNames();
    });
  }
}
