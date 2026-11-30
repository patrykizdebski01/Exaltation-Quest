#include "game_system.hpp"
#include "game_parameters.hpp"
#include "hud.hpp"
#include "sprites.hpp"
#include "levelup.hpp"
#include <cmath>
#include <random>
#include <iostream>
#include "menu.hpp"

using param = Parameters;

Player GameSystem::player;
std::vector<std::shared_ptr<Weapon>> GameSystem::weapons;
std::vector<Relic> GameSystem::relics;
std::vector<Relic> GameSystem::collected_relics;
std::vector<Enemy> GameSystem::enemies;

sf::View GameSystem::camera;
sf::VertexArray GameSystem::grid;
sf::Texture GameSystem::grass;
sf::RectangleShape GameSystem::ground;
bool GameSystem::grass_loaded = false;
float GameSystem::elapsed = 0.f;
bool GameSystem::boss_spawned = false;

static std::mt19937 engine((std::random_device())());
static sf::Clock spawn_clock;

static float distance_between(const sf::Vector2f &a, const sf::Vector2f &b) {
  sf::Vector2f offset = a - b;
  return std::sqrt(offset.x * offset.x + offset.y * offset.y);
}

//One of each relic, somewhere random on the map. Not too near the edge, not near where the player
//starts, and not near each other, so the player has to travel to find them.
void GameSystem::place_relics() {
  relics.clear();
  collected_relics.clear();

  static std::mt19937 engine((std::random_device())());
  std::uniform_real_distribution<float> random_x(param::relic_edge_margin, param::map_width - param::relic_edge_margin);
  std::uniform_real_distribution<float> random_y(param::relic_edge_margin, param::map_height - param::relic_edge_margin);
  const sf::Vector2f start(param::map_width / 2.f, param::map_height / 2.f);

  for (int type = 0; type < 3; ++type) {
    sf::Vector2f position = start;
    //Keep picking random places until one is far enough from everything (gives up after 1000 tries)
    for (int attempt = 0; attempt < 1000; ++attempt) {
      position = sf::Vector2f(random_x(engine), random_y(engine));
      bool good = distance_between(position, start) >= param::relic_min_distance_from_start;
      for (const Relic &other : relics) {
        if (distance_between(position, other.getPosition()) < param::relic_min_distance_between)
          good = false;
      }
      if (good)
        break;
    }
    relics.push_back(Relic(static_cast<RelicType>(type), position));
  }
}
//Spawns one enemy at a random position at least min_distance from the player
void GameSystem::spawn_enemy() {
  std::uniform_real_distribution<float> angle_dist(0.f, 2.f * 3.14159265f);
  std::uniform_real_distribution<float> dev_dist(0.f, param::deviation);
  const float angle = angle_dist(engine);
  const float distance = param::min_distance + dev_dist(engine);
  const sf::Vector2f pos = player.getPosition() +
      sf::Vector2f(std::cos(angle) * distance, std::sin(angle) * distance);

  Enemy e;
  e.radius = param::enemy_radius;
  e.shape.setRadius(param::enemy_radius);
  e.shape.setOrigin(sf::Vector2f(param::enemy_radius, param::enemy_radius));
  e.shape.setFillColor(sf::Color(255, 0, 0, 90));
  e.shape.setPosition(pos);
  enemies.push_back(e);
}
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
  e.shape.setFillColor(sf::Color(255, 0, 0, 90));
  //Appears a screen's distance away, to the right of the player
  e.shape.setPosition(player.getPosition() + sf::Vector2f(param::min_distance, 0.f));
  enemies.push_back(e);
}
void GameSystem::init() {
  //Lines round the edge of the map and round every screen-sized square,
  //so you can see yourself moving and how big the map is.
  //No colours are set, so SFML draws them white on the default black background.
  grid.setPrimitiveType(sf::Lines);
  for (int i = 0; i <= param::map_screens; ++i) {
    grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(i * param::game_width), 0.f)));
    grid.append(sf::Vertex(sf::Vector2f(static_cast<float>(i * param::game_width), param::map_height)));
    grid.append(sf::Vertex(sf::Vector2f(0.f, static_cast<float>(i * param::game_height))));
    grid.append(sf::Vertex(sf::Vector2f(param::map_width, static_cast<float>(i * param::game_height))));
  }
  Hud::init();
  Sprites::init();
  
  //One rectangle the size of the whole map, covered in grass. The texture rectangle is bigger than
  //the picture, so SFML repeats the 32 x 32 grass tile over and over to fill it.
  grass_loaded = grass.loadFromFile("resources/images/grass.png");
  if (!grass_loaded) {
    std::cerr << "Failed to load resources/images/grass.png!" << std::endl;
  } else {
    grass.setRepeated(true);
    ground.setSize(sf::Vector2f(param::map_width, param::map_height));
    ground.setTexture(&grass);
    ground.setTextureRect(sf::IntRect(0, 0, static_cast<int>(param::map_width / param::grass_scale),
                                            static_cast<int>(param::map_height / param::grass_scale)));
  }
  reset();
}

