#include "enemy.hpp"
#include "game_system.hpp"
#include "game_parameters.hpp"
#include "sprites.hpp"
#include <cmath>

using param = Parameters;
//This function gives the player score when an enemy dies.
void enemy_killed(int enemyScore)
{
    //Add one to the player's kill count.
    ++GameSystem::player.kills;

    //Add the enemy's score to the player's total score.
    GameSystem::player.score += enemyScore;
}



void Enemy::update(float dt, const sf::Vector2f& playerPos)
{
	if (hit_timer > 0.f)
		hit_timer -= dt;
	sf::Vector2f toPlayer = playerPos - shape.getPosition();
	float length = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);
	if (toPlayer.x < 0.f)
		facing_left = true;
	else if (toPlayer.x > 0.f)
		facing_left = false;
	if (length > 0.001f)
	{
		sf::Vector2f direction(toPlayer.x / length, toPlayer.y / length);
		shape.move(direction * speed * dt);
	}

}

void Enemy::render(sf::RenderWindow& window) const
{
	if (boss)
		Sprites::draw_entity(window, Entity::red_skeleton, shape.getPosition(), param::boss_draw_size, facing_left);
	else
		Sprites::draw_entity(window, Entity::skeleton, shape.getPosition(), param::enemy_draw_size, facing_left);

	//For tuning the hitbox: draws the collision circle on top of the sprite
	if (param::show_hitboxes)
		window.draw(shape);
}

void Enemy::takeDamage(float amount)
{
	health -= amount;
}

bool Enemy::isDead() const
{
	return health <= 0.f;
}
