#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "player.hpp"

// The relics are items that the player can pick up to gain permanent bonuses. 
// Each relic has a type (damage, cooldown, or speed) and a position on the map. 
// When the player touches a relic, it is applied to the player and removed from the map. The relics are drawn in the world and in the HUD.

// Enum class for the types of relics. Each type corresponds to a different bonus that the relic gives to the player.
enum class RelicType{damage, cooldown, speed};
// The Relic class represents a relic in the game. It inherits from sf::CircleShape, so it can be drawn as a circle in the world.
class Relic : public sf::CircleShape{
public:
    Relic(const RelicType &type, const sf::Vector2f &position); // Constructor that initializes the relic with a type and a position. The relic is drawn as a circle with a radius of 10 pixels, and its color depends on its type (red for damage, blue for cooldown, green for speed).
    RelicType get_type() const;                                 // Returns the type of the relic (damage, cooldown, or speed)
    std::string get_name() const;                               // Returns the name of the relic as a string, based on its type
    // Draws the relic in the world, centred on its position, scaled to the size of the relic
    void render(sf::RenderWindow &window) const; 
    // Draws the relic's sprite inside a HUD slot. position = top left of the slot, size = width and height.
    void draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const; 
    //Is the player touching the relic?
    bool touching(const sf::Vector2f &position, const float &radius) const; 
    //Applies the relic's effect to the player.
    void apply (Player &player) const;      
protected:
    RelicType _type; // The type of the relic (damage, cooldown, or speed)
};