void GameSystem::reset() {
  player = Player();
  player.setPosition(param::map_width / 2.f, param::map_height / 2.f);
  elapsed = 0.f;
  camera.setSize(sf::Vector2f(param::game_width, param::game_height));
  camera.setCenter(player.getPosition());

  //The warrior starts with the greatsword
  weapons.clear();
  weapons.push_back(std::make_shared<Greatsword>());
  LevelUp::clean();
  place_relics();
  enemies.clear();
  boss_spawned = false;
  spawn_clock.restart();
}

void GameSystem::clean() {
  for (std::shared_ptr<Weapon> &weapon : weapons)
    weapon.reset();
  weapons.clear();
  grid.clear();
  relics.clear();
  collected_relics.clear();
  enemies.clear();
}

void GameSystem::update(const float &dt) {

    // Check if the player has died.
    if (player.health <= 0.f)
    {
        // Save the score and kills from this run.
        Menu::record_run(player.score, player.kills);

        // Return to the main menu.
        Menu::state = GameState::GameOver;

        // Stop updating the game.
        return;
    }
  //The game is paused while the level-up screen is open
  if (LevelUp::shown) {
    LevelUp::update(dt);
    return;
  }
  elapsed += dt;
  player.update(dt);
  for (std::shared_ptr<Weapon> &weapon : weapons)
    weapon->update(dt);
    //Pick up any relic the player walks into
  const float player_radius = param::player_radius;   // a local copy, because touching takes a reference
  for (std::size_t i = 0; i < relics.size();) {
    if (relics[i].touching(player.getPosition(), player_radius)) {
      relics[i].apply(player);
      collected_relics.push_back(relics[i]);
      relics.erase(relics.begin() + i);
    } else {
      ++i;
    }
  }
  //Spawn enemies on a timer
  //At the end of the run the boss appears, and the normal spawning stops
  if (!boss_spawned && elapsed >= param::run_length)
    spawn_boss();
  if (!boss_spawned && spawn_clock.getElapsedTime().asSeconds() >= param::spawn_interval) {
    spawn_clock.restart();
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
const float xp_reward = param::enemy_xp;    // a local copy, because gain_xp takes a reference
bool boss_killed = false;
for (const Enemy &e : enemies) {
  if (e.isDead()) {
    enemy_killed(e.score);                  // +1 kill and this enemy's score
    if (e.boss)
      boss_killed = true;
    else
      player.gain_xp(xp_reward);
  }
}
enemies.erase(
  std::remove_if(enemies.begin(), enemies.end(),
                 [](const Enemy &e) { return e.isDead(); }),
  enemies.end());

//Killing the boss finishes the run. Gold earned depends on the score.
// Killing the boss finishes the run. Gold earned depends on the score.
if (boss_killed) {
    player.gold += player.score / param::score_per_gold;
    Menu::record_run(player.score, player.kills);
    Menu::state = GameState::Victory;
    return;
}


//Every weapon, checked against every enemy
const float hit_cooldown = param::enemy_hit_cooldown;
for (std::shared_ptr<Weapon>& weapon : weapons) {
    for (Enemy& e : enemies) {
        if (e.hit_timer <= 0.f && weapon->hits(e.shape.getPosition(), e.radius)) {
            e.takeDamage(weapon->get_damage());
            e.hit_timer = hit_cooldown;
        }
    }
}

//Stop enemies overlapping each other
for (std::size_t i = 0; i < enemies.size(); ++i) {
  for (std::size_t j = i + 1; j < enemies.size(); ++j) {
    const float dist = distance_between(enemies[i].shape.getPosition(),
                                        enemies[j].shape.getPosition());
    const float min_dist = enemies[i].radius + enemies[j].radius;
    if (dist < min_dist && dist > 0.001f) {
      const sf::Vector2f offset = enemies[j].shape.getPosition() -
                                  enemies[i].shape.getPosition();
      const sf::Vector2f push(offset.x / dist, offset.y / dist);
      const float overlap = (min_dist - dist) * 0.5f;
      enemies[i].shape.move(-push * overlap);
      enemies[j].shape.move(push * overlap);
    }
  }
}
//The camera follows the player
camera.setCenter(player.getPosition());
//Level up when enough XP has been collected
if (player.xp >= player.xp_to_next) {
  LevelUp::show();
  player.level_up();
}


}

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
