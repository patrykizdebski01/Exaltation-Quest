
#pragma once
#include <SFML/Graphics.hpp>

struct Enemy
{
	// Collision circle, is also the position of the enemy in the world
	sf::CircleShape shape;

	// Enemy chase speed in pixels per second
	float speed = 115.f;

	// Hitbox radius in pixels
	float radius = 15.f;

	// Enemy health, enemy dies when this reaches 0
	float health = 35.f;

	// A hit cooldown to make sure enemies don't get hit every frame they're colliding with a weapon hitbox
	float hit_timer = 0.f;

	void update(float dt, const sf::Vector2f& playerPos);
	void render(sf::RenderWindow& window) const;
	void takeDamage(float amount);
	bool isDead() const;

	// Bosses have their own stats, and when spawned, it will override the base stats with boss-specific stats
	bool boss = false;

	// The amount of points the player gets for killing an enemy
	int score = 10;

	// Used to show which direction the sprite is facing
	bool facing_left = false;
};

// Call this when an enemy dies, enemyScore is the number of points that enemy gives
void enemy_killed(int enemyScore);
