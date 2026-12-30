#include "app.h"
#include "Scenes.h"

cairo_t *cr;
static PangoContext *measure;
static char fontFamily[128] = "Sans";
static float capRatio = 0.7f;

typedef struct {
    float size;
    int style;
    PangoFontDescription *font;
} FontEntry;
static FontEntry fonts[64];
static int fontNext;

uint32_t withAlpha(uint32_t argb, float alpha) {
    return (argb & 0xFFFFFF) | ((uint32_t)(alpha * 255 + 0.5f) << 24);
}

uint32_t shadeToward(uint32_t color, uint32_t target, float amount) {
    uint32_t out = 0xFF000000;
    for (int shift = 0; shift <= 16; shift += 8) {
        float from = (float)((color >> shift) & 255), to = (float)((target >> shift) & 255);
        out |= (uint32_t)lroundf(from + (to - from) * amount) << shift;
    }
    return out;
}

static void setColor(uint32_t argb) {
    cairo_set_source_rgba(cr, ((argb >> 16) & 255) / 255.0, ((argb >> 8) & 255) / 255.0, (argb & 255) / 255.0, (argb >> 24) / 255.0);
}

static PangoFontDescription *fontOf(float size, int style) {
    float key = roundf(size * 4) / 4;
    if (key < 1) key = 1;
    for (int i = 0; i < 64; i++) if (fonts[i].font && fonts[i].size == key && fonts[i].style == style) return fonts[i].font;
    FontEntry *e = &fonts[fontNext];
    fontNext = (fontNext + 1) % 64;
    if (e->font) pango_font_description_free(e->font);
    e->font = pango_font_description_new();
    pango_font_description_set_family(e->font, fontFamily);
    pango_font_description_set_weight(e->font, style == 1 ? PANGO_WEIGHT_BOLD : style == 3 ? PANGO_WEIGHT_SEMIBOLD : PANGO_WEIGHT_NORMAL);
    pango_font_description_set_absolute_size(e->font, key * PANGO_SCALE);
    e->size = key;
    e->style = style;
    return e->font;
}

static PangoLayout *layoutOf(const char *s, float size, int style) {
    PangoLayout *l = pango_layout_new(measure);
    pango_layout_set_font_description(l, fontOf(size, style));
    pango_layout_set_text(l, s, -1);
    if (style == 2) {
        PangoAttrList *attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_font_features_new("tnum 1"));
        pango_layout_set_attributes(l, attrs);
        pango_attr_list_unref(attrs);
    }
    return l;
}

float textWidth(const char *s, float size, int style) {
    PangoLayout *l = layoutOf(s, size, style);
    PangoRectangle logical;
    pango_layout_get_extents(l, NULL, &logical);
    g_object_unref(l);
    return (float)logical.width / PANGO_SCALE;
}

float fit(const char *s, float size, float maxWidth) {
    float w = textWidth(s, size, 0);
    return w > maxWidth ? size * maxWidth / w : size;
}

void drawText(const char *s, float cx, float cy, float size, uint32_t color, int style) {
    if (!s[0]) return;
    PangoLayout *l = layoutOf(s, size, style);
    PangoRectangle logical;
    pango_layout_get_extents(l, NULL, &logical);
    float key = roundf(size * 4) / 4;
    float baseline = (float)pango_layout_get_baseline(l) / PANGO_SCALE;
    float top = cy - baseline + capRatio * key / 2;
    float width = (float)logical.width / PANGO_SCALE;
    setColor(color);
    cairo_move_to(cr, cx - width / 2 - (float)logical.x / PANGO_SCALE, top);
    pango_cairo_show_layout(cr, l);
    g_object_unref(l);
}

void fillAll(uint32_t color) {
    cairo_save(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    setColor(color);
    cairo_paint(cr);
    cairo_restore(cr);
}

void fillArea(float l, float t, float r, float b, uint32_t color) {
    setColor(color);
    cairo_rectangle(cr, l, t, r - l, b - t);
    cairo_fill(cr);
}

static void roundedPath(float l, float t, float r, float b, float radius) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, r - radius, t + radius, radius, -G_PI / 2, 0);
    cairo_arc(cr, r - radius, b - radius, radius, 0, G_PI / 2);
    cairo_arc(cr, l + radius, b - radius, radius, G_PI / 2, G_PI);
    cairo_arc(cr, l + radius, t + radius, radius, G_PI, G_PI * 3 / 2);
    cairo_close_path(cr);
}

void fillRect(float l, float t, float r, float b, uint32_t color, float radius) {
    if (r <= l || b <= t) return;
    float most = fminf(r - l, b - t) / 2;
    if (radius > most) radius = most;
    if (radius < 0.01f) {
        fillArea(l, t, r, b, color);
        return;
    }
    roundedPath(l, t, r, b, radius);
    setColor(color);
    cairo_fill(cr);
}

void fillCircle(float cx, float cy, float r, uint32_t color) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * G_PI);
    setColor(color);
    cairo_fill(cr);
}

static void strokeWith(uint32_t color, float width, bool round) {
    setColor(color);
    cairo_set_line_width(cr, width);
    cairo_set_line_cap(cr, round ? CAIRO_LINE_CAP_ROUND : CAIRO_LINE_CAP_BUTT);
    cairo_set_line_join(cr, round ? CAIRO_LINE_JOIN_ROUND : CAIRO_LINE_JOIN_MITER);
    cairo_stroke(cr);
}

