#pragma once
#include <SFML/Graphics.hpp>

// An enum for every picture on the items spritesheet (the items)
enum class Icon { boots, book, sword, orb, watch, axe };

//An enum for every picture on the entities spritesheet (the characters)
enum class Entity { skeleton, knight, red_skeleton };

// A class that handles loading and drawing sprites from the items and entities spritesheets
struct Sprites{
  static sf::Texture texture;
  static sf::Texture entities_texture;
  static bool loaded;
  static bool entities_loaded;
  static void init();
  //Draws the icon from the items spritesheet, centred on the given point, scaled to the given size, and rotated by the given angle
  static void draw(sf::RenderWindow &window, const Icon &icon, sf::Vector2f centre, float size, float angle = 0.f);
  //Draws the entity from the entities spritesheet, centred on the given point, scaled to the given size, and flipped if facing left
  static void draw_entity(sf::RenderWindow &window, const Entity &entity, sf::Vector2f centre, float size, bool facing_left = false);
protected:
  //Draws square number "index" (counting left to right, then top to bottom) of any spritesheet
  static void draw_cell(sf::RenderWindow &window, const sf::Texture &sheet, int index,
                        sf::Vector2f centre, float size, float angle, bool flipped);
};