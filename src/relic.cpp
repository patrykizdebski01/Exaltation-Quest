#include <cmath>
#include "relic.hpp"
#include "game_parameters.hpp"
#include "sprites.hpp"

//Type alias for easier access to the game parameters
using param = Parameters;

//The Relic class represents a relic in the game. It inherits from sf::CircleShape, so it can be drawn as a circle in the world.
Relic::Relic(const RelicType &type, const sf::Vector2f &position) : sf::CircleShape(param::player_radius, static_cast<int>(type) + 3), _type(type){
    setPosition(position);
    setOrigin(param::player_radius, param::player_radius);
}
// Returns the type of the relic (damage, cooldown, or speed)
RelicType Relic::get_type() const {
    return _type;
}
// Returns the name of the relic as a string, based on its type
std::string Relic::get_name() const {    
    switch (_type) {
        case RelicType::damage:
            return "Damage Relic";
        case RelicType::cooldown:
            return "Cooldown Relic";
        default:
            return "Speed Relic";        
    }
}
//Which picture on the spritesheet each relic uses
static Icon icon_for(const RelicType &type) {
  switch (type) {
    case RelicType::damage:
      return Icon::orb;
    case RelicType::cooldown:
      return Icon::watch;
    default:
      return Icon::boots;
  }
}
// Draws the relic in the world, centred on its position, scaled to the size of the relic
void Relic::render(sf::RenderWindow &window) const {
  Sprites::draw(window, icon_for(_type), getPosition(), param::relic_draw_size);
}
// Draws the relic's icon in the HUD, centred at the specified position and scaled to the specified size
void Relic::draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const {
  Sprites::draw(window, icon_for(_type), position + sf::Vector2f(size / 2.f, size / 2.f), size);
}
// Checks if the player is touching the relic, based on the player's position and radius
bool Relic::touching(const sf::Vector2f &position, const float &radius) const {
  sf::Vector2f offset = position - getPosition();                             // The offset vector from the relic's position to the player's position is calculated by subtracting the relic's position from the player's position
  float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);      // The distance between the player and the relic is calculated using the Pythagorean theorem, based on the offset vector's x and y components
  return distance <= param::relic_radius + radius;                            // Returns true if the distance between the player and the relic is less than or equal to the sum of their radii, indicating a collision
}
// Applies the relic's effect to the player, modifying the player's attributes based on the relic's type
void Relic::apply(Player &player) const {
  switch (_type) {
    case RelicType::damage:
      player.damage_multiplier += param::relic_damage_bonus;
      break;
    case RelicType::cooldown:
      player.cooldown_multiplier -= param::relic_cooldown_bonus;
      break;
    default:
      player.speed_multiplier += param::relic_speed_bonus;
      break;
  }
}