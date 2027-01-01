#pragma once

#include <SFML/System/Vector2.hpp>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gfx {
using Point = sf::Vector2f;
using Uint8 = std::uint8_t;

struct Color {
    Uint8 r, g, b, a;
    constexpr Color(Uint8 r = 0, Uint8 g = 0, Uint8 b = 0, Uint8 a = 255)
        : r(r), g(g), b(b), a(a) {}
    static const Color White;
};
inline constexpr Color Color::White{255,255,255};

struct Vertex {
    Point position;
    Color color;
    Vertex(Point p = {}, Color c = Color::White) : position(p), color(c) {}
};

enum PrimitiveType { Quads = 4, Lines = 2, Triangles = 3 };

// Each mesh owns a cached canvas. The map builder writes through operator[].
class VertexArray {
    friend class RenderTarget;
    PrimitiveType type;
    std::vector<Vertex> vertices;
    mutable bool dirty = true;
public:
    VertexArray(PrimitiveType type, std::size_t count) : type(type), vertices(count) {}
    VertexArray(const VertexArray&) = delete;
    VertexArray& operator=(const VertexArray&) = delete;
    ~VertexArray();
    Vertex& operator[](std::size_t i) { dirty = true; return vertices[i]; }
};

struct RenderStates {
    struct Transform {
        Point offset;
        void translate(Point delta) { offset += delta; }
    } transform;
};

struct Rect { int left, top, width, height; };

class Texture {
    friend class Sprite;
    friend class RenderTarget;
    std::string path;
    Rect region{};
public:
    // Apply the shared red-channel tint table to a decoded terrain image.
    void brightenSnow(const Uint8* lift);
    // Whole images must match exactly. A subregion must fit inside the image.
    bool load(const std::string& path, int width, int height);
    bool load(const std::string& path, int width, int height, int x, int y);
};

class Sprite {
    friend class RenderTarget;
    const Texture* texture = nullptr;
    Rect frame{};
    Point position, origin, scale{1,1};
public:
    Sprite() = default;
    explicit Sprite(const Texture& image) { setTexture(image); }
    Sprite(const Texture& image, Rect rect) : texture(&image), frame(rect) {}
    void setTexture(const Texture& image, bool reset = false) {
        if (!texture || reset) frame = {0,0,image.region.width,image.region.height};
        texture = &image;
    }
    void setTextureRect(Rect rect) { frame = rect; }
    void setOrigin(float x, float y) { origin = {x,y}; }
    void setScale(float x, float y) { scale = {x,y}; }
    void setPosition(Point p) { position = p; }
    void setPosition(float x, float y) { position = {x,y}; }
};

class View {
    Point center, size;
public:
    void reset(Rect rect) {
        size = {float(rect.width),float(rect.height)};
        center = Point(float(rect.left),float(rect.top)) + size / 2.f;
    }
    void setCenter(float x, float y) { center = {x,y}; }
    Point getCenter() const { return center; }
    Point getSize() const { return size; }
};

// Immediate drawing on Module.canvas in logical pixels, with bottom-aligned views.
class RenderTarget {
public:
    void clear(Color color);
    void setView(const View& view);
    void draw(const Sprite& sprite);
    void draw(const Vertex* vertices, std::size_t count, PrimitiveType type);
    void draw(const VertexArray& mesh, const RenderStates& states);
    void label(const std::string& value, float x, float y, unsigned size, Color color, bool middle);
};
} // namespace gfx
