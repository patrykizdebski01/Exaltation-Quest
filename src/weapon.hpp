#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include <vector>


// The Weapon class represents a weapon that the player can use in the game.
// It inherits from sf::ConvexShape, so it can be drawn as a shape in the world.  
class Weapon : public sf::ConvexShape {
public:
  Weapon();              
  virtual ~Weapon() = 0;                               // Abstract base class, cannot be instantiated directly
  virtual void update(const float &dt);                // Counts the cooldown down. Virtual so each weapon can add its own behaviour.
  virtual std::string get_name() const = 0;            // The name shown in the HUD
  int get_level() const;                               // Returns the current level of the weapon
  virtual void upgrade();                              // Makes the weapon stronger: more damage, and it attacks a bit faster
  std::string get_upgrade_text() const;                //Text for the level-up screen, e.g. "Damage +25%, attacks 10% faster"
  virtual void render(sf::RenderWindow &window) const; //Draws the weapon in the world. Most weapons are just their own shape, so that is the default.
  virtual void draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const = 0; //Draws the weapon's icon inside a HUD slot. position = top left of the slot, size = width and height.
  virtual float get_damage() const = 0;                                                                        //How much damage this weapon deals per hit (scaled by level and relics)
  virtual bool hits(const sf::Vector2f& position, const float& radius) = 0;                                    //Is an enemy touching this weapon's attack right now?
protected:
  float _cooldown = 0.f;       // Seconds until the next attack can be made. 0 = ready to attack
  int _level = 1;              // The weapon's level, which increases its damage and speed. Starts at 1, maxes out at param::weapon_max_level
  float damage_scale() const;  // Damage scale is 1.0 at level 1, bigger every level, and also scaled by the player's damage multiplier from relics
  float speed_scale() const;   // Speed scale is 1.0 at level 1, bigger every level, and also scaled by the player's cooldown multiplier from relics
};

//The knight's weapon. It swings in a half circle round the player, alternating right, left, right
class Greatsword : public Weapon {
public:
  Greatsword();
  void update(const float &dt) override;                                                                     // Updates the greatsword's state, including its position, swing animation, and cooldown. Called every frame with the time delta since the last frame.
  std::string get_name() const override;                                                                     // Returns the name of the weapon, used for display in the HUD and level-up screens
  void draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const override;  // Draws the greatsword's icon in the HUD, centered at the specified position and scaled to the specified size
  bool is_swinging() const;                                                                                  // Returns true if the greatsword is currently swinging, false otherwise
  float get_damage() const;                                                                                  // Returns the damage dealt by the greatsword, scaled by its level and the player's damage multiplier from relics
  bool hits(const sf::Vector2f &position, const float &radius) override;                                     // Returns true if a circle (representing an enemy) is inside the greatsword's swing arc, false otherwise.
protected:
  void swing();                        // Initiates a swing of the greatsword, setting the swing time and side of the swing
  void build_arc(const float &sweep);  // Builds the swing arc of the greatsword based on how much of the swing has been completed (0 = start, 1 = end)
  float _swing_time = 0.f;             // The remaining time of the current swing. When it reaches 0, the swing is finished and the greatsword is no longer swinging.
  float _side = -1.f;                  // The side of the swing: -1 = swinging left, 1 = swinging right. This is used to determine which side of the greatsword's position the swing arc is on.
};

//The player gets an aura that damages every enemy inside it, once every interval
class FireAura : public Weapon {
public:
  FireAura();
  void update(const float &dt) override;
  std::string get_name() const override;
  void draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const override;
  bool is_ticking() const;                                       // Returns true if the fire aura is currently ticking (damaging enemies), false otherwise
  float get_damage() const;
  bool hits(const sf::Vector2f &position, const float &radius);  // Returns true if a circle (representing an enemy) is inside the fire aura, false otherwise.
protected:
  bool _ticking = false; // True if the fire aura is currently ticking (damaging enemies), false otherwise
  float _flash = 0.f;    // The remaining time of the flash effect after the aura ticks. 
};

//One thrown axe
struct Axe {
  sf::Vector2f position;
  sf::Vector2f direction;
  float life;     // seconds left before it disappears
  float angle;    // how far it has spun
};
//Throws four axes in an X pattern (up-left, up-right, down-left, down-right) every few seconds
class ThrowingAxes : public Weapon {
public:
  ThrowingAxes();
  void update(const float &dt) override;                 // Updates the throwing axes' state, including the cooldown, movement, rotation, and lifetime of each thrown axe. Called every frame with the time delta since the last frame.
  void render(sf::RenderWindow &window) const override;  //This weapon is lots of little axes, not one shape, so it draws them itself
  std::string get_name() const override;
  void draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const override; 
  float get_damage() const;
  bool hits(const sf::Vector2f &position, const float &radius);  //Is a circle (an enemy, later) touching an axe? If it is, that axe is used up and disappears.
protected:
  void throw_axes();
  std::vector<Axe> _axes;
};
