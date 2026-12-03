#include <iostream>
#include "sprites.hpp"
#include "game_parameters.hpp"

// Type alias for easier access to the game parameters
using param = Parameters;

// Static member variables of the Sprites class are defined here
sf::Texture Sprites::texture;
sf::Texture Sprites::entities_texture;
bool Sprites::loaded = false;
bool Sprites::entities_loaded = false;

// Initializes the spritesheets by loading them from files
void Sprites::init() {
  loaded = texture.loadFromFile("resources/images/items.png");
  if (!loaded) {
    std::cerr << "Failed to load resources/images/items.png!" << std::endl;    // error message if the items spritesheet fails to load
  }
  entities_loaded = entities_texture.loadFromFile("resources/images/entities.png");
  if (!entities_loaded) {
    std::cerr << "Failed to load resources/images/entities.png!" << std::endl; // error message if the entities spritesheet fails to load
  }
}
// Draws the icon from the items spritesheet, centred on the given point, scaled to the given size, and rotated by the given angle
void Sprites::draw(sf::RenderWindow &window, const Icon &icon, sf::Vector2f centre, float size, float angle) {
  if (!loaded)
    return;
  draw_cell(window, texture, static_cast<int>(icon), centre, size, angle, false); 
}
// Draws the entity from the entities spritesheet, centred on the given point, scaled to the given size, and flipped if facing left
void Sprites::draw_entity(sf::RenderWindow &window, const Entity &entity, sf::Vector2f centre, float size, bool facing_left) {
  if (!entities_loaded)
    return;
  draw_cell(window, entities_texture, static_cast<int>(entity), centre, size, 0.f, !facing_left);
}
// Draws square number "index" (counting left to right, then top to bottom) of any spritesheet
void Sprites::draw_cell(sf::RenderWindow &window, const sf::Texture &sheet, int index,
                        sf::Vector2f centre, float size, float angle, bool flipped) {
  const int cell = static_cast<int>(param::sprite_size); // The size of one square in the spritesheet
  const int column = index % param::sprites_per_row;     // The column of the square in the spritesheet (counting left to right)
  const int row = index / param::sprites_per_row;        // The row of the square in the spritesheet (counting top to bottom)

  sf::Sprite sprite(sheet, sf::IntRect(column * cell, row * cell, cell, cell)); // Create a sprite from the spritesheet, using the rectangle that corresponds to the square we want to draw
  sprite.setOrigin(param::sprite_size / 2.f, param::sprite_size / 2.f);         // Set the origin of the sprite to its centre, so that it will be drawn centred on the given point
  float scale = size / param::sprite_size;                                      // Calculate the scale factor to make the sprite the desired size
  sprite.setScale(flipped ? -scale : scale, scale);                             // Set the scale of the sprite, flipping it horizontally if necessary
  sprite.setPosition(centre);                                                   // Set the position of the sprite to the given point
  sprite.setRotation(angle);                                                    // Set the rotation of the sprite to the given angle
  window.draw(sprite);                                                          // Draw the sprite to the window
}