void strokeLine(float x1, float y1, float x2, float y2, uint32_t color, float width) {
    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x2, y2);
    strokeWith(color, width, false);
}

void strokeRect(float l, float t, float r, float b, uint32_t color, float width) {
    cairo_rectangle(cr, l, t, r - l, b - t);
    strokeWith(color, width, false);
}

void strokeRoundRect(float l, float t, float r, float b, float radius, uint32_t color, float width) {
    float most = fminf(r - l, b - t) / 2;
    if (radius > most) radius = most;
    roundedPath(l, t, r, b, radius);
    strokeWith(color, width, true);
}

void strokeCircle(float cx, float cy, float r, uint32_t color, float width) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * G_PI);
    strokeWith(color, width, true);
}

static cairo_surface_t *sceneOf(int k) {
    static const struct { const unsigned char *bytes; gsize size; } FILES[] = {{SCENE_CAT, sizeof SCENE_CAT}, {SCENE_SOLITAIRE, sizeof SCENE_SOLITAIRE}, {SCENE_MEOW, sizeof SCENE_MEOW}};
    static cairo_surface_t *scenes[3];
    static bool opened[3];
    if (!opened[k]) {
        opened[k] = true;
        GBytes *bytes = g_bytes_new_static(FILES[k].bytes, FILES[k].size);
        GdkTexture *texture = gdk_texture_new_from_bytes(bytes, NULL);
        g_bytes_unref(bytes);
        if (texture) {
            cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, gdk_texture_get_width(texture), gdk_texture_get_height(texture));
            gdk_texture_download(texture, cairo_image_surface_get_data(surface), (gsize)cairo_image_surface_get_stride(surface));
            cairo_surface_mark_dirty(surface);
            g_object_unref(texture);
            scenes[k] = surface;
        }
    }
    return scenes[k];
}

void drawScene(int k, Box r, float h, float radius) {
    cairo_surface_t *scene = sceneOf(k);
    if (!scene) return;
    float w = (float)cairo_image_surface_get_width(scene), tall = (float)cairo_image_surface_get_height(scene);
    float zoom = fmaxf(r.w / w, h / tall);
    cairo_save(cr);
    roundedPath(r.x, r.y, r.x + r.w, r.y + r.h, radius);
    cairo_clip(cr);
    cairo_rectangle(cr, r.x, r.y, r.w, h);
    cairo_clip(cr);
    cairo_translate(cr, r.x + (r.w - w * zoom) / 2, r.y + (h - tall * zoom) / 2);
    cairo_scale(cr, zoom, zoom);
    cairo_set_source_surface(cr, scene, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_GOOD);
    cairo_paint(cr);
    cairo_restore(cr);
}

void pathBegin(void) {
    cairo_new_path(cr);
}

void moveTo(float x, float y) {
    cairo_move_to(cr, x, y);
}

void lineTo(float x, float y) {
    cairo_line_to(cr, x, y);
}

void closeFigure(void) {
    cairo_close_path(cr);
}

void curveTo(float x1, float y1, float x2, float y2, float x, float y) {
    cairo_curve_to(cr, x1, y1, x2, y2, x, y);
}

void circleTo(float cx, float cy, float r) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * G_PI);
}

void pathStrokeWith(uint32_t color, float width, bool round, const float *dashes) {
    if (dashes) {
        double pattern[2] = {dashes[0] * width, dashes[1] * width};
        cairo_set_dash(cr, pattern, 2, 0);
    }
    strokeWith(color, width, round);
    if (dashes) cairo_set_dash(cr, NULL, 0, 0);
}

void pathStroke(uint32_t color, float width) {
    pathStrokeWith(color, width, true, NULL);
}

void canvasBegin(cairo_t *target) {
    cr = target;
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_GOOD);
}

static void systemFamily(void) {
    const char *forced = getenv("BARESUDOKU_FONT");
    if (forced && forced[0]) {
        snprintf(fontFamily, sizeof fontFamily, "%s", forced);
        return;
    }
    GtkSettings *settings = gtk_settings_get_default();
    char *name = NULL;
    if (settings) g_object_get(settings, "gtk-font-name", &name, NULL);
    if (!name) return;
    PangoFontDescription *d = pango_font_description_from_string(name);
    const char *family = pango_font_description_get_family(d);
    if (family && family[0]) snprintf(fontFamily, sizeof fontFamily, "%s", family);
    pango_font_description_free(d);
    g_free(name);
}

void graphicsOpen(void) {
    systemFamily();
    measure = pango_font_map_create_context(pango_cairo_font_map_get_default());
    cairo_font_options_t *options = cairo_font_options_create();
    cairo_font_options_set_hint_metrics(options, CAIRO_HINT_METRICS_OFF);
    cairo_font_options_set_hint_style(options, CAIRO_HINT_STYLE_NONE);
    cairo_font_options_set_antialias(options, CAIRO_ANTIALIAS_GRAY);
    pango_cairo_context_set_font_options(measure, options);
    cairo_font_options_destroy(options);
    pango_context_set_round_glyph_positions(measure, FALSE);
    PangoLayout *l = layoutOf("H", 100, 0);
    PangoRectangle ink;
    pango_layout_get_extents(l, &ink, NULL);
    float baseline = (float)pango_layout_get_baseline(l) / PANGO_SCALE;
    float cap = baseline - (float)ink.y / PANGO_SCALE;
    if (cap > 30 && cap < 100) capRatio = cap / 100;
    g_object_unref(l);
}
