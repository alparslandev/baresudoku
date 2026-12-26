#include "app.h"

static const char APP_ID[] = "com.baresudoku.BareSudoku";
static GtkApplication *app;
static GtkWindow *window;
static GtkWidget *area;
static GtkCssProvider *css;
static guint inhibitCookie;
static float dragX, dragY;

void invalidate(void) {
    if (area) gtk_widget_queue_draw(area);
}

void openUrl(const char *url) {
    GtkUriLauncher *launcher = gtk_uri_launcher_new(url);
    gtk_uri_launcher_launch(launcher, window, NULL, NULL, NULL);
    g_object_unref(launcher);
}

void copyText(const char *s) {
    gdk_clipboard_set_text(gdk_display_get_clipboard(gdk_display_get_default()), s);
}

void closeWindow(void) {
    if (window) gtk_window_close(window);
}

void runLater(int delayMs, GSourceFunc fn, void *data) {
    g_timeout_add((guint)delayMs, fn, data);
}

void inhibitIdle(bool on) {
    if (on && !inhibitCookie && window) inhibitCookie = gtk_application_inhibit(app, window, GTK_APPLICATION_INHIBIT_IDLE, text[S_TITLE]);
    if (!on && inhibitCookie) {
        gtk_application_uninhibit(app, inhibitCookie);
        inhibitCookie = 0;
    }
}

static bool minimized(void) {
    GdkSurface *surface = window ? gtk_native_get_surface(GTK_NATIVE(window)) : NULL;
    return surface && GDK_IS_TOPLEVEL(surface) && (gdk_toplevel_get_state(GDK_TOPLEVEL(surface)) & GDK_TOPLEVEL_STATE_MINIMIZED);
}

bool focused(void) {
    if (selftestMode) return true;
    return window && gtk_window_is_active(window) && !minimized();
}

void windowColors(void) {
    if (!css) return;
    uint32_t fg = cKeyText & 0xFFFFFF, bg = cBg & 0xFFFFFF;
    char *rules = g_strdup_printf("window.bare, window.bare headerbar { background-color: #%06x; color: #%06x; box-shadow: none; } "
        "window.bare { --window-bg-color: #%06x; --headerbar-bg-color: #%06x; --headerbar-fg-color: #%06x; --headerbar-shade-color: transparent; }",
        bg, fg, bg, bg, fg);
    gtk_css_provider_load_from_string(css, rules);
    g_free(rules);
}

static void draw(GtkDrawingArea *drawing, cairo_t *target, int width, int height, void *data) {
    viewW = (float)width;
    viewH = (float)height;
    layoutWidth(viewW, viewH);
    canvasBegin(target);
    paintAll();
}

static void resize(GtkDrawingArea *drawing, int width, int height, void *data) {
    viewW = (float)width;
    viewH = (float)height;
    layoutWidth(viewW, viewH);
    invalidate();
}

static void dragBegin(GtkGestureDrag *gesture, double x, double y, void *data) {
    gtk_widget_grab_focus(area);
    dragX = (float)x;
    dragY = (float)y;
    if (keyboardFocus) {
        keyboardFocus = false;
        invalidate();
    }
    downAt(dragX, dragY);
}

static void dragUpdate(GtkGestureDrag *gesture, double dx, double dy, void *data) {
    moveAt(dragX + (float)dx, dragY + (float)dy);
}

static void dragEnd(GtkGestureDrag *gesture, double dx, double dy, void *data) {
    upAt(dragX + (float)dx, dragY + (float)dy);
}

static void dragCancel(GtkGesture *gesture, GdkEventSequence *sequence, void *data) {
    downTarget = -1;
}

static bool keyIn(GdkDisplay *display, guint keycode, guint want) {
    GdkKeymapKey *keys = NULL;
    guint *vals = NULL;
    int n = 0;
    bool found = false;
    if (gdk_display_map_keycode(display, keycode, &keys, &vals, &n)) {
        for (int i = 0; i < n && !found; i++) if (keys[i].group == 0 && keys[i].level <= 1 && gdk_keyval_to_lower(vals[i]) == want) found = true;
    }
    g_free(keys);
    g_free(vals);
    return found;
}

static bool pressed(guint keyval, guint keycode, guint want) {
    if (gdk_keyval_to_lower(keyval) == want) return true;
    if (keyval < 128 && keyval != GDK_KEY_VoidSymbol) return false;
    return keyIn(gdk_display_get_default(), keycode, want);
}

