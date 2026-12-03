#include <algorithm>
#include <random>
#include "levelup.hpp"
#include "hud.hpp"
#include "game_system.hpp"
#include "game_parameters.hpp"

// Type aliases for easier access to the game system and parameters
using param = Parameters;
using gs = GameSystem;

// Static member variable definitions for the LevelUp class
bool LevelUp::shown = false;
std::vector<LevelUpChoice> LevelUp::choices;
// Starts with every key counted as released
bool LevelUp::key_was_down[3] = {false, false, false};

//How many different weapons there are in make_weapon. Add one here when you make a new weapon.
static const int weapon_count = 3;

// Creates a new weapon based on the given ID. The ID corresponds to a specific weapon type.
std::shared_ptr<Weapon> LevelUp::make_weapon(const int &id) {
  switch (id) {
    case 0:
      return std::make_shared<Greatsword>();
    case 1:
      return std::make_shared<FireAura>();
    default:
      return std::make_shared<ThrowingAxes>();
  }
}
// Displays the level-up screen with available choices for the player to select from.
void LevelUp::show() {
  choices.clear();

  //Every weapon the player has that is not at the top level can be upgraded
  for (const std::shared_ptr<Weapon> &weapon : gs::weapons) {
    // If the weapon's level is less than the maximum level, add it to the list of choices for upgrading
    if (weapon->get_level() < param::weapon_max_level) {
      LevelUpChoice choice;
      choice.weapon = weapon;
      choice.is_new = false;
      choices.push_back(choice); // Add the weapon to the list of choices for upgrading
    }
  }

  //Every weapon the player does not have yet can be picked up, if there is a free slot
  if (static_cast<int>(gs::weapons.size()) < param::weapon_slots) {
    // Loop through all possible weapon IDs and create a new weapon for each ID.
    
    for (int id = 0; id < weapon_count; ++id) {
      std::shared_ptr<Weapon> candidate = make_weapon(id);
      bool owned = false;
      for (const std::shared_ptr<Weapon> &weapon : gs::weapons) {
        // Check if the player already owns a weapon of the same type (by comparing names). If so, mark it as owned.
        if (weapon->get_name() == candidate->get_name())
          owned = true;
      }
      // If the player does not already own that weapon, add it to the list of choices for picking up a new weapon.
      if (!owned) {
        LevelUpChoice choice;
        choice.weapon = candidate;
        choice.is_new = true;
        choices.push_back(choice);
      }
    }
  }
  //Nothing to offer, so carry on playing.
  if (choices.empty())
    return;

  //Shuffle and keep the first few
  static std::mt19937 engine((std::random_device())());  //Mersenne Twister random number generator for shuffling the choices
  std::shuffle(choices.begin(), choices.end(), engine);  //Shuffles the choices randomly to present different options to the player each time the level-up screen is shown
  // If there are more choices than the allowed number of level-up choices, erase the excess choices from the vector.
  if (static_cast<int>(choices.size()) > param::levelup_choices)
    choices.erase(choices.begin() + param::levelup_choices, choices.end());
  // If the player is already holding a key, it must be let go and pressed again to count
  // This prevents the player from accidentally picking a choice by holding down a key when the level-up screen appears.
  for (int i = 0; i < 3; ++i)
    key_was_down[i] = true;
  shown = true;
}
// Updates the level-up screen, checking for player input to select a choice.
void LevelUp::update(const float &dt) {
  (void)dt;   // nothing moves while the screen is open
  // Check if the player has pressed one of the keys (1, 2, or 3) to select a choice. 
  // If a key is pressed and was not down in the previous frame, call the choose() function with the corresponding index.
  for (int i = 0; i < 3; ++i) {
    // Check if the key corresponding to the choice index (1, 2, or 3) is currently pressed.
    bool down = sf::Keyboard::isKeyPressed(static_cast<sf::Keyboard::Key>(sf::Keyboard::Num1 + i)) ||
                sf::Keyboard::isKeyPressed(static_cast<sf::Keyboard::Key>(sf::Keyboard::Numpad1 + i));
    // If the key is pressed and was not down in the previous frame, and the index is within the range of available choices, call the choose() function with the corresponding index.            
    if (down && !key_was_down[i] && i < static_cast<int>(choices.size())) {
      choose(i);
      return;
    }
    key_was_down[i] = down;
  }
}

// Applies the choice the player picked, then closes the screen.
void LevelUp::choose(const int &index) {
  LevelUpChoice choice = choices[index];  // Get the selected choice based on the index provided.
  if (choice.is_new)
    gs::weapons.push_back(choice.weapon); // If the choice is a new weapon, add it to the player's list of weapons.
  else
    choice.weapon->upgrade();             // If the choice is an upgrade for an existing weapon, call the upgrade() function on that weapon to enhance its attributes.
  choices.clear();                        // Clear the choices after the player has made a selection.
  shown = false;                          
}
// Renders the level-up window across the screen
void LevelUp::render(sf::RenderWindow &window) {
  const float screen_width = param::game_width;
  const float screen_height = param::game_height;

  // The screen is drawn in screen space (the HUD has already switched the view), so these are pixel positions
  //Darken the game behind the screen
  sf::RectangleShape dim(sf::Vector2f(screen_width, screen_height));
  dim.setFillColor(sf::Color(0, 0, 0, 170));
  window.draw(dim);

  Hud::draw_text(window, "LEVEL UP!", screen_width / 2.f, 120.f, 48, true);

  //One box per choice, in a row in the middle of the screen
  const float box_width = 340.f;
  const float box_height = 300.f;
  const float gap = 40.f;
  // The row is count boxes wide with a gap between each, so start_x centres it on the screen
  const int count = static_cast<int>(choices.size());
  const float row_width = count * box_width + (count - 1) * gap;
  const float start_x = (screen_width - row_width) / 2.f;
  const float box_y = 230.f;
  const float icon_size = 96.f;   // a local copy, because draw_icon takes a reference

    for (int i = 0; i < count; ++i) {
    const LevelUpChoice &choice = choices[i];
    // Left edge and middle of this choice's box. Each box is one box_width plus one gap further right than the last.
    const float x = start_x + i * (box_width + gap);
    const float middle = x + box_width / 2.f;

    // The box, then its number (1, 2 or 3) in the top left corner
    Hud::draw_box(window, x, box_y, box_width, box_height);
    Hud::draw_text(window, std::to_string(i + 1), x + 14.f, box_y + 8.f, 24, false);
    // The weapon's icon in the top middle of the box, then its name under it
    choice.weapon->draw_icon(window, sf::Vector2f(middle - icon_size / 2.f, box_y + 36.f), icon_size);
    Hud::draw_text(window, choice.weapon->get_name(), middle, box_y + 140.f, 30, true);

    // A new weapon says so. An upgrade shows its level change and what the upgrade does.
    if (choice.is_new) {
      Hud::draw_text(window, "NEW WEAPON", middle, box_y + 190.f, 22, true);
    } else {
      Hud::draw_text(window, "Level " + std::to_string(choice.weapon->get_level()) + " -> " +
                             std::to_string(choice.weapon->get_level() + 1), middle, box_y + 190.f, 22, true);
      Hud::draw_text(window, choice.weapon->get_upgrade_text(), middle, box_y + 232.f, 16, true);
    }
  }

  // A reminder of the keys, under the boxes
  Hud::draw_text(window, "Press 1, 2 or 3 to choose", screen_width / 2.f, box_y + box_height + 30.f, 20, true);
}

// Closes the screen and forgets the choices. Called when a new run starts.
void LevelUp::clean() {
  shown = false;
  choices.clear();
}