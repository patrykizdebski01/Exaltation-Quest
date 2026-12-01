#include <cmath>
#include "weapon.hpp"
#include "game_system.hpp"
#include "game_parameters.hpp"
#include "levelup.hpp"
#include "sprites.hpp"

//type aliases
using param = Parameters;
using gs = GameSystem;

Weapon::Weapon() : sf::ConvexShape() {} // Default constructor for the Weapon class, which inherits from sf::ConvexShape
Weapon::~Weapon() = default;            // Virtual destructor for the Weapon class, allowing derived classes to clean up resources properly when deleted through a base class pointer

//Counts the cooldown down. Virtual so each weapon can add its own behaviour.
void Weapon::update(const float &dt) {
  _cooldown -= dt;
}
// Returns the current level of the weapon
int Weapon::get_level() const {
  return _level;
}
// Makes the weapon stronger: more damage, and it attacks a bit faster
void Weapon::upgrade() {
  if (_level < param::weapon_max_level)
    _level++;
}
// Text for the level-up screen, e.g. "Damage +25%, attacks 10% faster"
std::string Weapon::get_upgrade_text() const {
  return "Damage +" + std::to_string(static_cast<int>(param::upgrade_damage * 100.f)) +
         "%, attacks " + std::to_string(static_cast<int>(param::upgrade_speed * 100.f)) + "% faster";
}
// Damage scale is 1.0 at level 1, bigger every level, and also scaled by the player's damage multiplier from relics
float Weapon::damage_scale() const {
    return (1.f + param::upgrade_damage * (_level - 1)) * gs::player.damage_multiplier;
}
// Speed scale is 1.0 at level 1, bigger every level, and also scaled by the player's cooldown multiplier from relics
float Weapon::speed_scale() const {
  return (1.f + param::upgrade_speed * (_level - 1)) / gs::player.cooldown_multiplier; // The player's cooldown multiplier is > 1 for faster attacks, so divide by it to reduce the cooldown
}
// Draws the weapon in the world. Most weapons are just their own shape, so that is the default.
void Weapon::render(sf::RenderWindow &window) const {
  window.draw(*this);
}