static int digitOf(guint keyval, guint keycode) {
    if (keyval >= GDK_KEY_KP_0 && keyval <= GDK_KEY_KP_9) return (int)(keyval - GDK_KEY_KP_0);
    if (keyval >= GDK_KEY_0 && keyval <= GDK_KEY_9) return (int)(keyval - GDK_KEY_0);
    if (keyval < 128 && !(keyval >= 'a' && keyval <= 'z') && !(keyval >= 'A' && keyval <= 'Z')) {
        for (guint d = 0; d <= 9; d++) if (keyIn(gdk_display_get_default(), keycode, GDK_KEY_0 + d)) return (int)d;
    }
    return -1;
}

static gboolean keyPressed(GtkEventControllerKey *controller, guint keyval, guint keycode, GdkModifierType state, void *data) {
    bool ctrl = (state & GDK_CONTROL_MASK) != 0, shift = (state & GDK_SHIFT_MASK) != 0;
    int digit = digitOf(keyval, keycode);
    int key = KEY_NONE;
    if (ctrl && (pressed(keyval, keycode, GDK_KEY_q) || pressed(keyval, keycode, GDK_KEY_w))) {
        closeWindow();
        return TRUE;
    }
    if (digit >= 1 && digit <= 9) key = KEY_DIGIT;
    else if (keyval == GDK_KEY_Up || keyval == GDK_KEY_KP_Up) key = KEY_UP;
    else if (keyval == GDK_KEY_Down || keyval == GDK_KEY_KP_Down) key = KEY_DOWN;
    else if (keyval == GDK_KEY_Left || keyval == GDK_KEY_KP_Left) key = KEY_LEFT;
    else if (keyval == GDK_KEY_Right || keyval == GDK_KEY_KP_Right) key = KEY_RIGHT;
    else if (keyval == GDK_KEY_ISO_Left_Tab || (keyval == GDK_KEY_Tab && shift)) key = KEY_BACKTAB;
    else if (keyval == GDK_KEY_Tab || keyval == GDK_KEY_KP_Tab) key = KEY_TAB;
    else if (keyval == GDK_KEY_BackSpace || keyval == GDK_KEY_Delete || keyval == GDK_KEY_KP_Delete || digit == 0) key = KEY_ERASE;
    else if ((ctrl && pressed(keyval, keycode, GDK_KEY_y)) || ((pressed(keyval, keycode, GDK_KEY_u) || (ctrl && pressed(keyval, keycode, GDK_KEY_z))) && shift)) key = KEY_REDO;
    else if (pressed(keyval, keycode, GDK_KEY_u) || (ctrl && pressed(keyval, keycode, GDK_KEY_z))) key = KEY_UNDO;
    else if (ctrl) return FALSE;
    else if (pressed(keyval, keycode, GDK_KEY_n)) key = KEY_NOTES;
    else if (pressed(keyval, keycode, GDK_KEY_f)) key = KEY_FILL;
    else if (pressed(keyval, keycode, GDK_KEY_h)) key = KEY_HINT;
    else if (pressed(keyval, keycode, GDK_KEY_c)) key = KEY_COLOR;
    else if (keyval == GDK_KEY_Escape) key = KEY_ESCAPE;
    else if (keyval == GDK_KEY_Return || keyval == GDK_KEY_KP_Enter || keyval == GDK_KEY_space || keyval == GDK_KEY_KP_Space) key = KEY_SELECT;
    if (key == KEY_NONE) return FALSE;
    return handleKey(key, digit) ? TRUE : FALSE;
}

static void activeChanged(GObject *object, GParamSpec *spec, void *data) {
    focusChanged(focused());
}

static void stateChanged(GObject *object, GParamSpec *spec, void *data) {
    if (minimized()) hidden();
    else focusChanged(focused());
}

static void realized(GtkWidget *widget, void *data) {
    GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(widget));
    if (surface) g_signal_connect(surface, "notify::state", G_CALLBACK(stateChanged), NULL);
}

static void styleChanged(GObject *object, GParamSpec *spec, void *data) {
    themeChanged();
}

static void savePlacement(void) {
    if (selftestMode || !window) return;
    int w = 0, h = 0;
    gtk_window_get_default_size(window, &w, &h);
    char buf[64];
    snprintf(buf, sizeof buf, "%d,%d,%d", w, h, gtk_window_is_maximized(window) ? 1 : 0);
    prefSet("ws", buf);
}

static gboolean closeRequest(GtkWindow *w, void *data) {
    game_pause(&game, nowMs());
    saveGame();
    savePlacement();
    prefsFlush();
    inhibitIdle(false);
    return FALSE;
}

static gboolean flushSoon(void *data) {
    prefsFlush();
    return G_SOURCE_CONTINUE;
}

