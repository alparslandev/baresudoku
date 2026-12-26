#include <gtk/gtk.h>
#include <webkit/webkit.h>
#include <string.h>

#define APP_ID "com.baresudoku.BareSudoku"
#define SCHEME "bare"
#define HOST "sudoku"
#define ORIGIN SCHEME "://" HOST
#define SITE "https://baresudoku.com"

static const char *HIDDEN_CSS = "#about,#foot,#stores,#support-btn{display:none!important}";
static const char *QUIET_JS = "navigator.sendBeacon=function(){return false};";

static char *site_root;

static char *local_file(const char *path) {
  if (!path || path[0] != '/' || strstr(path, "..")) return NULL;
  size_t n = strlen(path);
  char *file = path[n - 1] == '/' ? g_strconcat(site_root, path, "index.html", NULL) : g_build_filename(site_root, path, NULL);
  if (g_file_test(file, G_FILE_TEST_IS_REGULAR)) return file;
  g_free(file);
  return NULL;
}

static const char *type_of(const char *file) {
  if (g_str_has_suffix(file, ".html")) return "text/html";
  if (g_str_has_suffix(file, ".js")) return "text/javascript";
  if (g_str_has_suffix(file, ".json")) return "application/json";
  if (g_str_has_suffix(file, ".css")) return "text/css";
  if (g_str_has_suffix(file, ".png")) return "image/png";
  if (g_str_has_suffix(file, ".svg")) return "image/svg+xml";
  if (g_str_has_suffix(file, ".ico")) return "image/x-icon";
  return "application/octet-stream";
}

static void serve(WebKitURISchemeRequest *request, gpointer unused) {
  char *file = local_file(webkit_uri_scheme_request_get_path(request));
  char *data = NULL;
  gsize size = 0;
  if (!file || !g_file_get_contents(file, &data, &size, NULL)) {
    GError *error = g_error_new_literal(G_IO_ERROR, G_IO_ERROR_NOT_FOUND, "not found");
    webkit_uri_scheme_request_finish_error(request, error);
    g_error_free(error);
    g_free(file);
    return;
  }
  GInputStream *stream = g_memory_input_stream_new_from_data(data, size, g_free);
  webkit_uri_scheme_request_finish(request, stream, size, type_of(file));
  g_object_unref(stream);
  g_free(file);
}

static char *lang_file(void) {
  return g_build_filename(g_get_user_config_dir(), "baresudoku", "language", NULL);
}

static gboolean has_lang(const char *code) {
  if (!code || !*code || strchr(code, '/') || strstr(code, "..")) return FALSE;
  char *path = g_strconcat("/", code, "/", NULL);
  char *file = local_file(path);
  gboolean found = file != NULL;
  g_free(file);
  g_free(path);
  return found;
}

static char *start_path(void) {
  char *saved = NULL;
  char *file = lang_file();
  if (g_file_get_contents(file, &saved, NULL, NULL)) g_strstrip(saved);
  g_free(file);
  if (saved && strcmp(saved, "en") == 0) {
    g_free(saved);
    return g_strdup("/");
  }
  if (has_lang(saved)) {
    char *path = g_strconcat("/", saved, "/", NULL);
    g_free(saved);
    return path;
  }
  g_free(saved);
  const char *const *names = g_get_language_names();
  for (int i = 0; names[i]; i++) {
    char *code = g_ascii_strdown(names[i], -1);
    char *cut = strpbrk(code, ".@");
    if (cut) *cut = 0;
    g_strdelimit(code, "_", '-');
    if (strcmp(code, "en") == 0 || g_str_has_prefix(code, "en-")) {
      g_free(code);
      return g_strdup("/");
    }
    if (strcmp(code, "zh-tw") == 0 || strcmp(code, "zh-hk") == 0) {
      g_free(code);
      code = g_strdup("zh-hant");
    } else if (g_str_has_prefix(code, "zh")) {
      g_free(code);
      code = g_strdup("zh-hans");
    }
    if (has_lang(code)) {
      char *path = g_strconcat("/", code, "/", NULL);
      g_free(code);
      return path;
    }
    char *dash = strchr(code, '-');
    if (dash) {
      *dash = 0;
      if (has_lang(code)) {
        char *path = g_strconcat("/", code, "/", NULL);
        g_free(code);
        return path;
      }
    }
    g_free(code);
  }
  return g_strdup("/");
}

