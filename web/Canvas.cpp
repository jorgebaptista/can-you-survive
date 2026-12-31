#include "Canvas.h"
#include <emscripten.h>

// Canvas reads vertices directly from wasm memory during the synchronous draw.
static_assert(sizeof(gfx::Vertex) == 12 && offsetof(gfx::Vertex, color) == 8);

EM_JS(int, gfxCheckImage, (const char* path, int w, int h, int x, int y, int whole), {
    const image = Module.images[UTF8ToString(path)];
    if (!image || image.complete === false || w <= 0 || h <= 0) return 0;
    const width = image.naturalWidth ?? image.width;
    const height = image.naturalHeight ?? image.height;
    return whole ? width === w && height === h
                 : x >= 0 && y >= 0 && x + w <= width && y + h <= height;
});

EM_JS(void, gfxBrightenSnow, (const char* path, const unsigned char* lift), {
    const key = UTF8ToString(path), image = Module.images[key];
    const tile = document.createElement("canvas");
    tile.width = image.naturalWidth;
    tile.height = image.naturalHeight;
    const ctx = tile.getContext("2d");
    ctx.drawImage(image, 0, 0);
    let pixels;
    try {
        pixels = ctx.getImageData(0, 0, tile.width, tile.height);
    } catch (error) {
        if (error.name !== "SecurityError") throw error;
        console.warn("Canvas readback unavailable. Using original colors for " + key);
        return;
    }
    const rgba = pixels.data;
    for (let i = 0; i < rgba.length; i += 4) {
        const amount = HEAPU8[lift + rgba[i]];
        for (let j = i; j < i + 3; ++j)
            rgba[j] += Math.floor((255 - rgba[j]) * amount / 255);
    }
    ctx.putImageData(pixels, 0, 0);
    Module.images[key] = tile;
});

EM_JS(void, gfxClear, (const void* color), {
    if (!Module.gfx2d) {
        Module.gfx2d = Module.canvas.getContext("2d");
        Module.gfxColor = p => "rgba(" + HEAPU8[p] + "," + HEAPU8[p+1] + "," +
            HEAPU8[p+2] + "," + HEAPU8[p+3]/255 + ")";
        Module.gfxMaps = new Map();
    }
    const ctx = Module.gfx2d;
    ctx.restore();
    ctx.imageSmoothingEnabled = false;
    ctx.clearRect(0, 0, ctx.canvas.width, ctx.canvas.height);
    ctx.fillStyle = Module.gfxColor(color);
    ctx.fillRect(0, 0, ctx.canvas.width, ctx.canvas.height);
});

EM_JS(void, gfxView, (float left, float top, float width, float height), {
    const ctx = Module.gfx2d;
    // Replace the previous clip before translating world coordinates.
    ctx.restore();
    ctx.save();
    const y = ctx.canvas.height - height;
    ctx.beginPath();
    ctx.rect(0, y, width, height);
    ctx.clip();
    // Separate drawImage calls can expose the dark background along fractional
    // tile edges. Snap the whole view once, keeping the simulation continuous.
    ctx.translate(-Math.round(left), y - Math.round(top));
});

EM_JS(void, gfxSprite, (const char* path, int sx, int sy, int sw, int sh,
                        float x, float y, float w, float h), {
    Module.gfx2d.drawImage(Module.images[UTF8ToString(path)], sx, sy, sw, sh, x, y, w, h);
});

EM_JS(void, gfxVertices, (const void* data, int count, int step, const void* key,
                          int dirty, float dx, float dy), {
    const screen = Module.gfx2d;
    let ctx = screen;
    if (key) {
        let map = Module.gfxMaps.get(key);
        if (map && !dirty) {
            screen.drawImage(map, dx, dy);
            return;
        }
        // mapArt emits a zero-based grid in row order, ending at bottom right.
        if (!map) {
            map = document.createElement("canvas");
            Module.gfxMaps.set(key, map);
        }
        const corner = (data >> 2) + (count - 2) * 3;
        map.width = HEAPF32[corner];
        map.height = HEAPF32[corner+1];
        ctx = map.getContext("2d");
    }
    for (let i = 0; i + step <= count; i += step) {
        const p = (data >> 2) + i * 3;
        const x = HEAPF32[p], y = HEAPF32[p+1];
        const u = HEAPF32[p+3], v = HEAPF32[p+4];
        const color = Module.gfxColor(p * 4 + 8);
        if (step === 2) {
            const gradient = ctx.createLinearGradient(x, y, u, v);
            gradient.addColorStop(0, color);
            gradient.addColorStop(1, Module.gfxColor(p * 4 + 20));
            ctx.strokeStyle = gradient;
            ctx.beginPath();
            ctx.moveTo(x, y);
            ctx.lineTo(u, v);
            ctx.stroke();
        } else {
            const right = HEAPF32[p+6], bottom = HEAPF32[p+7];
            ctx.fillStyle = color;
            if (step === 4) {
                ctx.fillRect(x, y, right - x, bottom - y);
            } else {
                ctx.beginPath();
                ctx.moveTo(x, y);
                ctx.lineTo(u, v);
                ctx.lineTo(right, bottom);
                ctx.closePath();
                ctx.fill();
            }
        }
    }
    if (key) screen.drawImage(ctx.canvas, dx, dy);
});

