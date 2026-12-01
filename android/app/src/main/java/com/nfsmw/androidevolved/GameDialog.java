package com.nfsmw.androidevolved;

import android.app.AlertDialog;
import android.content.Context;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.TextView;

/**
 * Overlay dialogs dressed like the game's own menu windows: a near-black panel with a pale olive frame,
 * white bold italic condensed headings and olive action buttons, instead of the system's white sheet.
 */
final class GameDialog extends AlertDialog.Builder {
    private static final int PANEL = 0xF2101210, FRAME = 0xFFA9BC8E, TEXT = 0xFFEDEDED, ACTION = 0xFFC3D6A5;

    GameDialog(Context context) { super(context, android.R.style.Theme_Material_Dialog_Alert); }

    @Override public AlertDialog create() {
        AlertDialog dialog = super.create();
        float dp = getContext().getResources().getDisplayMetrics().density;
        GradientDrawable panel = new GradientDrawable();
        panel.setColor(PANEL);
        panel.setCornerRadius(10 * dp);
        panel.setStroke(Math.round(3 * dp), FRAME);
        dialog.getWindow().setBackgroundDrawable(panel);
        // List rows and buttons appear when the dialog lays out; restyle whatever is there each layout.
        View decor = dialog.getWindow().getDecorView();
        decor.getViewTreeObserver().addOnGlobalLayoutListener(() -> style(decor, dialog));
        return dialog;
    }

    private static final Typeface HEADING = Typeface.create("sans-serif-condensed", Typeface.BOLD_ITALIC);
    private static final Typeface BODY = Typeface.create("sans-serif-condensed", Typeface.ITALIC);

    private static void style(View view, AlertDialog dialog) {
        if (view instanceof Button && !(view instanceof android.widget.CompoundButton)) {
            Button button = (Button) view;
            if (button.getTypeface() != HEADING) { button.setTypeface(HEADING); button.setTextColor(ACTION); button.setAllCaps(false); }
        } else if (view instanceof TextView) {
            TextView text = (TextView) view;
            boolean title = text.getId() == android.R.id.title || text.getId() == dialog.getContext().getResources()
                    .getIdentifier("alertTitle", "id", "android");
            Typeface face = title ? HEADING : BODY;
            if (text.getTypeface() != face) {
                text.setTypeface(face);
                if (!(text instanceof android.widget.EditText)) text.setTextColor(TEXT);
            }
        } else if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); ++i) style(group.getChildAt(i), dialog);
        }
    }
}
