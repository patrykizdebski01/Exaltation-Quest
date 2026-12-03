#include <cmath>
#include <iostream>
#include <cstdio>
#include "hud.hpp"
#include "game_system.hpp"
#include "game_parameters.hpp"

using param = Parameters;
using gs = GameSystem;

// The Hud struct draws everything that sits on top of the game: the health bar under the player, the weapon and relic slots,
// the XP bar, the gold / kills / score box, the timer, and the arrows that point at relics.
// Everything except the health bar is drawn in screen space, so it stays fixed when the camera moves.

// The font used for all text in the game (the level-up screen uses it too), and whether it loaded.
sf::Font Hud::font;
bool Hud::font_loaded = false;

//Turns 75 seconds into "01:15"
static std::string format_time(float seconds) {
  int total = static_cast<int>(seconds);
  char text[16];
  std::snprintf(text, sizeof text, "%02d:%02d", total / 60, total % 60);
  return text;
}

// Loads the font. It tries the game's own resources folder first, then the Windows Arial font as a fallback.
void Hud::init() {
  font_loaded = font_loaded = font.loadFromFile("resources/fonts/arial.ttf");
  // Without a font no text can be drawn, so tell the player in the console
  if (!font_loaded) {
    std::cerr << "Failed to load a font!" << std::endl;
  }
}

// Draws an empty rectangle outline with its top left corner at (x, y). Used for the slots and bars.
void Hud::draw_box(sf::RenderWindow &window, float x, float y, float width, float height) {
  //An outline with nothing inside
  sf::RectangleShape box(sf::Vector2f(width, height));
  box.setPosition(x, y);
  box.setFillColor(sf::Color::Transparent);
  box.setOutlineThickness(1.f);
  window.draw(box);
}

// Draws a bar: an outline, plus a filled part that is fraction of the full width (0 = empty, 1 = full).
void Hud::draw_bar(sf::RenderWindow &window, float x, float y, float width, float height, float fraction) {
  // Keep fraction between 0 and 1, so the bar never draws outside its box
  if (fraction < 0.f)
    fraction = 0.f;
  if (fraction > 1.f)
    fraction = 1.f;

  draw_box(window, x, y, width, height);

  //The filled part
  sf::RectangleShape filled(sf::Vector2f(width * fraction, height));
  filled.setPosition(x, y);
  window.draw(filled);
}

// Draws text at (x, y). If centred is true, x is the middle of the text, otherwise it is the left edge.
void Hud::draw_text(sf::RenderWindow &window, const std::string &text, float x, float y, unsigned size, bool centred) {
  // Nothing to draw with if the font did not load
  if (!font_loaded)
    return;
  sf::Text label(text, font, size);
  // Move the origin to the middle of the text, so the text is centred on x
  if (centred)
    label.setOrigin(label.getLocalBounds().width / 2.f, 0.f);
  label.setPosition(x, y);
  window.draw(label);
}


