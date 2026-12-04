#include "game_system.hpp"
#include "game_parameters.hpp"
#include "hud.hpp"
#include "sprites.hpp"
#include "levelup.hpp"
#include <cmath>
#include <random>
#include <iostream>
#include "menu.hpp"

//type alias
using param = Parameters;

//The player, relics, enemies, and other game state are all static members of GameSystem, so they are defined here.
Player GameSystem::player;
std::vector<std::shared_ptr<Weapon>> GameSystem::weapons;
std::vector<Relic> GameSystem::relics;
std::vector<Relic> GameSystem::collected_relics;
std::vector<Enemy> GameSystem::enemies;

//The camera, grid, and grass texture are also static members of GameSystem, so they are defined here.
sf::View GameSystem::camera;
sf::VertexArray GameSystem::grid;
sf::Texture GameSystem::grass;
sf::RectangleShape GameSystem::ground;
bool GameSystem::grass_loaded = false;
float GameSystem::elapsed = 0.f;
bool GameSystem::boss_spawned = false;

//Random number generator and clock for spawning enemies
static std::mt19937 engine((std::random_device())()); // Mersenne Twister random number generator
static sf::Clock spawn_clock;                         // Clock to track time since last enemy spawn


//Calculates the distance between two points in 2D space
static float distance_between(const sf::Vector2f &a, const sf::Vector2f &b) {
  sf::Vector2f offset = a - b; // Vector from b to a
  return std::sqrt(offset.x * offset.x + offset.y * offset.y); // Euclidean distance formula to calculate the distance
}

//Places one of each relic type in a random position on the map, ensuring they are not too close to the player or each other
void GameSystem::place_relics() {
  //Clear any existing relics from the map and the player's inventory
  relics.clear();
  collected_relics.clear();

  //Random number generators for x and y coordinates within the map boundaries, avoiding the edges
  static std::mt19937 engine((std::random_device())()); // Mersenne Twister random number generator
  std::uniform_real_distribution<float> random_x(param::relic_edge_margin, param::map_width - param::relic_edge_margin);  // Random distribution for x-coordinates within the map boundaries, avoiding the edges
  std::uniform_real_distribution<float> random_y(param::relic_edge_margin, param::map_height - param::relic_edge_margin); // Random distribution for y-coordinates within the map boundaries, avoiding the edges
  const sf::Vector2f start(param::map_width / 2.f, param::map_height / 2.f);                                              // Starting position for the player, which is the center of the map

  //Place one of each relic type on the map
  for (int type = 0; type < 3; ++type) {
    sf::Vector2f position = start;
    //Keep picking random places until one is far enough from everything (gives up after 1000 tries)
    for (int attempt = 0; attempt < 1000; ++attempt) {
      position = sf::Vector2f(random_x(engine), random_y(engine));                           // Pick a random position within the map boundaries, avoiding the edges
      bool good = distance_between(position, start) >= param::relic_min_distance_from_start; //Check that the new relic is far enough from the player's starting position
      //Check that the new relic is far enough from all existing relics
      for (const Relic &other : relics) {
        if (distance_between(position, other.getPosition()) < param::relic_min_distance_between)
          good = false;
      }
      if (good)
        break;
    }
    relics.push_back(Relic(static_cast<RelicType>(type), position)); // Add the new relic to the list of relics on the map
  }
}
//Spawns one enemy at a random position at least min_distance from the player
void GameSystem::spawn_enemy() {
  std::uniform_real_distribution<float> angle_dist(0.f, 2.f * 3.14159265f);   // Random distribution for angles in radians (0 to 2π)
  std::uniform_real_distribution<float> dev_dist(0.f, param::deviation);      // Random distribution for deviations from the minimum distance (0 to deviation)
  const float angle = angle_dist(engine);                                     // Randomly select an angle in radians for the enemy's spawn position around the player
  const float distance = param::min_distance + dev_dist(engine);              // Randomly select a distance from the player for the enemy's spawn position, ensuring it is at least min_distance away
  const sf::Vector2f pos = player.getPosition() +
      sf::Vector2f(std::cos(angle) * distance, std::sin(angle) * distance);   // Calculate the enemy's spawn position using polar coordinates (angle and distance) relative to the player's position
  //Create a new enemy and set its properties. Includes radius, shape, color, and position
  Enemy e;
  e.radius = param::enemy_radius;
  e.shape.setRadius(param::enemy_radius);
  e.shape.setOrigin(sf::Vector2f(param::enemy_radius, param::enemy_radius));
  e.shape.setFillColor(sf::Color(255, 0, 0, 90));
  e.shape.setPosition(pos);
  enemies.push_back(e);  // Add the new enemy to the list of enemies in the game
}