static void remember_lang(const char *uri) {
  if (!g_str_has_prefix(uri, ORIGIN "/")) return;
  const char *path = uri + strlen(ORIGIN);
  char *code = NULL;
  if (strcmp(path, "/") == 0 || g_str_has_prefix(path, "/daily/")) {
    code = g_strdup("en");
  } else {
    const char *end = strchr(path + 1, '/');
    if (!end) return;
    code = g_strndup(path + 1, end - path - 1);
    if (!has_lang(code)) {
      g_free(code);
      return;
    }
  }
  char *file = lang_file();
  char *dir = g_path_get_dirname(file);
  g_mkdir_with_parents(dir, 0700);
  g_file_set_contents(file, code, -1, NULL);
  g_free(dir);
  g_free(file);
  g_free(code);
}

static void open_outside(GtkWidget *view, const char *uri) {
  char *target = g_str_has_prefix(uri, ORIGIN "/") ? g_strconcat(SITE, uri + strlen(ORIGIN), NULL) : g_strdup(uri);
  GtkUriLauncher *launcher = gtk_uri_launcher_new(target);
  GtkRoot *root = gtk_widget_get_root(view);
  gtk_uri_launcher_launch(launcher, GTK_IS_WINDOW(root) ? GTK_WINDOW(root) : NULL, NULL, NULL, NULL);
  g_object_unref(launcher);
  g_free(target);
}

static gboolean stays_inside(const char *uri) {
  if (!g_str_has_prefix(uri, ORIGIN "/")) return FALSE;
  char *path = g_strdup(uri + strlen(ORIGIN));
  char *cut = strpbrk(path, "?#");
  if (cut) *cut = 0;
  char *file = local_file(path);
  gboolean inside = file != NULL;
  g_free(file);
  g_free(path);
  return inside;
}

static gboolean decide(WebKitWebView *view, WebKitPolicyDecision *decision, WebKitPolicyDecisionType type, gpointer unused) {
  if (type != WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION && type != WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) return FALSE;
  WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(decision));
  const char *uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
  if (type == WEBKIT_POLICY_DECISION_TYPE_NAVIGATION_ACTION && stays_inside(uri)) {
    webkit_policy_decision_use(decision);
    return TRUE;
  }
  if (g_str_has_prefix(uri, ORIGIN "/") || g_str_has_prefix(uri, "http://") || g_str_has_prefix(uri, "https://") || g_str_has_prefix(uri, "mailto:")) {
    open_outside(GTK_WIDGET(view), uri);
  }
  webkit_policy_decision_ignore(decision);
  return TRUE;
}

static gboolean no_menu(WebKitWebView *view, WebKitContextMenu *menu, WebKitHitTestResult *hit, gpointer unused) {
  return TRUE;
}

static void probed(GObject *source, GAsyncResult *result, gpointer unused) {
  GError *error = NULL;
  JSCValue *value = webkit_web_view_evaluate_javascript_finish(WEBKIT_WEB_VIEW(source), result, &error);
  if (value) {
    char *text = jsc_value_to_string(value);
    g_print("probe: %s\n", text);
    g_free(text);
    g_object_unref(value);
  } else {
    g_print("probe error: %s\n", error->message);
    g_error_free(error);
  }
}

static void shot_done(GObject *source, GAsyncResult *result, gpointer unused) {
  GdkTexture *texture = webkit_web_view_get_snapshot_finish(WEBKIT_WEB_VIEW(source), result, NULL);
  if (texture) {
    gdk_texture_save_to_png(texture, g_getenv("BARESUDOKU_SHOT"));
    g_object_unref(texture);
  }
  g_application_quit(g_application_get_default());
}