static void buildWindow(void) {
    window = GTK_WINDOW(adw_application_window_new(app));
    gtk_widget_add_css_class(GTK_WIDGET(window), "bare");
    gtk_window_set_title(window, text[S_TITLE]);
    int w = 1100, h = 800, maximized = 0;
    if (shotW > 0) {
        w = (int)shotW;
        h = (int)shotH + 47;
    } else if (sscanf(prefStr("ws"), "%d,%d,%d", &w, &h, &maximized) != 3 || w < 420 || h < 480) {
        w = 1100;
        h = 800;
        maximized = 0;
    }
    gtk_window_set_default_size(window, w, h);
    if (maximized) gtk_window_maximize(window);

    GtkWidget *view = adw_toolbar_view_new();
    GtkWidget *header = adw_header_bar_new();
    adw_toolbar_view_add_top_bar(ADW_TOOLBAR_VIEW(view), header);
    area = gtk_drawing_area_new();
    gtk_widget_set_size_request(area, 420, 440);
    gtk_widget_set_hexpand(area, TRUE);
    gtk_widget_set_vexpand(area, TRUE);
    gtk_widget_set_focusable(area, TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(area), draw, NULL, NULL);
    g_signal_connect(area, "resize", G_CALLBACK(resize), NULL);
    adw_toolbar_view_set_content(ADW_TOOLBAR_VIEW(view), area);
    adw_application_window_set_content(ADW_APPLICATION_WINDOW(window), view);

    GtkGesture *drag = gtk_gesture_drag_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(drag), GDK_BUTTON_PRIMARY);
    g_signal_connect(drag, "drag-begin", G_CALLBACK(dragBegin), NULL);
    g_signal_connect(drag, "drag-update", G_CALLBACK(dragUpdate), NULL);
    g_signal_connect(drag, "drag-end", G_CALLBACK(dragEnd), NULL);
    g_signal_connect(drag, "cancel", G_CALLBACK(dragCancel), NULL);
    gtk_widget_add_controller(area, GTK_EVENT_CONTROLLER(drag));

    GtkEventController *keys = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keys, GTK_PHASE_CAPTURE);
    g_signal_connect(keys, "key-pressed", G_CALLBACK(keyPressed), NULL);
    gtk_widget_add_controller(GTK_WIDGET(window), keys);

    g_signal_connect(window, "notify::is-active", G_CALLBACK(activeChanged), NULL);
    g_signal_connect(window, "realize", G_CALLBACK(realized), NULL);
    g_signal_connect(window, "close-request", G_CALLBACK(closeRequest), NULL);
    gtk_window_present(window);
    gtk_widget_grab_focus(area);
}

static void startup(GApplication *application, void *data) {
    gtk_window_set_default_icon_name(APP_ID);
    prefsOpen();
    loadTexts();
    restoreState();
    graphicsOpen();
    css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_display(gdk_display_get_default(), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    AdwStyleManager *manager = adw_style_manager_get_default();
    g_signal_connect(manager, "notify::dark", G_CALLBACK(styleChanged), NULL);
    g_signal_connect(manager, "notify::high-contrast", G_CALLBACK(styleChanged), NULL);
    applyTheme();
    g_timeout_add_seconds(2, flushSoon, NULL);
}

static void activate(GApplication *application, void *data) {
    if (window) {
        gtk_window_present(window);
        return;
    }
    buildWindow();
    shown();
    if (selftestMode) selftestStart();
}

static void shutdown(GApplication *application, void *data) {
    prefsFlush();
}

int main(int argc, char **argv) {
    selftestMode = getenv("BARESUDOKU_SELFTEST");
    if (selftestMode && !selftestMode[0]) selftestMode = NULL;
    const char *size = getenv("BARESUDOKU_SHOT_SIZE");
    if (size && sscanf(size, "%fx%f", &shotW, &shotH) != 2) shotW = shotH = 0;
    const char *scale = getenv("BARESUDOKU_SHOT_SCALE");
    if (scale) shotScale = (float)g_ascii_strtod(scale, NULL);
    if (shotScale <= 0) shotScale = 1;
    bool insideSnap = getenv("SNAP_NAME") != NULL;
    app = GTK_APPLICATION(adw_application_new(APP_ID, selftestMode || insideSnap ? G_APPLICATION_NON_UNIQUE : G_APPLICATION_DEFAULT_FLAGS));
    g_signal_connect(app, "startup", G_CALLBACK(startup), NULL);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    g_signal_connect(app, "shutdown", G_CALLBACK(shutdown), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
