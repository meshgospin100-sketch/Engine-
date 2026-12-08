package com.meshgospin.engine;

import android.app.Activity;
import android.graphics.Color;
import android.graphics.Typeface;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.TextView;

public final class MainActivity extends Activity {
    private EngineSurface surface;
    private LinearLayout toolRail;
    private TextView selectedDetails;
    private TextView statusText;
    private TextView[] toolButtons = new TextView[4];
    private TextView[] objectRows = new TextView[3];
    private int activeTool = 0;
    private int selectedObject = -1;

    private static final int COLOR_APP = Color.rgb(15, 20, 27);
    private static final int COLOR_PANEL = Color.rgb(27, 35, 45);
    private static final int COLOR_PANEL_DARK = Color.rgb(21, 28, 37);
    private static final int COLOR_LINE = Color.rgb(49, 61, 75);
    private static final int COLOR_TEXT = Color.rgb(225, 232, 240);
    private static final int COLOR_MUTED = Color.rgb(143, 158, 175);
    private static final int COLOR_ACCENT = Color.rgb(65, 145, 235);

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        Window window = getWindow();
        window.setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                WindowManager.LayoutParams.FLAG_FULLSCREEN);
        window.getDecorView().setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(COLOR_APP);

        root.addView(buildHeader(), new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(30)));

        LinearLayout workspace = new LinearLayout(this);
        workspace.setOrientation(LinearLayout.HORIZONTAL);
        workspace.setBackgroundColor(COLOR_APP);

        toolRail = buildToolRail();
        workspace.addView(toolRail, new LinearLayout.LayoutParams(dp(36),
                LinearLayout.LayoutParams.MATCH_PARENT));

        surface = new EngineSurface(this, this::onSelectionChanged);
        workspace.addView(surface, new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.MATCH_PARENT, 1.0f));

        workspace.addView(buildWorldPanel(), new LinearLayout.LayoutParams(dp(104),
                LinearLayout.LayoutParams.MATCH_PARENT));

        root.addView(workspace, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1.0f));
        root.addView(buildStatusBar(), new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(18)));

        setContentView(root);
        applyToolState();
        onSelectionChanged(-1);
    }

    private int dp(float value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private TextView label(String value, float size, int color, boolean bold) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(color);
        if (bold) view.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        view.setGravity(Gravity.CENTER_VERTICAL);
        return view;
    }

    private View buildHeader() {
        LinearLayout bar = new LinearLayout(this);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(dp(10), 0, dp(10), 0);
        bar.setBackgroundColor(COLOR_PANEL_DARK);

        TextView brand = label("ENGINE", 13, COLOR_TEXT, true);
        bar.addView(brand, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.MATCH_PARENT));

        TextView divider = label("  /  ", 12, COLOR_MUTED, false);
        bar.addView(divider);

        TextView title = label("EDITOR VIEWPORT", 10, COLOR_ACCENT, true);
        bar.addView(title);

        View spacer = new View(this);
        bar.addView(spacer, new LinearLayout.LayoutParams(0, 1, 1));

        TextView mode = label("SCENE EDIT MODE", 9, COLOR_MUTED, true);
        bar.addView(mode);
        return bar;
    }

    private LinearLayout buildToolRail() {
        LinearLayout rail = new LinearLayout(this);
        rail.setOrientation(LinearLayout.VERTICAL);
        rail.setGravity(Gravity.TOP | Gravity.CENTER_HORIZONTAL);
        rail.setPadding(dp(3), dp(6), dp(3), dp(4));
        rail.setBackgroundColor(COLOR_PANEL_DARK);

        addTool(rail, 0, "⌖", "Select");
        addTool(rail, 1, "↔", "Move");
        addTool(rail, 2, "⟳", "Rotate");
        addTool(rail, 3, "⇲", "Scale");
        return rail;
    }

    private void addTool(LinearLayout rail, int tool, String glyph, String name) {
        TextView button = new TextView(this);
        button.setText(glyph + "\n" + name);
        button.setTextSize(9);
        button.setTextColor(COLOR_TEXT);
        button.setGravity(Gravity.CENTER);
        button.setBackgroundColor(COLOR_PANEL_DARK);
        button.setOnClickListener(v -> {
            activeTool = tool;
            surface.setEditorTool(tool);
            applyToolState();
        });
        toolButtons[tool] = button;
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1.0f);
        params.bottomMargin = dp(2);
        rail.addView(button, params);
    }

    private LinearLayout buildWorldPanel() {
        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setPadding(dp(5), dp(3), dp(3), dp(3));
        panel.setBackgroundColor(COLOR_PANEL);

        TextView heading = label("WORLD OUTLINER", 9, COLOR_MUTED, true);
        panel.addView(heading, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(20)));

        addObjectRow(panel, 0, 4, "Main Cube");
        addObjectRow(panel, 1, 5, "Secondary Cube");
        addObjectRow(panel, 2, 6, "Third Cube");

        View divider = new View(this);
        divider.setBackgroundColor(COLOR_LINE);
        LinearLayout.LayoutParams dividerParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(1));
        dividerParams.topMargin = dp(3);
        dividerParams.bottomMargin = dp(3);
        panel.addView(divider, dividerParams);

        TextView detailsHeading = label("DETAILS", 9, COLOR_MUTED, true);
        panel.addView(detailsHeading, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(19)));

        selectedDetails = label("No object selected", 10, COLOR_TEXT, true);
        selectedDetails.setGravity(Gravity.TOP);
        selectedDetails.setPadding(0, dp(4), 0, 0);
        panel.addView(selectedDetails, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(34)));

        TextView hint = label("Select an object to show its active transform tools.", 9,
                COLOR_MUTED, false);
        hint.setGravity(Gravity.TOP);
        panel.addView(hint, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT));
        return panel;
    }

    private void addObjectRow(LinearLayout panel, int row, int objectIndex, String name) {
        TextView item = label("◇  " + name, 10, COLOR_TEXT, false);
        item.setPadding(dp(3), 0, 0, 0);
        item.setOnClickListener(v -> {
            selectedObject = objectIndex;
            surface.selectObject(objectIndex);
            onSelectionChanged(objectIndex);
        });
        objectRows[row] = item;
        panel.addView(item, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(21)));
    }

    private View buildStatusBar() {
        LinearLayout bar = new LinearLayout(this);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(dp(8), 0, dp(8), 0);
        bar.setBackgroundColor(COLOR_PANEL_DARK);
        statusText = label("PERSPECTIVE  •  TAP: SELECT  •  DRAG: ORBIT  •  PINCH: ZOOM",
                8, COLOR_MUTED, false);
        bar.addView(statusText, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.MATCH_PARENT));
        return bar;
    }

    private void applyToolState() {
        for (int i = 0; i < toolButtons.length; i++) {
            if (toolButtons[i] != null) {
                toolButtons[i].setBackgroundColor(i == activeTool ? COLOR_ACCENT : COLOR_PANEL_DARK);
            }
        }
        if (statusText != null) {
            String gesture = activeTool == 0 ? "DRAG: ORBIT"
                    : activeTool == 1 ? "DRAG: MOVE"
                    : activeTool == 2 ? "DRAG: ROTATE" : "DRAG: SCALE";
            statusText.setText("PERSPECTIVE  •  TAP: SELECT  •  " + gesture
                    + "  •  PINCH: ZOOM  •  2 FINGERS: PAN");
        }
    }

    private void onSelectionChanged(int objectIndex) {
        selectedObject = objectIndex;
        String[] names = {"", "", "", "", "Main Cube", "Secondary Cube", "Third Cube"};
        String selectedName = objectIndex >= 0 && objectIndex < names.length
                ? names[objectIndex] : null;
        if (selectedDetails != null) {
            selectedDetails.setText(selectedName == null ? "No object selected" : selectedName);
        }
        for (int i = 0; i < objectRows.length; i++) {
            if (objectRows[i] != null) {
                int index = i + 4;
                objectRows[i].setBackgroundColor(index == objectIndex
                        ? COLOR_LINE : COLOR_PANEL);
            }
        }
    }

    @Override protected void onPause() {
        if (surface != null) surface.onPause();
        super.onPause();
    }

    @Override protected void onResume() {
        super.onResume();
        if (surface != null) surface.onResume();
    }
}