static gboolean quit_later(gpointer unused) {
  g_application_quit(g_application_get_default());
  return G_SOURCE_REMOVE;
}

static gboolean check(gpointer data) {
  WebKitWebView *view = data;
  const char *probe = g_getenv("BARESUDOKU_PROBE");
  if (probe) webkit_web_view_evaluate_javascript(view, probe, -1, NULL, NULL, NULL, probed, NULL);
  if (g_getenv("BARESUDOKU_SHOT")) webkit_web_view_get_snapshot(view, WEBKIT_SNAPSHOT_REGION_VISIBLE, WEBKIT_SNAPSHOT_OPTIONS_NONE, NULL, shot_done, NULL);
  else if (probe) g_timeout_add(500, quit_later, NULL);
  return G_SOURCE_REMOVE;
}

static void loaded(WebKitWebView *view, WebKitLoadEvent event, gpointer unused) {
  if (event != WEBKIT_LOAD_FINISHED) return;
  remember_lang(webkit_web_view_get_uri(view));
  static gboolean checked;
  if (!checked && (g_getenv("BARESUDOKU_SHOT") || g_getenv("BARESUDOKU_PROBE"))) {
    checked = TRUE;
    g_timeout_add(2500, check, view);
  }
}

static void activate(GtkApplication *app, gpointer unused) {
  GList *windows = gtk_application_get_windows(app);
  if (windows) {
    gtk_window_present(GTK_WINDOW(windows->data));
    return;
  }
  WebKitWebContext *context = webkit_web_context_get_default();
  webkit_security_manager_register_uri_scheme_as_secure(webkit_web_context_get_security_manager(context), SCHEME);
  webkit_web_context_register_uri_scheme(context, SCHEME, serve, NULL, NULL);

  WebKitUserContentManager *content = webkit_user_content_manager_new();
  WebKitUserStyleSheet *sheet = webkit_user_style_sheet_new(HIDDEN_CSS, WEBKIT_USER_CONTENT_INJECT_ALL_FRAMES, WEBKIT_USER_STYLE_LEVEL_USER, NULL, NULL);
  webkit_user_content_manager_add_style_sheet(content, sheet);
  webkit_user_style_sheet_unref(sheet);
  WebKitUserScript *script = webkit_user_script_new(QUIET_JS, WEBKIT_USER_CONTENT_INJECT_ALL_FRAMES, WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START, NULL, NULL);
  webkit_user_content_manager_add_script(content, script);
  webkit_user_script_unref(script);

  GtkWidget *view = g_object_new(WEBKIT_TYPE_WEB_VIEW, "web-context", context, "user-content-manager", content, NULL);
  g_object_unref(content);
  WebKitSettings *settings = webkit_web_view_get_settings(WEBKIT_WEB_VIEW(view));
  webkit_settings_set_enable_developer_extras(settings, FALSE);
  webkit_settings_set_enable_back_forward_navigation_gestures(settings, FALSE);
  g_signal_connect(view, "decide-policy", G_CALLBACK(decide), NULL);
  g_signal_connect(view, "context-menu", G_CALLBACK(no_menu), NULL);
  g_signal_connect(view, "load-changed", G_CALLBACK(loaded), NULL);

  GtkWidget *window = gtk_application_window_new(app);
  gtk_window_set_title(GTK_WINDOW(window), "Bare Sudoku");
  gtk_window_set_icon_name(GTK_WINDOW(window), APP_ID);
  gtk_window_set_default_size(GTK_WINDOW(window), 520, 880);
  gtk_window_set_child(GTK_WINDOW(window), view);

  char *path = start_path();
  char *uri = g_strconcat(ORIGIN, path, NULL);
  webkit_web_view_load_uri(WEBKIT_WEB_VIEW(view), uri);
  g_free(uri);
  g_free(path);
  gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
  const char *custom = g_getenv("BARESUDOKU_SITE");
  site_root = g_strdup(custom ? custom : DATADIR "/baresudoku/site");
  GtkApplication *app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
  int status = g_application_run(G_APPLICATION(app), argc, argv);
  g_object_unref(app);
  return status;
}
