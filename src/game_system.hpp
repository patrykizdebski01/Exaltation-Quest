#pragma once
#include <vector>
#include <memory>
#include <SFML/Graphics.hpp>
#include "player.hpp"
#include "weapon.hpp"
#include "relic.hpp"
#include "enemy.hpp"

struct GameSystem{
  static Player player;
  static std::vector<std::shared_ptr<Weapon>> weapons;  
  static sf::View camera;                      //The camera follows the player
  static sf::VertexArray grid;                 // The white lines round every screen (for debugging)
  static sf::Texture grass;                    // The grass the map is covered in
  static sf::RectangleShape ground;            // The rectangle that the grass texture is drawn on
  static bool grass_loaded;                    // Indicates whether the grass texture has been loaded successfully
  static std::vector<Relic> relics;            // Relics still lying on the map
  static std::vector<Relic> collected_relics;  // Relics the player has picked up, shown in the HUD
  static std::vector<Enemy> enemies;           // Enemies that chase the player 
  static float elapsed;                        // Seconds since the run started

  static void init();
  static void reset();
  static void clean();
  static void update(const float &dt);
  static void render(sf::RenderWindow &window);
  
protected:
  
  static void place_relics();      //Puts one of each relic in a random place on the map
  static void spawn_enemy();       //Spawns a new enemy in a random place on the map, not too close to the player
  static bool boss_spawned;        //Indicates whether the boss has been spawned
  static void spawn_boss();        //Spawns the boss in a random place on the map, not too close to the player
};
