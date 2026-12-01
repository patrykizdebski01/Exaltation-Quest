#include <SFML/Graphics.hpp>
#include "game_parameters.hpp"
#include "game_system.hpp"
#include "menu.hpp"

//type aliases for easier access to the game system and parameters
using gs = GameSystem;
using par = Parameters;

///Apply the graphics settings from the menu to the game window
void applyGraphics(sf::RenderWindow& window)
{
    //array of the available resolutions
    const sf::VideoMode resolutions[] = {
        sf::VideoMode(1280, 720),
        sf::VideoMode(1600, 900),
        sf::VideoMode(1920, 1080)
    };
    //applies fullscreen or windowed mode based on the menu settings
    //asks the OS for the desktop resolution if fullscreen is enabled, otherwise uses the selected resolution from the menu
    if (Menu::fullscreen)
    {
        window.create(
            sf::VideoMode::getDesktopMode(),
            "Exaltation Quest",
            sf::Style::Fullscreen
        );
    }
    //applies the selected resolution from the menu if fullscreen is disabled
    else
    {
        window.create(
            resolutions[Menu::resolution],
            "Exaltation Quest",
            sf::Style::Default
        );
    }

    window.setVerticalSyncEnabled(true);
}
//The main function of the game
int main() {

    //game window
    sf::RenderWindow window(
        sf::VideoMode(par::game_width, par::game_height),
        "Exaltation Quest"
    );
    //enable vertical sync to prevent screen tearing
    window.setVerticalSyncEnabled(true);

    //initialize the game system and load saved scores
    gs::init();
    Menu::load_scores();
    sf::Clock clock;

    //main game loop
    while (window.isOpen()) {
        //calculate the time elapsed since the last frame
        float dt = clock.restart().asSeconds();

        //process events (keyboard, mouse, window close, etc.)
        sf::Event event;
        while (window.pollEvent(event)) {

            
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::KeyPressed) {

                //MAIN MENU
                if (Menu::state == GameState::Menu) {

                    if (event.key.code == sf::Keyboard::Num1) {
                        gs::init();
                        Menu::state = GameState::Playing;
                    }

                    else if (event.key.code == sf::Keyboard::Num2) {
                        Menu::state = GameState::Controls;
                    }

                    else if (event.key.code == sf::Keyboard::Num3) {
                        Menu::state = GameState::Graphics;
                    }

                    else if (event.key.code == sf::Keyboard::Num4) {
                        window.close();
                    }
                }

                //PAUSE MENU
                else if (Menu::state == GameState::Paused) {

                    if (event.key.code == sf::Keyboard::Escape) {
                        Menu::state = GameState::Playing;
                    }

                    else if (event.key.code == sf::Keyboard::R) {
                        gs::init();
                        Menu::state = GameState::Playing;
                    }

                    else if (event.key.code == sf::Keyboard::M) {
                        Menu::state = GameState::Menu;
                    }
                }

                //CONTROLS SCREEN
                else if (Menu::state == GameState::Controls) {

                    if (event.key.code == sf::Keyboard::Escape) {
                        Menu::state = GameState::Menu;
                    }
                }

                //GRAPHICS SCREEN
                else if (Menu::state == GameState::Graphics)
                {
                    if (event.key.code == sf::Keyboard::Num1)
                    {
                        Menu::resolution++;

                        if (Menu::resolution > 2)
                        {
                            Menu::resolution = 0;
                        }

                        applyGraphics(window);
                    }

                    else if (event.key.code == sf::Keyboard::Num2)
                    {
                        Menu::fullscreen = !Menu::fullscreen;

                        applyGraphics(window);
                    }

                    else if (event.key.code == sf::Keyboard::Escape)
                    {
                        Menu::state = GameState::Menu;
                    }
                }


                //GAME OVER SCREEN
                else if (Menu::state == GameState::GameOver ||
                    Menu::state == GameState::Victory) {

                    if (event.key.code == sf::Keyboard::R) {
                        gs::init();
                        Menu::state = GameState::Playing;
                    }

                    else if (event.key.code == sf::Keyboard::M) {
                        Menu::state = GameState::Menu;
                    }
                }

                
                else if (Menu::state == GameState::Playing) {

                    if (event.key.code == sf::Keyboard::Escape) {
                        Menu::state = GameState::Paused;
                    }
                }
            }
        }

        //Update the game while playing (not paused or in the menu)
        if (Menu::state == GameState::Playing) {
            gs::update(dt);
        }

        //Draw everything
        window.clear();
        //Draw the game if playing, otherwise draw the menu
        if (Menu::state == GameState::Playing) {
            gs::render(window);
        }
        else {
            Menu::draw(window);
        }

        window.display();
    }

    //Clean up
    gs::clean();

    return 0;
}
