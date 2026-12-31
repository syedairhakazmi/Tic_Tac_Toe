// Chalk Tac Toe: chalkboard theme, two players or vs computer
#include "common.h"
int main() {
    if (!start("Chalk Tac Toe", 900, 700, "segoepr.ttf")) return 1;
    int b[9] = {}, turn = 1, won = 0, wins[3] = {}, a = -1, z = -1; bool cpu = true;
    float age[9] = {}; sf::Clock dt, wait;
    const int L[8][3] = {{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
    const C chalk(235, 240, 230), yellow(255, 224, 130), blue(150, 205, 255);
    auto reset = [&]() { for (int& v : b) v = 0; turn = 1; won = 0; a = z = -1; };
    auto pos = [](int i) { return sf::Vector2f(160.f + i % 3 * 150, 190.f + i / 3 * 150); };
    auto play = [&](int i) {
        b[i] = turn; age[i] = 0; sfx(0);
        for (auto& l : L) if (b[l[0]] == turn && b[l[1]] == turn && b[l[2]] == turn) { won = turn; a = l[0]; z = l[2]; wins[turn]++; sfx(1); }
        if (!won && !count(b, b + 9, 0)) { won = 3; wins[0]++; sfx(2); }
        turn = 3 - turn; wait.restart();
    };
    const Info info{"Tic Tac Toe", "Three in a row wins", {"Take turns placing X and O","Line up three marks to win","Play a friend or the computer"}, {"Left click: place a mark","Esc: menu","F11: full screen"}, C(38,70,58), C(235,240,230), C(255,224,130), 2, 770, 40};
    while (frame(C(38, 70, 58))) {
        if (!shell(info)) { win.display(); continue; }
        float d = dt.restart().asSeconds();
        rect(0, 0, 900, 18, C(139, 94, 52)); rect(0, 682, 900, 18, C(139, 94, 52)); rect(0, 0, 18, 700, C(139, 94, 52)); rect(882, 0, 18, 700, C(139, 94, 52));
        text("Tic Tac Toe", 310, 65, 46, chalk);
        for (int i = 1; i < 3; i++) { line(85 + i * 150.f, 120, 88 + i * 150.f, 560, 6, chalk); line(90, 115 + i * 150.f, 530, 118 + i * 150.f, 6, chalk); }
        for (int i = 0; i < 9; i++) {
            auto p = pos(i);
            bool o = over(p.x - 70, p.y - 70, 140, 140) && !b[i] && !won && !(cpu && turn == 2);
            if (o) dot(p.x, p.y, 55, C(255, 255, 255, 25));
            if (o && click) play(i);
            age[i] += d; float t = min(1.f, age[i] * 3);
            if (b[i] == 1) {
                float u = min(1.f, t * 2), v = max(0.f, t * 2 - 1);
                line(p.x - 45, p.y - 45, p.x - 45 + 90 * u, p.y - 45 + 90 * u, 10, yellow);
                if (v > 0) line(p.x + 45, p.y - 45, p.x + 45 - 90 * v, p.y - 45 + 90 * v, 10, yellow);
            }
            if (b[i] == 2) for (int k = 0; k < int(40 * t); k++) {
                float q = k * 6.2832f / 40, r = (k + 1) * 6.2832f / 40;
                line(p.x + 48 * cos(q), p.y + 48 * sin(q), p.x + 48 * cos(r), p.y + 48 * sin(r), 10, blue);
            }
        }
        if (a >= 0) line(pos(a).x, pos(a).y, pos(z).x, pos(z).y, 12, C(255, 130, 130));
        if (cpu && turn == 2 && !won && wait.getElapsedTime().asSeconds() > .6f) {
            vector<int> free; for (int i = 0; i < 9; i++) if (!b[i]) free.push_back(i);
            int move = b[4] ? free[roll(0, int(free.size()) - 1)] : 4;
            for (int who : {1, 2}) for (auto& l : L)  // block first, winning overrides
                for (int k = 0; k < 3; k++) if (!b[l[k]] && b[l[(k + 1) % 3]] == who && b[l[(k + 2) % 3]] == who) move = l[k];
            play(move);
        }
        text(won == 3 ? "A draw!" : won ? (won == 1 ? "X wins!" : "O wins!") : turn == 1 ? "X to move" : "O to move", 310, 620, 34, chalk);
        text("Scoreboard", 720, 140, 30, chalk);
        text("X:  " + to_string(wins[1]), 720, 200, 30, yellow); text("O:  " + to_string(wins[2]), 720, 250, 30, blue); text("Draws:  " + to_string(wins[0]), 720, 300, 26, chalk);
        if (button("New round", 620, 420, 200, 55, chalk, C(38, 70, 58))) reset();
        if (button(cpu ? "vs Computer" : "2 Players", 620, 500, 200, 55, yellow, C(38, 70, 58))) { cpu = !cpu; reset(); wins[0] = wins[1] = wins[2] = 0; }
        win.display();
    }
}