//Spawns the boss enemy at a position to the right of the player, at least min_distance away
//The boss has more health, speed, and a larger radius than normal enemies
void GameSystem::spawn_boss() {
  boss_spawned = true;                                                                    
  Enemy e;
  e.boss = true;
  e.health = param::boss_health;
  e.speed = param::boss_speed;
  e.radius = param::boss_radius;
  e.score = param::boss_score;
  e.shape.setRadius(param::boss_radius);
  e.shape.setOrigin(sf::Vector2f(param::boss_radius, param::boss_radius));
  e.shape.setFillColor(sf::Color(255, 0, 0, 90));                                       // Set the boss's color to a semi-transparent red
  e.shape.setPosition(player.getPosition() + sf::Vector2f(param::min_distance, 0.f));   // Appears a screen's distance away, to the right of the player
  enemies.push_back(e);                                                                 // Add the boss enemy to the list of enemies in the game
}
//Updates the game state, including player, weapons, relics, and enemies
void GameSystem::init() {
  grid.setPrimitiveType(sf::Lines); // Set the primitive type of the grid to lines, so that it will be drawn as a series of connected lines
  //Create the grid lines for the map, spaced according to the game width and height, and the number of screens in the map
  for (int i = 0; i <= param::map_screens; ++i) {
    grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(i * param::game_width), 0.f)));
    grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(i * param::game_width), param::map_height)));
    grid.append(sf::Vertex(sf::Vector2f(0.f, static_cast<float>(i * param::game_height))));
    grid.append(sf::Vertex(sf::Vector2f(param::map_width, static_cast<float>(i * param::game_height))));
  }
  //Initialize the HUD and sprites, which are responsible for rendering the game's user interface and graphics
  Hud::init();
  Sprites::init();
  
  //Load the grass texture for the ground, and set it to repeat so that it tiles across the entire map
  grass_loaded = grass.loadFromFile("resources/images/grass.png");
  if (!grass_loaded) {
    std::cerr << "Failed to load resources/images/grass.png!" << std::endl;  // Print an error message if the grass texture fails to load
  } else {
    // Set the grass texture to repeat, so that it tiles across the entire map
    grass.setRepeated(true);
    ground.setSize(sf::Vector2f(param::map_width, param::map_height));
    ground.setTexture(&grass);
    ground.setTextureRect(sf::IntRect(0, 0, static_cast<int>(param::map_width / param::grass_scale),
                                            static_cast<int>(param::map_height / param::grass_scale)));
  }
  reset(); // Reset the game state to its initial conditions, including player position, camera settings, and spawning relics and enemies
}

