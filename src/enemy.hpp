
#pragma once
#include <SFML/Graphics.hpp>
// Call this when an enemy dies,enemyScore is the number of points that enemy gives.


struct Enemy
{
	sf::CircleShape shape;
	float speed = 115.f;
	float radius = 15.f;
	float health = 24.f;

	void update(float dt, const sf::Vector2f& playerPos);
	void render(sf::RenderWindow& window) const;
	void takeDamage(float amount);
	bool isDead() const;
};
void enemy_killed(int enemyScore);
