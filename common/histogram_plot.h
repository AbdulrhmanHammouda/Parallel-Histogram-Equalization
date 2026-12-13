#ifndef HISTOGRAM_PLOT_H
#define HISTOGRAM_PLOT_H

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "image_io.h"

struct RGBCanvas {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgb;

    RGBCanvas(int w, int h, unsigned char bgR = 255, unsigned char bgG = 255, unsigned char bgB = 255)
        : width(w), height(h), rgb(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3) {
        fillRect(0, 0, w, h, bgR, bgG, bgB);
    }

    void setPixel(int x, int y, unsigned char r, unsigned char g, unsigned char b) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        std::size_t idx = (static_cast<std::size_t>(y) * width + x) * 3;
        rgb[idx] = r;
        rgb[idx + 1] = g;
        rgb[idx + 2] = b;
    }

    void fillRect(int x0, int y0, int w, int h, unsigned char r, unsigned char g, unsigned char b) {
        int x1 = std::min(width, x0 + w);
        int y1 = std::min(height, y0 + h);
        x0 = std::max(0, x0);
        y0 = std::max(0, y0);
        for (int y = y0; y < y1; ++y) {
            for (int x = x0; x < x1; ++x) {
                setPixel(x, y, r, g, b);
            }
        }
    }

    void drawRect(int x0, int y0, int w, int h, unsigned char r, unsigned char g, unsigned char b) {
        fillRect(x0, y0, w, 1, r, g, b);
        fillRect(x0, y0 + h - 1, w, 1, r, g, b);
        fillRect(x0, y0, 1, h, r, g, b);
        fillRect(x0 + w - 1, y0, 1, h, r, g, b);
    }

    void blit(int dstX, int dstY, const RGBCanvas& src) {
        for (int y = 0; y < src.height; ++y) {
            for (int x = 0; x < src.width; ++x) {
                std::size_t sIdx = (static_cast<std::size_t>(y) * src.width + x) * 3;
                setPixel(dstX + x, dstY + y, src.rgb[sIdx], src.rgb[sIdx + 1], src.rgb[sIdx + 2]);
            }
        }
    }

    void blitGrayScaled(int boxX, int boxY, int boxW, int boxH, const GrayImage& img) {
        if (img.width <= 0 || img.height <= 0) return;
        double scale = std::min(static_cast<double>(boxW) / img.width,
                                static_cast<double>(boxH) / img.height);
        int drawW = std::max(1, static_cast<int>(std::round(img.width * scale)));
        int drawH = std::max(1, static_cast<int>(std::round(img.height * scale)));
        int offX = boxX + (boxW - drawW) / 2;
        int offY = boxY + (boxH - drawH) / 2;

        // Area-averaged box sampling for crisp thumbnails on large images
        double srcStepX = static_cast<double>(img.width) / drawW;
        double srcStepY = static_cast<double>(img.height) / drawH;

        for (int y = 0; y < drawH; ++y) {
            int sy0 = static_cast<int>(y * srcStepY);
            int sy1 = std::min(img.height, std::max(sy0 + 1, static_cast<int>((y + 1) * srcStepY)));
            for (int x = 0; x < drawW; ++x) {
                int sx0 = static_cast<int>(x * srcStepX);
                int sx1 = std::min(img.width, std::max(sx0 + 1, static_cast<int>((x + 1) * srcStepX)));
                long long sum = 0;
                int count = 0;
                for (int sy = sy0; sy < sy1; ++sy) {
                    const unsigned char* row = img.pixels.data() + static_cast<std::size_t>(sy) * img.width;
                    for (int sx = sx0; sx < sx1; ++sx) {
                        sum += row[sx];
                        ++count;
                    }
                }
                unsigned char v = static_cast<unsigned char>(sum / std::max(1, count));
                setPixel(offX + x, offY + y, v, v, v);
            }
        }
        drawRect(offX - 1, offY - 1, drawW + 2, drawH + 2, 160, 160, 160);
    }

    bool savePNG(const std::string& path) const {
        return stbi_write_png(path.c_str(), width, height, 3, rgb.data(), width * 3) != 0;
    }
};

