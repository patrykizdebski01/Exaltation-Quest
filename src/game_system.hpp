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
  static sf::View camera;
  static sf::VertexArray grid;
  //The grass the map is covered in
  static sf::Texture grass;
  static sf::RectangleShape ground;
  static bool grass_loaded;
  //Relics still lying on the map
  static std::vector<Relic> relics;
  //Relics the player has picked up, shown in the HUD
  static std::vector<Relic> collected_relics;
  //Enemies that chase the player
  static std::vector<Enemy> enemies;
  //Seconds since the run started
  static float elapsed;

  static void init();
  static void reset();
  static void clean();
  static void update(const float &dt);
  static void render(sf::RenderWindow &window);
  
protected:
  //Puts one of each relic in a random place on the map
  static void place_relics();
  static void spawn_enemy();
  static bool boss_spawned;        // with the other statics
  static void spawn_boss();        // in the protected section
};