//Resets the game state to its initial conditions, including player position, camera settings, and spawning relics and enemies
void GameSystem::reset() {
  player = Player();
  player.setPosition(param::map_width / 2.f, param::map_height / 2.f);
  elapsed = 0.f;
  camera.setSize(sf::Vector2f(param::game_width, param::game_height));
  camera.setCenter(player.getPosition());

  //The knight starts with the greatsword
  weapons.clear();
  weapons.push_back(std::make_shared<Greatsword>()); // Add the greatsword to the player's list of weapons
  LevelUp::clean();                                  // Reset the level-up system, clearing any previous level-up choices or state
  place_relics();                                    // Place one of each relic type on the map, ensuring they are not too close to the player or each other
  enemies.clear();                                   // Clear any existing enemies from the game state
  boss_spawned = false;                              // Reset the boss_spawned flag to false, indicating that the boss has not yet been spawned
  spawn_clock.restart();                             // Restart the spawn clock to track time since the last enemy spawn      
}
//Cleans up the game state, releasing resources and clearing containers for weapons, relics, and enemies
void GameSystem::clean() {
  for (std::shared_ptr<Weapon> &weapon : weapons)
    weapon.reset();
    weapons.clear();
    grid.clear();
    relics.clear();
    collected_relics.clear();
    enemies.clear();
}
//Updates the game state, including player, weapons, relics, and enemies
void GameSystem::update(const float &dt) {

    
    if (player.health <= 0.f) {                       // Check if the player has died.
        Menu::record_run(player.score, player.kills); // Save the score and kills from this run.
        Menu::state = GameState::GameOver;            // Return to the main menu.
        return;                                       // Stop updating the game.
    }

  //The game is paused while the level-up screen is open
  if (LevelUp::shown) {
    LevelUp::update(dt);
    return;
  }
  elapsed += dt;                                  // Update the elapsed time since the start of the run.
  player.update(dt);                              // Update the player's state, including movement and actions, based on the elapsed time (dt).
  //Update all weapons, which may include cooldowns, animations, or other time-based effects
  for (std::shared_ptr<Weapon> &weapon : weapons)
    weapon->update(dt);                           // Update each weapon's state, including cooldowns, animations, or other time-based effects, based on the elapsed time (dt).
  //Pick up any relic the player walks into
  const float player_radius = param::player_radius;   // a local copy, because touching takes a reference
  //Iterate through the relics on the map and check if the player is touching any of them
  for (std::size_t i = 0; i < relics.size();) {
    if (relics[i].touching(player.getPosition(), player_radius)) {
      relics[i].apply(player);               // Apply the relic's effect to the player, modifying their stats or abilities as defined by the relic's type.
      collected_relics.push_back(relics[i]); // Add the collected relic to the player's inventory of collected relics.
      relics.erase(relics.begin() + i);      // Remove the collected relic from the list of relics on the map, so it is no longer available for pickup.
    } else {
      ++i;                                   // Move to the next relic in the list if the current one was not collected.
    }
  }
  // Spawn the boss if the elapsed time exceeds the run length and the boss has not yet been spawned.
  if (!boss_spawned && elapsed >= param::run_length)
    spawn_boss();
  // Spawn a new enemy if the spawn interval has passed and the boss has not yet been spawned.
  if (!boss_spawned && spawn_clock.getElapsedTime().asSeconds() >= param::spawn_interval) {
    spawn_clock.restart(); // Restart the spawn clock to track time since the last enemy spawn.
    spawn_enemy();
  }

//Move enemies toward the player
for (Enemy &e : enemies)
  e.update(dt, player.getPosition());
//Enemies touching the player hurt it
const float touch_player_radius = param::player_radius;       // local copies, so we don't bind the
const float contact_dps = param::enemy_damage_per_second;     // constexpr members to a reference
for (const Enemy &e : enemies) {
  if (distance_between(e.shape.getPosition(), player.getPosition())
        < touch_player_radius + e.radius)
    player.health -= contact_dps * dt;
}
if (player.health < 0.f)
  player.health = 0.f;

//Reward the player for every enemy that just died, then remove them
const float xp_reward = param::enemy_xp;    // A local copy, because gain_xp takes a reference
bool boss_killed = false;                   // Track whether the boss has been killed during this update cycle
// Iterate through the list of enemies and check if any of them are dead
for (const Enemy &e : enemies) {
  if (e.isDead()) {
    enemy_killed(e.score);                  // +1 kill and this enemy's score
    // If the dead enemy is a boss, set the boss_killed flag to true; otherwise, reward the player with XP for killing a regular enemy
    if (e.boss)
      boss_killed = true;
    else
      player.gain_xp(xp_reward);
  }
}
// Remove dead enemies from the list of enemies using the erase-remove idiom, which efficiently removes elements from a vector based on a condition
enemies.erase(
  std::remove_if(enemies.begin(), enemies.end(),
                 [](const Enemy &e) { return e.isDead(); }),
  enemies.end());

// Killing the boss finishes the run. Gold earned depends on the score.
if (boss_killed) {
    player.gold += player.score / param::score_per_gold;
    Menu::record_run(player.score, player.kills);
    Menu::state = GameState::Victory;
    return;
}


// Every weapon, checked against every enemy
// This is O(weapons * enemies) which is okay at the current scale where there are only 3 weapons
const float hit_cooldown = param::enemy_hit_cooldown;
for (std::shared_ptr<Weapon>& weapon : weapons) {
    for (Enemy& e : enemies) {

        // If the hit_timer has expired and a weapon hits an enemy, that enemy will take damage and become immune to all weapons for the duration of hit_cooldown
        if (e.hit_timer <= 0.f && weapon->hits(e.shape.getPosition(), e.radius)) {
            e.takeDamage(weapon->get_damage());
            e.hit_timer = hit_cooldown;
        }
    }
}

// Stop enemies from overlapping with each other by having two overlapping enemies moved away from each other by half of the overlap each, resulting in the two enemies touching each other again
// Runs every frame because enemies immediately start overlapping again while chasing the player
// Each unique pair of enemies is checked once and only once because 'j' starts at 'i + 1' ('i + j' will get checked, but not 'j + i')
// This would be something to optimise if hordes grow big
for (std::size_t i = 0; i < enemies.size(); ++i) {
  for (std::size_t j = i + 1; j < enemies.size(); ++j) {
    const float dist = distance_between(enemies[i].shape.getPosition(),
                                        enemies[j].shape.getPosition());
    // Circles overlap when their centres are closer than the sum of their radii
    const float min_dist = enemies[i].radius + enemies[j].radius;
    if (dist < min_dist && dist > 0.001f) {

      // Unit vector from enemy i to enemy j, the direction to push them apart from
      const sf::Vector2f offset = enemies[j].shape.getPosition() -
                                  enemies[i].shape.getPosition();
      const sf::Vector2f push(offset.x / dist, offset.y / dist);

      // Move each of the enemies half the overlap each in opposite directions
      const float overlap = (min_dist - dist) * 0.5f;
      enemies[i].shape.move(-push * overlap);
      enemies[j].shape.move(push * overlap);
    }
  }
}

camera.setCenter(player.getPosition());       //The camera follows the player
//Level up when enough XP has been collected
if (player.xp >= player.xp_to_next) {
  LevelUp::show();
  player.level_up();
}
}
//Renders the game state, including the grid, ground, relics, weapons, enemies, player, HUD, and level-up screen
void GameSystem::render(sf::RenderWindow &window) {
  window.setView(camera);
  window.draw(grid);
  if (grass_loaded)
    window.draw(ground);
  for (const Relic &relic : relics)
    relic.render(window);
  for (const std::shared_ptr<Weapon> &weapon : weapons)
      weapon->render(window);
  for (const Enemy& e : enemies)
      e.render(window);
  //The player's circle is only used for its position and collisions. The knight sprite is drawn instead.
  Sprites::draw_entity(window, Entity::knight, player.getPosition(), param::player_draw_size, player.facing_left);  
  Hud::render(window);
  if (LevelUp::shown)
    LevelUp::render(window);
}
