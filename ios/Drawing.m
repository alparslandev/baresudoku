#include "BoardView.h"

static const float GLYPH_PATHS[] = {
    0, 0, 0.56f, 2, -0.16f, 0.44f, -0.62f, 0.14f, -0.62f, -0.2f, 2, -0.62f, -0.44f, -0.44f, -0.58f, -0.26f, -0.58f, 2, -0.13f, -0.58f, -0.03f, -0.5f, 0, -0.4f, 2, 0.03f, -0.5f, 0.13f, -0.58f, 0.26f, -0.58f, 2, 0.44f, -0.58f, 0.62f, -0.44f, 0.62f, -0.2f, 2, 0.62f, 0.14f, 0.16f, 0.44f, 0, 0.56f, 3,
    0, 0, -0.58f, 1, 0, 0.58f, 0, -0.58f, 0, 1, 0.58f, 0,
    0, -0.32f, -0.56f, 1, 0.56f, 0, 1, -0.32f, 0.56f, 3,
    0, -0.62f, 0.6f, 1, 0.62f, 0.6f, 0, -0.36f, 0.36f, 1, -0.36f, 0.06f, 0, 0, 0.36f, 1, 0, -0.56f, 0, 0.36f, 0.36f, 1, 0.36f, -0.22f,
    0, -0.58f, -0.42f, 1, 0.58f, -0.42f, 1, 0.58f, 0.6f, 1, -0.58f, 0.6f, 3, 0, -0.58f, -0.1f, 1, 0.58f, -0.1f, 0, -0.28f, -0.64f, 1, -0.28f, -0.3f, 0, 0.28f, -0.64f, 1, 0.28f, -0.3f, 5, 0.24f, 0.27f, 0.1f,
    0, 0.425f, -0.114f, 1, 0.622f, -0.099f, 1, 0.622f, 0.099f, 1, 0.425f, 0.114f, 1, 0.381f, 0.22f, 1, 0.51f, 0.37f, 1, 0.37f, 0.51f, 1, 0.22f, 0.381f, 1, 0.114f, 0.425f, 1, 0.099f, 0.622f, 1, -0.099f, 0.622f, 1, -0.114f, 0.425f, 1, -0.22f, 0.381f, 1, -0.37f, 0.51f, 1, -0.51f, 0.37f, 1, -0.381f, 0.22f, 1, -0.425f, 0.114f, 1, -0.622f, 0.099f, 1, -0.622f, -0.099f, 1, -0.425f, -0.114f, 1, -0.381f, -0.22f, 1, -0.51f, -0.37f, 1, -0.37f, -0.51f, 1, -0.22f, -0.381f, 1, -0.114f, -0.425f, 1, -0.099f, -0.622f, 1, 0.099f, -0.622f, 1, 0.114f, -0.425f, 1, 0.22f, -0.381f, 1, 0.37f, -0.51f, 1, 0.51f, -0.37f, 1, 0.381f, -0.22f, 3, 4, 0, 0, 0.17f,
    0, 0.2f, -0.52f, 1, -0.32f, 0, 1, 0.2f, 0.52f,
    0, -0.24f, -0.16f, 1, -0.5f, -0.16f, 1, -0.5f, 0.62f, 1, 0.5f, 0.62f, 1, 0.5f, -0.16f, 1, 0.24f, -0.16f, 0, 0, 0.22f, 1, 0, -0.64f, 0, -0.25f, -0.4f, 1, 0, -0.64f, 1, 0.25f, -0.4f,
    0, -0.46f, -0.46f, 1, 0.46f, 0.46f, 0, 0.46f, -0.46f, 1, -0.46f, 0.46f,
    0, -0.38f, -0.58f, 1, 0.38f, -0.58f, 1, 0.38f, -0.2f, 2, 0.38f, 0.05f, 0.2f, 0.2f, 0, 0.2f, 2, -0.2f, 0.2f, -0.38f, 0.05f, -0.38f, -0.2f, 3, 0, 0.38f, -0.46f, 1, 0.6f, -0.46f, 1, 0.6f, -0.32f, 2, 0.6f, -0.16f, 0.5f, -0.07f, 0.37f, -0.06f, 0, -0.38f, -0.46f, 1, -0.6f, -0.46f, 1, -0.6f, -0.32f, 2, -0.6f, -0.16f, -0.5f, -0.07f, -0.37f, -0.06f, 0, 0, 0.2f, 1, 0, 0.6f, 0, -0.3f, 0.6f, 1, 0.3f, 0.6f,
    0, 0, -0.6f, 1, 0.165f, -0.167f, 1, 0.628f, -0.144f, 1, 0.266f, 0.147f, 1, 0.388f, 0.594f, 1, 0, 0.34f, 1, -0.388f, 0.594f, 1, -0.266f, 0.147f, 1, -0.628f, -0.144f, 1, -0.165f, -0.167f, 3,
    0, -0.64f, 0, 2, -0.38f, -0.44f, 0.38f, -0.44f, 0.64f, 0, 2, 0.38f, 0.44f, -0.38f, 0.44f, -0.64f, 0, 3, 4, 0, 0, 0.18f,
    4, 0, 0.07f, 0.52f, 0, -0.16f, -0.62f, 1, 0.16f, -0.62f, 0, 0, -0.62f, 1, 0, -0.45f, 0, 0, 0.07f, 1, 0.2f, -0.13f,
    0, 0.45f, -0.21f, 2, 0.555f, -0.028f, 0.541f, 0.2f, 0.413f, 0.367f, 2, 0.285f, 0.533f, 0.069f, 0.607f, -0.135f, 0.552f, 2, -0.338f, 0.498f, -0.488f, 0.326f, -0.516f, 0.118f, 2, -0.543f, -0.091f, -0.442f, -0.295f, -0.26f, -0.4f, 0, 0.398f, 0.085f, 1, 0.45f, -0.21f, 1, 0.732f, -0.107f
};
static const int GLYPH_START[] = {0, 46, 58, 68, 92, 127, 228, 237, 270, 282, 350, 381, 403, 425, 465};