// ---------- Greatsword ----------
// The greatsword is a melee weapon that swings in an arc in front of the player. It has a cooldown between swings, and the swing can hit enemies in its path.
Greatsword::Greatsword() : Weapon() { 
  _cooldown = 0.3f;   // first swing shortly after the game starts
}
// Updates the greatsword's state, including its position, swing animation, and cooldown. Called every frame with the time delta since the last frame.
void Greatsword::update(const float &dt) {
  Weapon::update(dt);                     // counts the cooldown down: here it is the time until the next swing
  setPosition(gs::player.getPosition());  // The greatsword is always positioned at the player's location

  // If the greatsword is currently swinging, update the swing animation based on the elapsed time. 
  // The swing is represented as an arc that opens from straight up to straight down, and the arc is built based on how much of the swing has been completed.
  if (_swing_time > 0.f) {
    _swing_time -= dt;     // Decrease the remaining swing time by the elapsed time since the last frame
    // Calculate how much of the swing has been completed (0 = start, 1 = end) and build the arc accordingly
    if (_swing_time > 0.f) {
      float done = 1.f - _swing_time / param::greatsword_swing_time;
      build_arc(done);
    } else {
      setPointCount(0);    //Swing finished: no points means nothing is drawn
    }
  }
  // If the cooldown has expired, initiate a new swing.
  if (_cooldown <= 0.f) {
    swing();
  }
}
// Returns the name of the weapon, used for display in the HUD and level-up screens
std::string Greatsword::get_name() const {
  return "Greatsword";
}
// Draws the greatsword's icon in the HUD, centered at the specified position and scaled to the specified size
void Greatsword::draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const {
  Sprites::draw(window, Icon::sword, position + sf::Vector2f(size / 2.f, size / 2.f), size);
}
// Swings the greatsword in the opposite direction of the last swing, resets the swing time and cooldown based on the weapon's speed scale
void Greatsword::swing() {
  _side = -_side;                                                         // swing the other way than last time
  _swing_time = param::greatsword_swing_time;                             // how long the swing lasts
  _cooldown = _cooldown = param::greatsword_cooldown / speed_scale();     // how long until the next swing can start
}
// Draws the swing as a half circle that opens from straight up to straight down.
// Sweep goes from 0 (nothing) to 1 (the whole half circle).
void Greatsword::build_arc(const float &sweep) {
  const float pi = 3.14159265f;
  setPointCount(param::swing_points + 2);
  setPoint(0, sf::Vector2f(0.f, 0.f));
  // The points of the arc are calculated using trigonometry, with the angle of each point determined by the sweep fraction and the side of the swing. 
  // The points are placed at a distance equal to the greatsword's range from the origin (the player's position).
  for (int i = 0; i <= param::swing_points; ++i) {
    float angle = -pi / 2.f + pi * sweep * i / param::swing_points;                  // -pi/2 = straight up, +pi/2 = straight down
    setPoint(i + 1, sf::Vector2f(std::cos(angle) * param::greatsword_range * _side,
                                 std::sin(angle) * param::greatsword_range));        // The x-coordinate is multiplied by _side to flip the swing direction
  }
}
// Returns true if the greatsword is currently swinging, false otherwise
bool Greatsword::is_swinging() const {
  return _swing_time > 0.f;
}
// Returns the damage dealt by the greatsword, scaled by its level and the player's damage multiplier from relics
float Greatsword::get_damage() const {
  return param::greatsword_damage * damage_scale();
}
// Returns true if a circle (representing an enemy) is touching the greatsword's swing arc, false otherwise. 
// The circle is defined by its position and radius.
bool Greatsword::hits(const sf::Vector2f& position, const float& radius) {
  if (!is_swinging())
    return false;
  sf::Vector2f offset = position - getPosition();                         // The offset vector from the greatsword's position to the enemy's position
  float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);  // The distance from the greatsword's position to the enemy's position 
  // If the distance is greater than the greatsword's range plus the enemy's radius, they cannot be touching
  if (distance > param::greatsword_range + radius)
    return false;
  return offset.x * _side >= -radius;                                     //It has to be on the side that is being swung
}
// ---------- Fire Aura ----------
// The fire aura is a melee weapon that creates a circle of fire around the player. 
// It ticks at regular intervals, damaging enemies that are inside the aura when it ticks. 
// The aura has a cooldown between ticks, and the outline of the aura flashes when it damages enemies.
FireAura::FireAura() : Weapon() {
  const float pi = 3.14159265f;
  setPointCount(param::aura_points);  // The aura is drawn as a circle with a specified number of points, creating a smooth outline.
  // The points of the circle are calculated using trigonometry, with the angle of each point determined by its index and the total number of points.
  for (int i = 0; i < param::aura_points; ++i) {
    float angle = 2.f * pi * i / param::aura_points;
    setPoint(i, sf::Vector2f(std::cos(angle) * param::fire_aura_radius,
                             std::sin(angle) * param::fire_aura_radius));
  }
  setFillColor(sf::Color::Transparent);      // Only the outline is drawn, so you can still see inside the aura
  setOutlineColor(sf::Color(255, 140, 0));   // Orange outline to represent fire
  setOutlineThickness(2.f);                  // The outline thickness is set to 2 pixels, and it will flash thicker when the aura damages enemies
  _cooldown = param::fire_aura_interval;     
}
// Updates the fire aura's state, including its position, cooldown, and flashing outline. Called every frame with the time delta since the last frame.
void FireAura::update(const float &dt) {
  Weapon::update(dt);                     // counts the cooldown down: here it is the time until the next tick
  setPosition(gs::player.getPosition());  // The aura is always centred on the player
  _ticking = false;                       // Reset the ticking state at the start of each update. It will be set to true if the aura ticks this frame.
  // If the aura is currently flashing (after a tick), decrease the flash timer and reset the outline thickness when the flash duration has elapsed.
  if (_flash > 0.f) {
    _flash -= dt;
    if (_flash <= 0.f)
      setOutlineThickness(2.f);
  }
  // If the cooldown has expired, the aura ticks, damaging enemies in its area. 
  // The cooldown is reset based on the weapon's speed scale, and the flash timer is set to create a visual effect.
  if (_cooldown <= 0.f) {
    _ticking = true;
    _cooldown = param::fire_aura_interval / speed_scale();
    _flash = param::fire_aura_flash;
    setOutlineThickness(6.f);   // flash thicker so you can see it hurt
  }
}
// Returns the name of the weapon, used for display in the HUD and level-up screens
std::string FireAura::get_name() const {
  return "Fire Aura";
}
// Draws the fire aura's icon in the HUD, centered at the specified position and scaled to the specified size
void FireAura::draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const {
  Sprites::draw(window, Icon::book, position + sf::Vector2f(size / 2.f, size / 2.f), size);
}
// Returns true if the fire aura is currently ticking (damaging enemies), false otherwise
bool FireAura::is_ticking() const {
  return _ticking;
}
// Returns the damage dealt by the fire aura, scaled by its level and the player's damage multiplier from relics
float FireAura::get_damage() const {
  return param::fire_aura_damage* damage_scale();
}
// Returns true if a circle (representing an enemy) is inside the fire aura's area, false otherwise.
bool FireAura::hits(const sf::Vector2f &position, const float &radius) {
  if (!_ticking)
    return false;
  sf::Vector2f offset = position - getPosition();                           // The offset vector from the fire aura's position to the enemy's position
    float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);  // The distance from the fire aura's position to the enemy's position
    return distance <= param::fire_aura_radius + radius;                    // The enemy is inside the aura if the distance is less than or equal to the sum of the aura's radius and the enemy's radius
}

