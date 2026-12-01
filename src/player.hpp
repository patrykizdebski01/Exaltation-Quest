#pragma once
#include <SFML/Graphics.hpp>


// The Player class represents the player character in the game. 
// It inherits from sf::CircleShape, so it can be drawn as a circle in the world.   
// The player has attributes such as health, level, experience points, gold, kills, score, and multipliers for damage, cooldown, and speed. 
// The player can gain experience points, level up, and update its position based on input.

class Player : public sf::CircleShape {
public:
  Player();
  // Updates the player's position based on input and keeps the player inside the map boundaries. 
  void update(const float &dt);
  // Adds experience points to the player. 
  // If the player has enough experience points to level up, it calls level_up() to increase the player's level and adjust the experience required for the next level.
  void gain_xp(const float &amount);
  // This function is called when the player has enough experience points to level up. It increases the player's level by 1, subtracts the experience points required for the current level from the player's total experience points, and multiplies the experience required for the next level by a growth factor.
  void level_up();
  // Player attributes
  float max_health;
  float health;
  int level;
  float xp;
  float xp_to_next;
  int gold;
  int kills;
  int score;
  bool facing_left; //Which way the sprite faces. The picture faces right, so it is flipped when this is true.
  //Changed by relics. 1.0 means no change.
  float damage_multiplier;
  float cooldown_multiplier;
  float speed_multiplier;

};
