#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <optional>
#include <random>
#include <string>
#include <vector>
using namespace std;
using C = sf::Color;
inline sf::RenderWindow win;
inline sf::Font font;
inline sf::Vector2f mouse;
inline bool click, rclick, held;
inline int key;
inline mt19937 rng{random_device{}()};
inline int roll(int a, int b) { return uniform_int_distribution<int>(a, b)(rng); }

// ---------- sound: tones built in memory (Windows), silent elsewhere ----------
#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall PlaySoundA(const char*, void*, unsigned long);
#endif
inline bool soundOn = true;
inline void sfx(int kind) {  // 0 click, 1 good, 2 bad
    static vector<char> wav[3];
    if (wav[0].empty()) {
        const vector<float> notes[3] = {{600}, {523, 659, 784, 1047}, {300, 220, 150}};
        for (int k = 0; k < 3; k++) {
            auto& w = wav[k];
            auto put = [&](unsigned v, int n) { while (n--) { w.push_back(char(v & 255)); v >>= 8; } };
            auto tag = [&](const char* t) { w.insert(w.end(), t, t + 4); };
            const int len = k ? 4400 : 2000;
            unsigned size = unsigned(notes[k].size()) * len * 2;
            tag("RIFF"); put(36 + size, 4); tag("WAVE"); tag("fmt "); put(16, 4); put(1, 2); put(1, 2);
            put(44100, 4); put(88200, 4); put(2, 2); put(16, 2); tag("data"); put(size, 4);
            for (float f : notes[k])
                for (int i = 0; i < len; i++)
                    put(unsigned(short(8000 * (1.f - float(i) / len) * sin(6.2832f * f * i / 44100))), 2);
        }
    }
#ifdef _WIN32
    if (soundOn) PlaySoundA(wav[kind].data(), nullptr, 1 | 2 | 4);
#endif
}
// ---------- window, full screen ----------
inline unsigned W, H;
inline bool full = false, esc = false;
inline string caption;
inline void openWindow() {
    sf::ContextSettings s; s.antiAliasingLevel = 8;
    if (full) win.create(sf::VideoMode::getDesktopMode(), caption, sf::State::Fullscreen, s);
    else win.create(sf::VideoMode({W, H}), caption, sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed, s);
    win.setFramerateLimit(60);
    float ratio = float(win.getSize().x) / win.getSize().y / (float(W) / H);
    float w = ratio > 1 ? 1 / ratio : 1, h = ratio < 1 ? ratio : 1;  // letterbox
    sf::View v(sf::FloatRect({0, 0}, {float(W), float(H)}));
    v.setViewport(sf::FloatRect({(1 - w) / 2, (1 - h) / 2}, {w, h}));
    win.setView(v);
}
inline void toggleFull() { full = !full; openWindow(); }
inline bool start(const char* title, unsigned w, unsigned h, const string& face) {
    W = w; H = h; caption = title; openWindow();
    return font.openFromFile("C:/Windows/Fonts/" + face) ||
           font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
}
inline bool frame(C bg) {
    click = rclick = esc = false; key = 0;
    while (const auto e = win.pollEvent()) {
        if (e->is<sf::Event::Closed>()) win.close();
        if (auto* m = e->getIf<sf::Event::MouseButtonPressed>()) (m->button == sf::Mouse::Button::Left ? click : rclick) = true;
        if (auto* k = e->getIf<sf::Event::KeyPressed>()) {
            if (k->code == sf::Keyboard::Key::F11) toggleFull();
            if (k->code == sf::Keyboard::Key::Escape) esc = true;
        }
        if (auto* t = e->getIf<sf::Event::TextEntered>()) if (t->unicode < 128) key = tolower(int(t->unicode));
    }
    mouse = win.mapPixelToCoords(sf::Mouse::getPosition(win));
    held = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    win.clear(C::Black);
    sf::RectangleShape back({float(W), float(H)}); back.setFillColor(bg); win.draw(back);
    return win.isOpen();
}
inline void rect(float x, float y, float w, float h, C c) {
    sf::RectangleShape r({w, h}); r.setPosition({x, y}); r.setFillColor(c); win.draw(r);
}
inline void dot(float x, float y, float r, C c, int sides = 40) {
    sf::CircleShape s(r, sides); s.setOrigin({r, r}); s.setPosition({x, y}); s.setFillColor(c); win.draw(s);
}
inline void line(float x1, float y1, float x2, float y2, float t, C c) {
    float dx = x2 - x1, dy = y2 - y1;
    sf::RectangleShape r({hypot(dx, dy), t}); r.setOrigin({0, t / 2}); r.setPosition({x1, y1});
    r.setRotation(sf::radians(atan2(dy, dx))); r.setFillColor(c); win.draw(r);
    dot(x1, y1, t / 2, c); dot(x2, y2, t / 2, c);
}
inline void text(const string& s, float x, float y, unsigned size, C c) {
    sf::Text t(font, s, size);
    auto b = t.getLocalBounds();
    t.setOrigin({floor(b.position.x + b.size.x / 2), floor(b.position.y + b.size.y / 2)});
    t.setPosition({x, y}); t.setFillColor(c); win.draw(t);
}
inline bool over(float x, float y, float w, float h) { return sf::FloatRect({x, y}, {w, h}).contains(mouse); }
inline bool button(const string& s, float x, float y, float w, float h, C fill, C ink) {
    bool o = over(x, y, w, h);
    rect(x, y - (o ? 3 : 0), w, h, fill);
    text(s, x + w / 2, y + h / 2 - (o ? 3 : 0), 20, ink);
    if (o && click) sfx(0);
    return o && click;
}

