#include "enemy.hpp"
#include "game_system.hpp"
#include "game_parameters.hpp"
#include "sprites.hpp"
#include <cmath>

// Type alias
using param = Parameters;

// This function gives the player score when an enemy dies
void enemy_killed(int enemyScore)
{
    // Add one to the player's kill count
    ++GameSystem::player.kills;

    // Add the enemy's score to the player's total score
    GameSystem::player.score += enemyScore;
}



void Enemy::update(float dt, const sf::Vector2f& playerPos)
{
	// Count down the hit cooldown timer until it refreshes
	if (hit_timer > 0.f)
		hit_timer -= dt;

	// Vector from the enemy to the player
	sf::Vector2f toPlayer = playerPos - shape.getPosition();

	// Straight line distance to the player
	float length = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);

	// Update sprite facing direction, if at the same x co-ordinate as the player, keep the direction as whatever direction it was already facing
	if (toPlayer.x < 0.f)
		facing_left = true;
	else if (toPlayer.x > 0.f)
		facing_left = false;

	// Move at a constant speed towards the player, normalize to a unit direction and scale by speed * dt
	// 'if (length > 0.001f)' ensures we never divide by 0 and makes it so enemies won't jitter much if at all when very close to the player
	if (length > 0.001f)
	{
		sf::Vector2f direction(toPlayer.x / length, toPlayer.y / length);
		shape.move(direction * speed * dt);
	}

}

// Draw the enemy
// The circle shape is not the visual and the sprite is drawn at the shape's position
void Enemy::render(sf::RenderWindow& window) const
{
	if (boss)
		Sprites::draw_entity(window, Entity::red_skeleton, shape.getPosition(), param::boss_draw_size, facing_left);
	else
		Sprites::draw_entity(window, Entity::skeleton, shape.getPosition(), param::enemy_draw_size, facing_left);

	// For tuning the hitbox: draws the collision circle on top of the sprite
	if (param::show_hitboxes)
		window.draw(shape);
}

// Reduce this enemy's health by the given amount
void Enemy::takeDamage(float amount)
{
	health -= amount;
}

// If this enemy's health is at 0 or below 0, it is dead which covers for overkill damage
bool Enemy::isDead() const
{
	return health <= 0.f;
}
