
#pragma once
#include <SFML/Graphics.hpp>
// Call this when an enemy dies,enemyScore is the number of points that enemy gives.


struct Enemy
{
	sf::CircleShape shape;
	float speed = 115.f;
	float radius = 15.f;
	float health = 35.f;
	float hit_timer = 0.f;

	void update(float dt, const sf::Vector2f& playerPos);
	void render(sf::RenderWindow& window) const;
	void takeDamage(float amount);
	bool isDead() const;
	bool boss = false;
	int score = 10;       // score for killing it
	bool facing_left = false;
};
void enemy_killed(int enemyScore);
