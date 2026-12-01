#include <cmath>
#include "player.hpp"
#include "game_parameters.hpp"

// Type alias for easier access to the game parameters
using param = Parameters;

// The Player class represents the player character in the game. 
// It inherits from sf::CircleShape, so it can be drawn as a circle in the world. 
// The player has attributes such as health, level, experience points, gold, kills, score, and multipliers for damage, cooldown, and speed. 
// The player can move using the W A S D keys and is kept inside the map boundaries. 
// The player can gain experience points and level up, which increases the experience required for the next level.

// The Player class constructor initializes the player's attributes and sets the origin of the circle shape to the center, so the position represents the center of the player.
Player::Player() : sf::CircleShape(param::player_radius) {
  // Origin in the middle, so the position is the centre of the dot
  setOrigin(param::player_radius, param::player_radius);

  // Initialize the player's attributes
  max_health = param::player_health;
  health = max_health;
  level = 1;
  xp = 0.f;
  xp_to_next = param::xp_first_level;
  gold = 0;
  kills = 0;
  score = 0;
  facing_left = false; // The player starts facing right
  damage_multiplier = 1.f;
  cooldown_multiplier = 1.f;
  speed_multiplier = 1.f;
}
// The gain_xp function adds experience points to the player.
void Player::gain_xp(const float &amount) {
  xp += amount;
}
// The level_up function takes the experience points required for the current level and makes the next level harder by multiplying it by the growth factor.
void Player::level_up() {
  xp -= xp_to_next;
  level++;
  xp_to_next *= param::xp_growth;
}
// The update function moves the player based on the W A S D keys and keeps the player inside the map boundaries.
void Player::update(const float &dt) {
  sf::Vector2f direction(0.f, 0.f);
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
    direction.y -= 1.f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
    direction.y += 1.f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
    direction.x -= 1.f;
  if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
    direction.x += 1.f;
  //Face the way the player is moving (and keep facing that way when they stop)
  if (direction.x < 0.f)
    facing_left = true;
  else if (direction.x > 0.f)
    facing_left = false;
  //Normalise, so moving diagonally is not faster
  float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
  // If the length is greater than 0, normalize the direction vector to have a length of 1. 
  // This ensures that moving diagonally does not result in faster movement.
  if (length > 0.f)
    direction = sf::Vector2f(direction.x / length, direction.y / length); // Normalize the direction vector
    move(direction * param::player_speed * speed_multiplier * dt);        // Move the player based on the direction, speed, and delta time (dt)

  // Keep the player inside the map
  // If the player's position is outside the map boundaries, set it to the nearest valid position within the boundaries.
  sf::Vector2f position = getPosition();
  if (position.x < param::player_radius)
    position.x = param::player_radius;
  if (position.x > param::map_width - param::player_radius)
    position.x = param::map_width - param::player_radius;
  if (position.y < param::player_radius)
    position.y = param::player_radius;
  if (position.y > param::map_height - param::player_radius)
    position.y = param::map_height - param::player_radius;
  setPosition(position);
}