// ---------- menu, How to Play, Controls, About ----------
struct Info {
    string title, tag; vector<string> how, controls;
    C bg, ink, accent; int style; float mx, my;  // mx,my: in-game Menu button
};
inline int page = 0;  // -1 playing, 0 menu, 1 how to play, 2 controls, 3 about
inline bool shell(const Info& in) {
    if (page == -1) {
        if (esc || button("Menu", in.mx, in.my, 90, 32, in.accent, in.bg)) { page = 0; click = false; return false; }
        return true;
    }
    static sf::Clock t; float now = t.getElapsedTime().asSeconds();
    rect(0, 0, float(W), float(H), in.bg);
    C soft(in.accent.r, in.accent.g, in.accent.b, 40);
    for (int i = 0; i < 40; i++) {  // a different moving backdrop for each game
        float x = float((i * 211) % W), y = fmod(i * 137 + now * (10 + i % 4 * 6), float(H));
        if (in.style == 0) { float r = fmod(now * 60 + i * 90, 900.f); if (i < 6) { dot(W / 2.f, H / 2.f, r, C(in.accent.r, in.accent.g, in.accent.b, 8)); } dot(x, y, 2, soft); }
        else if (in.style == 1) { line(x, y, x + 50, y, 3, soft); line(x + 50, y, x + 50, y + 30, 3, soft); dot(x + 50, y + 30, 5, soft); }
        else if (in.style == 2) { if (i % 2) { line(x - 12, y - 12, x + 12, y + 12, 4, soft); line(x + 12, y - 12, x - 12, y + 12, 4, soft); } else { dot(x, y, 15, soft); dot(x, y, 10, in.bg); } }
        else if (in.style == 3) { rect(x, y, 34, 34, soft); text(string(1, char('A' + i % 26)), x + 17, y + 17, 20, soft); }
        else if (in.style == 4) rect(x, y, 26 + i % 3 * 14.f, 26 + i % 3 * 14.f, C(60 + i * 37 % 190, 90 + i * 53 % 150, 120 + i * 29 % 130, 45));
        else dot(x + 20 * sin(now + i), y, 6 + i % 4 * 5.f, soft);
    }
    float bx = in.style % 3 == 0 ? W / 2.f - 130 : in.style % 3 == 1 ? 60.f : W - 320.f;
    text(in.title, W / 2.f, H * .13f, 56, in.ink);
    text(in.tag, W / 2.f, H * .22f, 22, in.accent);
    if (esc) page = 0;
    if (page == 0) {
        const char* names[] = {"Play", "How to Play", "Controls", "About", "Full Screen", "Quit"};
        for (int i = 0; i < 6; i++)
            if (button(names[i], bx, H * .30f + i * 64, 260, 48, i ? in.ink : in.accent, in.bg)) {
                if (i == 0) page = -1; else if (i < 4) page = i; else if (i == 4) toggleFull(); else win.close();
                click = false;
            }
    } else {
        const char* heads[] = {"How to Play", "Controls", "About"};
        rect(60, H * .29f, W - 120.f, H * .54f, C(in.bg.r, in.bg.g, in.bg.b, 235));
        rect(60, H * .29f, W - 120.f, 5, in.accent);
        text(heads[page - 1], W / 2.f, H * .34f, 34, in.accent);
        vector<string> lines = page == 1 ? in.how : page == 2 ? in.controls
            : vector<string>{in.title, "A C++ and SFML 3 game", "Developed by Syeda Irha Kazmi", "Menu, sound effects and full screen"};
        for (size_t i = 0; i < lines.size(); i++) text(lines[i], W / 2.f, H * .42f + i * 42, 21, in.ink);
        if (page == 2 && button(soundOn ? "Sound: ON" : "Sound: OFF", W / 2.f - 100, H * .73f, 200, 44, in.ink, in.bg)) soundOn = !soundOn;
        if (button("Back", W / 2.f - 100, H * .87f, 200, 48, in.accent, in.bg)) { page = 0; click = false; }
    }
    return false;
}