EM_JS(void, gfxReleaseMap, (const void* key), {
    if (Module.gfxMaps) Module.gfxMaps.delete(key);
});

EM_JS(void, gfxLabel, (const char* value, float x, float y, unsigned size,
                       const void* color, int middle), {
    const ctx = Module.gfx2d;
    ctx.font = size + "px Komika";
    ctx.textAlign = "left";
    ctx.textBaseline = "alphabetic";
    ctx.fillStyle = Module.gfxColor(color);
    const lines = UTF8ToString(value).split(String.fromCharCode(10));
    let left = Infinity, top = Infinity, right = -Infinity, bottom = -Infinity;
    // KOMIKAP_.ttf hhea ascent, descent and line gap in units per em.
    // Canvas font bounds can omit the line gap used by SFML/FreeType.
    const spacing = Math.round(size * (1123 + 208 + 30) / 1000);
    for (let i = 0; i < lines.length; ++i) {
        if (!lines[i]) continue;
        const m = ctx.measureText(lines[i]);
        left = Math.min(left, -m.actualBoundingBoxLeft);
        right = Math.max(right, m.actualBoundingBoxRight);
        top = Math.min(top, i * spacing - m.actualBoundingBoxAscent);
        bottom = Math.max(bottom, i * spacing + m.actualBoundingBoxDescent);
    }
    // SFML applies one origin to the whole block. Blank lines still advance.
    if (left === Infinity) return;
    x -= middle ? (left + right) / 2 : left;
    y -= (top + bottom) / 2;
    lines.forEach((line, i) => ctx.fillText(line, x, y + i * spacing));
});

namespace gfx {
void Texture::brightenSnow(const Uint8* lift) { gfxBrightenSnow(path.c_str(), lift); }

bool Texture::load(const std::string& name, int width, int height)
{
    if (!gfxCheckImage(name.c_str(), width, height, 0, 0, true)) return false;
    path = name;
    region = {0,0,width,height};
    return true;
}

bool Texture::load(const std::string& name, int width, int height, int x, int y)
{
    if (!gfxCheckImage(name.c_str(), width, height, x, y, false)) return false;
    path = name;
    region = {x,y,width,height};
    return true;
}

VertexArray::~VertexArray() { gfxReleaseMap(this); }

void RenderTarget::clear(Color color) { gfxClear(&color); }

void RenderTarget::setView(const View& view)
{
    const Point size = view.getSize();
    const Point top = view.getCenter() - size / 2.f;
    gfxView(top.x, top.y, size.x, size.y);
}

void RenderTarget::draw(const Sprite& s)
{
    if (!s.texture || s.texture->path.empty()) return;
    const auto& image = *s.texture;
    const Rect frame = s.frame;
    gfxSprite(image.path.c_str(), image.region.left + frame.left, image.region.top + frame.top,
              frame.width, frame.height, s.position.x - s.origin.x * s.scale.x,
              s.position.y - s.origin.y * s.scale.y, frame.width * s.scale.x, frame.height * s.scale.y);
}

void RenderTarget::draw(const Vertex* vertices, std::size_t count, PrimitiveType type)
{
    gfxVertices(vertices, count, type, nullptr, false, 0, 0);
}

void RenderTarget::draw(const VertexArray& mesh, const RenderStates& states)
{
    if (mesh.type != Quads || mesh.vertices.empty()) return;
    const Point offset = states.transform.offset;
    gfxVertices(mesh.vertices.data(), mesh.vertices.size(), mesh.type, &mesh,
                mesh.dirty, offset.x, offset.y);
    mesh.dirty = false;
}

void RenderTarget::label(const std::string& value, float x, float y, unsigned size,
                         Color color, bool middle)
{
    gfxLabel(value.c_str(), x, y, size, &color, middle);
}
} // namespace gfx