UIColor *rgb(uint32_t argb) {
    return [UIColor colorWithRed:((argb >> 16) & 255) / 255.0 green:((argb >> 8) & 255) / 255.0 blue:(argb & 255) / 255.0 alpha:(argb >> 24) / 255.0];
}

static UIFont *fontOf(CGFloat size, int style) {
    if (style == 2) return [UIFont monospacedDigitSystemFontOfSize:size weight:UIFontWeightRegular];
    return [UIFont systemFontOfSize:size weight:style == 1 ? UIFontWeightBold : style == 3 ? UIFontWeightSemibold : UIFontWeightRegular];
}

CGFloat textWidth(NSString *s, CGFloat size, int style) {
    return [s sizeWithAttributes:@{NSFontAttributeName: fontOf(size, style)}].width;
}

CGFloat fit(NSString *s, CGFloat size, CGFloat maxWidth) {
    CGFloat w = textWidth(s, size, 0);
    return w > maxWidth ? size * maxWidth / w : size;
}

void drawText(NSString *s, CGFloat cx, CGFloat cy, CGFloat size, UIColor *color, int style) {
    NSDictionary *attrs = @{NSFontAttributeName: fontOf(size, style), NSForegroundColorAttributeName: color};
    CGSize sz = [s sizeWithAttributes:attrs];
    [s drawAtPoint:CGPointMake(cx - sz.width / 2, cy - sz.height / 2) withAttributes:attrs];
}

void fillRect(CGFloat l, CGFloat t, CGFloat r, CGFloat b, UIColor *color, CGFloat radius) {
    [color setFill];
    CGRect rect = CGRectMake(l, t, r - l, b - t);
    if (radius > 0) [[UIBezierPath bezierPathWithRoundedRect:rect cornerRadius:radius] fill];
    else UIRectFill(rect);
}

void strokeSetup(CGContextRef c, UIColor *color, CGFloat width) {
    CGContextSetStrokeColorWithColor(c, color.CGColor);
    CGContextSetLineWidth(c, width);
    CGContextSetLineCap(c, kCGLineCapRound);
    CGContextSetLineJoin(c, kCGLineJoinRound);
}

static void drawGlyph(int kind, CGFloat cx, CGFloat cy, CGFloat s, UIColor *color) {
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, color, s * 0.18);
    CGContextSetFillColorWithColor(c, color.CGColor);
    const float *v = GLYPH_PATHS + GLYPH_START[kind], *end = GLYPH_PATHS + GLYPH_START[kind + 1];
    while (v < end) {
        int op = (int)*v++;
        if (op == 0) CGContextMoveToPoint(c, cx + v[0] * s, cy + v[1] * s);
        else if (op == 1) CGContextAddLineToPoint(c, cx + v[0] * s, cy + v[1] * s);
        else if (op == 2) CGContextAddCurveToPoint(c, cx + v[0] * s, cy + v[1] * s, cx + v[2] * s, cy + v[3] * s, cx + v[4] * s, cy + v[5] * s);
        else if (op == 3) CGContextClosePath(c);
        else if (op == 4) CGContextAddEllipseInRect(c, CGRectMake(cx + (v[0] - v[2]) * s, cy + (v[1] - v[2]) * s, v[2] * 2 * s, v[2] * 2 * s));
        else {
            CGContextStrokePath(c);
            CGContextFillEllipseInRect(c, CGRectMake(cx + (v[0] - v[2]) * s, cy + (v[1] - v[2]) * s, v[2] * 2 * s, v[2] * 2 * s));
        }
        v += op == 2 ? 6 : op >= 4 ? 3 : op == 3 ? 0 : 2;
    }
    CGContextStrokePath(c);
}

static NSString *glyphless(NSString *label, int glyph) {
    NSString *mark = glyph == G_HEART ? @"\u2665 " : glyph == G_STAR ? @"\u2605 " : nil;
    return mark && [label hasPrefix:mark] ? [label substringFromIndex:mark.length] : label;
}

void drawLabel(NSString *label, int glyph, CGRect r, CGFloat size, UIColor *color, int style) {
    CGFloat maxWidth = r.size.width * 0.9, cy = CGRectGetMidY(r);
    if (glyph != G_NONE) {
        NSString *bare = glyphless(label, glyph);
        CGFloat font = fit(bare, size, maxWidth), width = textWidth(bare, font, style);
        CGFloat s = font * 0.62, gap = font * 0.42, room = s * 1.3 + gap;
        CGFloat spare = maxWidth - width;
        if (spare < room && spare >= room * 0.6) {
            s *= spare / room;
            gap *= spare / room;
            room = spare;
        }
        if (spare >= room) {
            CGFloat left = CGRectGetMidX(r) - (width + room) / 2;
            drawGlyph(glyph, left + s * 0.65, cy, s, color);
            drawText(bare, left + room + width / 2, cy, font, color, style);
            return;
        }
    }
    drawText(label, CGRectGetMidX(r), cy, fit(label, size, maxWidth), color, style);
}