// ---------- Throwing Axes ----------
// The throwing axes is a ranged weapon that throws multiple axes in diagonal directions.
// Each axe has a limited lifetime and disappears after a certain time or when it hits an enemy. 
// The weapon has a cooldown between throws, and the axes are drawn as spinning sprites.
ThrowingAxes::ThrowingAxes() : Weapon() {
  _cooldown = 0.5f;
}
// Updates the throwing axes' state, including the cooldown, movement, rotation, and lifetime of each thrown axe. 
// Called every frame with the time delta since the last frame.
void ThrowingAxes::update(const float &dt) {
  Weapon::update(dt);

  if (_cooldown <= 0.f) {
    throw_axes();
    _cooldown = param::axe_cooldown / speed_scale();
  }

  //Move, spin and age every axe. Axes that have run out of time are removed.
  for (std::size_t i = 0; i < _axes.size();) {
    _axes[i].position += _axes[i].direction * param::axe_speed * dt; // Move the axe in its direction at a constant speed
    _axes[i].angle += param::axe_spin * dt;                          // Spin the axe at a constant rate
    _axes[i].life -= dt;                                             // Decrease the axe's lifetime
    // If the axe's lifetime has expired, remove it from the list of axes. Otherwise, move to the next axe.
    if (_axes[i].life <= 0.f)
      _axes.erase(_axes.begin() + i);
    else
      ++i;
  }
}
// Four axes, one in each diagonal direction, starting on the player
void ThrowingAxes::throw_axes() {
  const float d = 0.70710678f;   // 1 / square root of 2, so diagonals are not faster
  // The four diagonal directions are represented as normalized vectors, ensuring that the axes move at a consistent speed regardless of direction.
  const sf::Vector2f directions[4] = {
    sf::Vector2f(-d, -d),   // up-left
    sf::Vector2f( d, -d),   // up-right
    sf::Vector2f(-d,  d),   // down-left
    sf::Vector2f( d,  d)    // down-right
  };
  // Create and initialize four axes, one for each diagonal direction, starting at the player's position. 
  // Each axe is given a lifetime and an initial angle of 0.
  for (int i = 0; i < 4; ++i) {
    Axe axe;                                 // Create a new axe object
    axe.position = gs::player.getPosition(); // Start the axe at the player's position
    axe.direction = directions[i];           // Set the axe's direction to one of the four diagonal directions
    axe.life = param::axe_lifetime;          // Set the axe's lifetime to a predefined value, after which it will disappear
    axe.angle = 0.f;                         // Initialize the axe's angle to 0, so it starts spinning from a consistent orientation
    _axes.push_back(axe);                    // Add the new axe to the list of active axes, so it will be updated and rendered in subsequent frames
  }
}
// Draws the throwing axes' icon in the HUD, centered at the specified position and scaled to the specified size
void ThrowingAxes::draw_icon(sf::RenderWindow &window, const sf::Vector2f &position, const float &size) const {
  Sprites::draw(window, Icon::axe, position + sf::Vector2f(size / 2.f, size / 2.f), size);
}
// Each thrown axe is the axe sprite, spinning round its middle
void ThrowingAxes::render(sf::RenderWindow &window) const {
  for (const Axe &axe : _axes)
    Sprites::draw(window, Icon::axe, axe.position, param::axe_draw_size, axe.angle);
}
//Returns the name of the weapon, used for display in the HUD and level-up screens
std::string ThrowingAxes::get_name() const {
  return "Throwing Axes";
}
// Returns the damage dealt by each axe, scaled by its level and the player's damage multiplier from relics
float ThrowingAxes::get_damage() const {
  return param::axe_damage * damage_scale();
}
// Returns true if a circle (representing an enemy) is touching any of the thrown axes, false otherwise.
bool ThrowingAxes::hits(const sf::Vector2f &position, const float &radius) {
  // Check each axe to see if it is touching the enemy's circle. 
  // If an axe is touching, it is removed from the list of active axes and the function returns true.
  for (std::size_t i = 0; i < _axes.size(); ++i) {
    sf::Vector2f offset = position - _axes[i].position;                     // The offset vector from the axe's position to the enemy's position
    float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);  // The distance from the axe's position to the enemy's position
    // If the distance between the axe and the enemy is less than or equal to the sum of their radii, they are touching.
    if (distance <= param::axe_radius + radius) {
      _axes.erase(_axes.begin() + i);                                       // the axe is used up if it hits an enemy, so remove it from the list of active axes
      return true;
    }
  }
  return false;                                                             // No axes are touching the enemy's circle, so return false
}