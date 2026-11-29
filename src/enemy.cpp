#include "enemy.hpp"
#include "game_system.hpp"
#include <cmath>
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
	sf::Vector2f toPlayer = playerPos - shape.getPosition();
	float length = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);
	if (length > 0.001f)
	{
		sf::Vector2f direction(toPlayer.x / length, toPlayer.y / length);
		shape.move(direction * speed * dt);
	}
}

void Enemy::render(sf::RenderWindow& window) const
{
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