// Simple 5x7 bitmap glyphs for crisp labels & numbers (zero external font dependencies)
inline const unsigned char* getGlyph5x7(char c) {
    static const unsigned char blank[7] = {0,0,0,0,0,0,0};
    static const unsigned char digits[10][7] = {
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 0
        {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 1
        {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, // 2
        {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, // 3
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 4
        {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 5
        {0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E}, // 6
        {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 7
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 8
        {0x0E,0x11,0x11,0x0F,0x01,0x01,0x0E}  // 9
    };
    static const unsigned char letters[26][7] = {
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, // A
        {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // B
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // C
        {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, // D
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // E
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // F
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, // G
        {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // H
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // I
        {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, // J
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // K
        {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // L
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // M
        {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, // N
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // O
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // P
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // Q
        {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // R
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // S
        {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // T
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // U
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // V
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // W
        {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // X
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // Y
        {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}  // Z
    };
    static const unsigned char dot[7]    = {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C};
    static const unsigned char lparen[7] = {0x02,0x04,0x08,0x08,0x08,0x04,0x02};
    static const unsigned char rparen[7] = {0x08,0x04,0x02,0x02,0x02,0x04,0x08};
    static const unsigned char dash[7]   = {0x00,0x00,0x00,0x1F,0x00,0x00,0x00};
    static const unsigned char colon[7]  = {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00};

    if (c >= '0' && c <= '9') return digits[c - '0'];
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= 'a' && c <= 'z') return letters[c - 'a'];
    if (c == '.') return dot;
    if (c == '(') return lparen;
    if (c == ')') return rparen;
    if (c == '-') return dash;
    if (c == ':') return colon;
    return blank;
}

inline void drawText(RGBCanvas& canvas, int x, int y, const std::string& text,
                     int scale = 1, unsigned char r = 30, unsigned char g = 30, unsigned char b = 30) {
    int curX = x;
    for (char c : text) {
        const unsigned char* glyph = getGlyph5x7(c);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (glyph[row] & (1 << (4 - col))) {
                    canvas.fillRect(curX + col * scale, y + row * scale, scale, scale, r, g, b);
                }
            }
        }
        curX += 6 * scale;
    }
}

inline std::string formatFreqLabel(int val) {
    if (val >= 1000000) {
        int whole = val / 1000000;
        int tenth = (val % 1000000) / 100000;
        return std::to_string(whole) + "." + std::to_string(tenth) + "M";
    }
    if (val >= 10000) {
        return std::to_string(val / 1000) + "K";
    }
    return std::to_string(val);
}

inline RGBCanvas renderHistogramCanvas(const int hist[256], const std::string& title) {
    const int W = 640;
    const int H = 360;
    const int plotX = 82;
    const int plotY = 38;
    const int plotW = 512; // 2 pixels per intensity level (0..255)
    const int plotH = 248;

    RGBCanvas canvas(W, H, 214, 214, 214);
    canvas.fillRect(plotX, plotY, plotW, plotH, 255, 255, 255);
    canvas.drawRect(plotX - 1, plotY - 1, plotW + 2, plotH + 2, 70, 70, 70);

    // Determine Y-axis scale (clip extreme single-bin outliers so distribution body stays clear)
    std::vector<int> nonZero;
    nonZero.reserve(256);
    int maxBin = 1;
    for (int i = 0; i < 256; ++i) {
        if (hist[i] > maxBin) maxBin = hist[i];
        if (hist[i] > 0) nonZero.push_back(hist[i]);
    }
    int yMax = maxBin;
    if (nonZero.size() >= 10) {
        std::sort(nonZero.begin(), nonZero.end());
        int p95 = nonZero[(nonZero.size() * 95) / 100];
        if (p95 > 0 && maxBin > p95 * 4) {
            yMax = p95 * 3;
        }
    }
    yMax = std::max(1, yMax);

    // Horizontal grid lines & Y-axis labels
    const int gridSteps = 5;
    for (int s = 0; s <= gridSteps; ++s) {
        int gy = plotY + plotH - (s * plotH) / gridSteps;
        if (s > 0 && s < gridSteps) {
            canvas.fillRect(plotX, gy, plotW, 1, 232, 232, 232);
        }
        canvas.fillRect(plotX - 5, gy, 5, 1, 60, 60, 60);
        int labelVal = static_cast<int>(std::round((static_cast<double>(s) / gridSteps) * yMax));
        std::string lbl = formatFreqLabel(labelVal);
        int textW = static_cast<int>(lbl.size()) * 6;
        drawText(canvas, plotX - 10 - textW, gy - 3, lbl, 1, 30, 30, 30);
    }

    // Draw 256 blue intensity bars
    for (int level = 0; level < 256; ++level) {
        double ratio = std::min(1.0, static_cast<double>(hist[level]) / static_cast<double>(yMax));
        int barH = static_cast<int>(std::round(ratio * plotH));
        if (barH > 0) {
            int bx = plotX + level * 2;
            int by = plotY + plotH - barH;
            canvas.fillRect(bx, by, 2, barH, 108, 122, 224);
            canvas.fillRect(bx, by, 1, barH, 76, 88, 178);
        }
    }

    // Black-to-white grayscale intensity bar below the histogram (matching project spec)
    const int barY = plotY + plotH + 6;
    const int barH = 18;
    canvas.drawRect(plotX - 1, barY - 1, plotW + 2, barH + 2, 60, 60, 60);
    for (int level = 0; level < 256; ++level) {
        unsigned char g = static_cast<unsigned char>(level);
        canvas.fillRect(plotX + level * 2, barY, 2, barH, g, g, g);
    }

    // X-axis ticks (0, 50, 100, 150, 200, 250)
    const int ticks[] = {0, 50, 100, 150, 200, 250};
    for (int t : ticks) {
        int tx = plotX + t * 2;
        canvas.fillRect(tx, barY + barH + 1, 1, 5, 40, 40, 40);
        std::string lbl = std::to_string(t);
        drawText(canvas, tx - static_cast<int>(lbl.size()) * 3, barY + barH + 9, lbl, 1, 30, 30, 30);
    }

    // Labels
    drawText(canvas, 12, 14, "(FREQ)", 1, 20, 20, 20);
    drawText(canvas, plotX + 12, 14, title, 2, 25, 25, 25);
    drawText(canvas, plotX + plotW - 115, barY + barH + 24, "(INTENSITY)", 1, 20, 20, 20);

    return canvas;
}

inline bool saveHistogramDiagram(const std::string& path, const int hist[256], const std::string& title) {
    RGBCanvas canvas = renderHistogramCanvas(hist, title);
    return canvas.savePNG(path);
}

inline bool saveComparisonDiagram(const std::string& path,
                                  const GrayImage& input, const int inHist[256],
                                  const GrayImage& output, const int outHist[256]) {
    const int W = 1140;
    const int H = 760;
    RGBCanvas card(W, H, 255, 255, 255);

    // Outer table border and row/column dividers matching project spec layout
    const int colLabelW = 100;
    const int colImgW = 380;
    const int rowH = 380;

    card.drawRect(0, 0, W, H, 40, 40, 40);
    card.fillRect(0, rowH, W, 2, 40, 40, 40);
    card.fillRect(colLabelW, 0, 2, H, 40, 40, 40);
    card.fillRect(colLabelW + colImgW, 0, 2, H, 40, 40, 40);

    // Row 1: Input image + Input histogram
    drawText(card, 16, 24, "INPUT", 2, 20, 20, 20);
    card.blitGrayScaled(colLabelW + 16, 16, colImgW - 32, rowH - 32, input);
    RGBCanvas inHistCanvas = renderHistogramCanvas(inHist, "INPUT HISTOGRAM");
    card.blit(colLabelW + colImgW + 10, 10, inHistCanvas);

    // Row 2: Output image + Output histogram
    drawText(card, 12, rowH + 24, "OUTPUT", 2, 20, 20, 20);
    card.blitGrayScaled(colLabelW + 16, rowH + 16, colImgW - 32, rowH - 32, output);
    RGBCanvas outHistCanvas = renderHistogramCanvas(outHist, "OUTPUT HISTOGRAM");
    card.blit(colLabelW + colImgW + 10, rowH + 10, outHistCanvas);

    return card.savePNG(path);
}

#endif // HISTOGRAM_PLOT_H
