#include <SFML/Graphics.hpp>
#include <iostream>
#include "Cells.h"
#include "Game.h"

using namespace std;

const int TILE = 30;
const int PANEL = 70;

bool loadTile(sf::Texture& texture, sf::Color fill, sf::Color border) {
    sf::Image image;
    image.create(TILE, TILE, border);

    for (unsigned int y = 2; y < TILE-1; ++y) {
        for (unsigned int x = 2; x < TILE-1; ++x) {
            image.setPixel(x, y, fill);
        }
    }
    return texture.loadFromImage(image);
}

int ChooseLevel(const sf::Font& font) {
    sf::RenderWindow lobby (sf::VideoMode(340, 255)
        , "Lobby", sf::Style::Titlebar | sf::Style::Close);

    const char* names[] = {
        "Easy            8x8       10 mines",
        "Medium     16x16     40 mines",
        "Hard          30x16     99 mines"};

    sf::RectangleShape buttons[3];
    sf::Text labels[3];
    sf::Text title("Choose difficulty", font, 20);
    title.setPosition(90.f, 15.f);

    for (int i = 0; i < 3; ++i) {
        float y = 60.f +i * 60.f;

        buttons[i].setSize(sf::Vector2f(292.f, 45.f));
        buttons[i].setPosition(24.f, y);
        buttons[i].setFillColor(sf::Color(164, 101, 207));

        labels[i].setFont(font);
        labels[i].setCharacterSize(18);
        labels[i].setString(names[i]);
        labels[i].setPosition(36.f, y+10.f);
    }

    while (lobby.isOpen()) {
        sf::Event event;
        while (lobby.pollEvent(event)) {
            if (event.type == sf::Event::Closed 
                || (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)) {
                return -1;
            }
            if (event.type == sf::Event::MouseButtonPressed 
                & event.mouseButton.button == sf::Mouse::Left) {
                    float x = static_cast<float>(event.mouseButton.x);
                    float y = static_cast<float>(event.mouseButton.y);

                    for (int i = 0; i < 3; ++i) {
                        if (buttons[i].getGlobalBounds().contains(x, y)) {
                            return i;
                        }
                    }
            }

        }
        lobby.clear(sf::Color(120, 85, 171));
        lobby.draw(title);
        for (int i = 0; i < 3; ++i) {
            lobby.draw(buttons[i]);
            lobby.draw(labels[i]);
        }

        lobby.display();
    }
    return -1;
}

int main() {
    const Level levels[] = {{8, 8,10}, 
                            {16, 16, 40}, 
                            {30, 16, 99} };

    sf::Font font;
    const string fontPath = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
    if (!font.loadFromFile(fontPath)) {
        cerr << "Could not load font: " << fontPath << '\n';
        return 1;
    }
    int choice = ChooseLevel(font);

    Game game(levels[choice]);

    sf::RenderWindow window(sf::VideoMode(game.level.cols*TILE, PANEL+game.level.rows*TILE)
        , "Sapper" , sf::Style::Titlebar | sf::Style::Close);

    sf::Texture closedT, openT, mineT;
    loadTile(closedT, sf::Color(164, 101, 207), sf::Color(87, 73, 97));
    loadTile(openT, sf::Color(203, 175, 227), sf::Color(87, 73, 97));
    loadTile(mineT, sf::Color(103, 69, 163), sf::Color::Red);

    sf::Text status("", font, 15);
    status.setPosition(8.f, 5.f);
    sf::Text mark("", font, 20);
    mark.setStyle(sf::Text::Bold);

        while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed || 
                (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)) {
                window.close();
            }
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::R) {
                game.restart();
            }
            if (event.type == sf::Event::MouseButtonPressed) {
                int px = event.mouseButton.x;
                int py = event.mouseButton.y - PANEL;

                if (px >= 0 && px < game.level.cols*TILE 
                    && py >= 0 && py < game.level.rows*TILE) {
                        int index = (py/TILE) * game.level.cols + px/TILE;
                        if (event.mouseButton.button == sf::Mouse::Left) {
                            game.open(index);
                        } else if (event.mouseButton.button == sf::Mouse::Right) {
                            game.toggleFlag(index);
                        }
                    }
            }
        }
        if (game.status() == Result::Playing) {
            status.setString("Left-click to open\nRight-click to flagged\nClick \"R\" to restart");
        } else {
            string title = game.status() == Result::Win ? "You win!" : "You lose!";
            status.setString(title + "\nMines found: " + to_string(game.foundMines()) 
                + "/" + to_string(game.level.mines) + "\nPress \"R\" to restart");
        }
        window.clear(sf::Color(120, 85, 171));
        window.draw(status);
        for (int i = 0; i < game.size(); ++i) {
            const Cells& cell = game.cell(i);
            float x = static_cast<float>((i%game.level.cols)*TILE);
            float y = static_cast<float>(PANEL+(i/game.level.cols)*TILE);

            bool showMine = cell.isMine() && (cell.isOpen() || game.status() == Result::Loss);
            const sf::Texture* texture = &closedT;
            if (showMine){
                texture = &mineT;
            } else if (cell.isOpen()) {
                texture = &openT;
            }
            sf::Sprite cage(*texture);
            cage.setPosition(x,y);
            window.draw(cage);

            char symbol = showMine && !cell.flagged ? '*' : cell.symbol();
            if (symbol != ' ') {
                mark.setString(string(1, symbol));
                mark.setFillColor(symbol == 'F' ? sf::Color::Black : sf::Color(35, 44, 55));
                sf::FloatRect bounds = mark.getLocalBounds();
                mark.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
                mark.setPosition(x + TILE / 2.f, y + TILE / 2.f);
                window.draw(mark);
            }
        }
        window.display();
    }
}

/** 
g++ Sapper.cpp -o Sapper -lsfml-graphics -lsfml-window -lsfml-system
./Sapper 


*/