//For every relic that is off screen, draw an arrow on the edge of the screen pointing at it.
void Hud::draw_arrows(sf::RenderWindow &window) {
  // Half the screen size: how far the screen edge is from the player (the camera is centred on the player)
  const float half_width = param::game_width / 2.f;
  const float half_height = param::game_height / 2.f;

  for (const Relic &relic : gs::relics) {
    // The vector from the player to the relic
    sf::Vector2f offset = relic.getPosition() - gs::player.getPosition();

    //Already on screen, so no arrow is needed
    if (std::fabs(offset.x) < half_width && std::fabs(offset.y) < half_height)
      continue;

    //Slide along the line from the middle of the screen towards the relic,
    //and stop when we reach the edge (a little inside it)
    // Huge defaults, used when the relic is exactly in line with the player (avoids dividing by zero)
    float scale_x = 1000000.f;
    float scale_y = 1000000.f;
    if (std::fabs(offset.x) > 0.001f)
      scale_x = (half_width - param::arrow_margin) / std::fabs(offset.x);
    if (std::fabs(offset.y) > 0.001f)
      scale_y = (half_height - param::arrow_margin) / std::fabs(offset.y);
    // Use the smaller factor, so the arrow stops at whichever screen edge it reaches first
    float scale = scale_x < scale_y ? scale_x : scale_y;

    //A triangle pointing along +x, turned to face the relic
    sf::ConvexShape arrow(3);
    arrow.setPoint(0, sf::Vector2f(14.f, 0.f));
    arrow.setPoint(1, sf::Vector2f(-10.f, -9.f));
    arrow.setPoint(2, sf::Vector2f(-10.f, 9.f));
    // Place it on the edge of the screen, on the line towards the relic
    arrow.setPosition(half_width + offset.x * scale, half_height + offset.y * scale);
    // atan2 gives the angle in radians, but SFML wants degrees
    arrow.setRotation(std::atan2(offset.y, offset.x) * 180.f / 3.14159265f);
    window.draw(arrow);
  }
}
// Draws the whole HUD. It is called while the camera view is still set, so the health bar is drawn in the world first,
// then the view is switched to the screen for everything else.
void Hud::render(sf::RenderWindow &window) {
  // A shortcut to the player, so the code below is shorter
  const Player &player = gs::player;

  //Health bar, just under the player. This is drawn in the world (the camera view is still set),
  //so it stays with the player.
  draw_bar(window,
           player.getPosition().x - param::health_bar_width / 2.f,
           player.getPosition().y + param::player_draw_size / 2.f,
           param::health_bar_width, param::health_bar_height,
           player.health / player.max_health);   // the fraction of the bar to fill

  //Everything below is drawn in screen space, so it does not move with the camera
  window.setView(window.getDefaultView());
  draw_arrows(window);


  //Weapon slots, top left. Each equipped weapon draws its own icon in its slot.
  // left is the x of the first slot and step is the distance from one slot to the next
  const float left = param::hud_margin;
  const float slot = param::slot_size; //a local copy, because draw_icon takes a reference
  const float step = slot + param::slot_gap;
  float row_y = param::hud_margin;
  for (int i = 0; i < param::weapon_slots; ++i) {
    draw_box(window, left + i * step, row_y, slot, slot);
    if (i < static_cast<int>(gs::weapons.size()))
      gs::weapons[i]->draw_icon(window, sf::Vector2f(left + i * step, row_y), slot);
  }

  //Relic slots, underneath. A slot stays an empty outline until a relic is collected.
  row_y += step;
    for (int i = 0; i < param::relic_slots; ++i) {
    draw_box(window, left + i * step, row_y, slot, slot);
    //A collected relic draws its sprite in its slot
    if (i < static_cast<int>(gs::collected_relics.size()))
      gs::collected_relics[i].draw_icon(window, sf::Vector2f(left + i * step, row_y), slot);
  }

  //XP bar under the relics, with the level next to it
  row_y += step;
  // The XP bar is as wide as the row of weapon slots above it
  float bar_width = param::weapon_slots * step - param::slot_gap;
  draw_bar(window, left, row_y, bar_width, 12.f, player.xp / player.xp_to_next);
  draw_text(window, "Lvl. " + std::to_string(player.level), left + bar_width + 10.f, row_y - 4.f, 18, false);

  //Gold, kills and score, top right
  const float box_width = 360.f;
  // The box sits hud_margin away from the right edge of the screen
  const float box_x = param::game_width - param::hud_margin - box_width;
  draw_box(window, box_x, param::hud_margin, box_width, 40.f);
  draw_text(window, "Gold " + std::to_string(player.gold) + "  |  Kills " + std::to_string(player.kills) +
                    "  |  Score " + std::to_string(player.score),
            box_x + box_width / 2.f, param::hud_margin + 8.f, 20, true);

  //Timer, top middle (not in the mockup: delete this block if you do not want it)
  // Stop the clock at the run length, so it never shows more than the full time
  float shown = gs::elapsed;
  if (shown > param::run_length)
    shown = param::run_length;
  draw_text(window, format_time(shown) + " / " + format_time(param::run_length),
            param::game_width / 2.f, 14.f, 24, true);
}
