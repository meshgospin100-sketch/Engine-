package com.meshgospin.engine;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.widget.Toast;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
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
    private TextView[] toolButtons = new TextView[5];
    private TextView[] objectRows = new TextView[4];
    private int activeTool = 0;
    private int terrainBrush = 0;
    private int selectedObject = -1;
    private LinearLayout assetBrowser;
    private int nextImportedObjectIndex = 7;
    private static final int REQUEST_IMPORT_MODEL = 701;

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
        TextView importButton = label("  + IMPORT MODEL  ", 9, COLOR_TEXT, true);
        importButton.setPadding(dp(5), 0, dp(5), 0);
        importButton.setBackgroundColor(COLOR_ACCENT);
        importButton.setOnClickListener(v -> launchModelPicker());
        LinearLayout.LayoutParams importParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.WRAP_CONTENT, dp(24));
        importParams.leftMargin = dp(8);
        bar.addView(importButton, importParams);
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
        addTool(rail, 4, "⌁", "Sculpt");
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
            if (tool == 4 && activeTool == 4) {
                terrainBrush = (terrainBrush + 1) % 4;
                surface.setTerrainBrush(terrainBrush);
                String[] brushes = {"Raise", "Lower", "Smooth", "Flatten"};
                Toast.makeText(this, "Terrain brush: " + brushes[terrainBrush], Toast.LENGTH_SHORT).show();
            } else {
                activeTool = tool;
                surface.setEditorTool(tool);
            }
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

        addObjectRow(panel, 0, 1, "Landscape");
        addObjectRow(panel, 1, 4, "Main Cube");
        addObjectRow(panel, 2, 5, "Secondary Cube");
        addObjectRow(panel, 3, 6, "Third Cube");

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

        View assetDivider = new View(this);
        assetDivider.setBackgroundColor(COLOR_LINE);
        LinearLayout.LayoutParams assetDividerParams = new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(1));
        assetDividerParams.topMargin = dp(7);
        assetDividerParams.bottomMargin = dp(5);
        panel.addView(assetDivider, assetDividerParams);
        TextView assetHeading = label("ASSET BROWSER", 9, COLOR_MUTED, true);
        panel.addView(assetHeading, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(20)));
        assetBrowser = new LinearLayout(this);
        assetBrowser.setOrientation(LinearLayout.VERTICAL);
        TextView emptyAssets = label("No imported assets", 9, COLOR_MUTED, false);
        assetBrowser.addView(emptyAssets);
        panel.addView(assetBrowser, new LinearLayout.LayoutParams(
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
                    : activeTool == 2 ? "DRAG: ROTATE"
                    : activeTool == 3 ? "DRAG: SCALE" : "DRAG: SCULPT TERRAIN";
            statusText.setText("PERSPECTIVE  •  TAP: SELECT  •  " + gesture
                    + "  •  PINCH: ZOOM  •  2 FINGERS: PAN");
        }
    }

    private void onSelectionChanged(int objectIndex) {
        selectedObject = objectIndex;
        String[] names = {"", "Landscape", "", "", "Main Cube", "Secondary Cube", "Third Cube"};
        String selectedName = objectIndex >= 0 && objectIndex < names.length
                ? names[objectIndex] : null;
        if (selectedDetails != null) {
            selectedDetails.setText(selectedName == null ? "No object selected" : selectedName);
        }
        for (int i = 0; i < objectRows.length; i++) {
            if (objectRows[i] != null) {
                int[] rowObjectIndices = {1, 4, 5, 6};
                int index = rowObjectIndices[i];
                objectRows[i].setBackgroundColor(index == objectIndex
                        ? COLOR_LINE : COLOR_PANEL);
            }
        }
    }


    private void launchModelPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[] {
                "model/gltf-binary", "model/gltf+json", "application/octet-stream"
        });
        startActivityForResult(intent, REQUEST_IMPORT_MODEL);
    }

    private String displayName(Uri uri) {
        try (Cursor cursor = getContentResolver().query(uri, null, null, null, null)) {
            if (cursor != null && cursor.moveToFirst()) {
                int column = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (column >= 0) return cursor.getString(column);
            }
        } catch (Exception ignored) { }
        return "imported_model.glb";
    }

    private File copyImportToAppStorage(Uri uri, String name) throws Exception {
        File directory = new File(getExternalFilesDir(null), "Imports");
        if (!directory.exists() && !directory.mkdirs()) throw new Exception("Cannot create Imports folder");
        String safeName = name.replaceAll("[^A-Za-z0-9._-]", "_");
        File destination = new File(directory, System.currentTimeMillis() + "_" + safeName);
        try (InputStream input = getContentResolver().openInputStream(uri);
             FileOutputStream output = new FileOutputStream(destination)) {
            if (input == null) throw new Exception("Cannot open selected file");
            byte[] buffer = new byte[32768];
            int read;
            while ((read = input.read(buffer)) != -1) output.write(buffer, 0, read);
        }
        return destination;
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != REQUEST_IMPORT_MODEL || resultCode != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        String name = displayName(uri);
        try {
            File copied = copyImportToAppStorage(uri, name);
            Toast.makeText(this, "Importing " + name, Toast.LENGTH_SHORT).show();
            surface.importModel(copied.getAbsolutePath(), count -> {
                if (count <= 0) {
                    Toast.makeText(this, "Import failed. Check GLB/glTF file and texture references.", Toast.LENGTH_LONG).show();
                    return;
                }
                addImportedAsset(name, nextImportedObjectIndex);
                nextImportedObjectIndex += count;
                Toast.makeText(this, "Imported " + count + " mesh primitive(s)", Toast.LENGTH_LONG).show();
            });
        } catch (Exception error) {
            Toast.makeText(this, "File copy failed: " + error.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    private void addImportedAsset(String name, int firstObjectIndex) {
        if (assetBrowser == null) return;
        if (assetBrowser.getChildCount() == 1
                && assetBrowser.getChildAt(0) instanceof TextView
                && ((TextView) assetBrowser.getChildAt(0)).getText().toString().equals("No imported assets")) {
            assetBrowser.removeAllViews();
        }
        TextView row = label("▣  " + name, 9, COLOR_TEXT, false);
        row.setPadding(dp(2), dp(2), 0, dp(2));
        row.setOnClickListener(v -> {
            surface.selectObject(firstObjectIndex);
            onSelectionChanged(firstObjectIndex);
        });
        assetBrowser.addView(row, new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(24)));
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
