
#pragma once
#include <SFML/Graphics.hpp>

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